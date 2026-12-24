#include "SmartOTA.h"
#include "../../include/SmartOTAKey.h"
#include "../../include/SmartOTAVersion.h"
#include "../core/ManualHeatStop.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <psa/crypto.h>
#include <time.h>

namespace Magadan {
namespace {
constexpr char repo[]="https://github.com/MagadanBattery/firmware/releases/";
constexpr char target[]="MagadanBattery-2-ESP32S3-N16R8";
constexpr uint32_t magic=0x4d424f32;
struct TrialRecord {uint32_t magic,previous,next,stage;};
bool trial=false,guarded=false,bootloaderTrial=false,bootFault=false;
TrialRecord record{};
bool saveRecord(const TrialRecord& r) {
    Preferences p;if(!p.begin("mb-ota",false))return false;
    bool ok=p.putBytes("trial",&r,sizeof(r))==sizeof(r);p.end();return ok;
}
void clearRecord() {Preferences p;if(p.begin("mb-ota",false)){p.remove("trial");p.end();}}
const esp_partition_t* appAt(uint32_t address) {
    for(auto sub:{ESP_PARTITION_SUBTYPE_APP_OTA_0,ESP_PARTITION_SUBTYPE_APP_OTA_1}){
        auto* p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,sub,nullptr);
        if(p&&p->address==address)return p;
    }return nullptr;
}
bool hashBytes(const uint8_t* data,size_t n,uint8_t out[32]) {
    size_t length=0;return psa_crypto_init()==PSA_SUCCESS&&psa_hash_compute(PSA_ALG_SHA_256,data,n,out,32,&length)==PSA_SUCCESS&&length==32;
}
bool hexHash(const char* h,uint8_t* out){
    if(!h||strlen(h)!=64)return false;
    for(unsigned i=0;i<32;++i){int v=0;for(unsigned j=0;j<2;++j){
        char c=h[2*i+j];int x=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;
        if(x<0)return false;v=v*16+x;
    }out[i]=v;}return true;
}
bool verifySignature(const char* payload,const char* sig) {
    if(!payload||!sig||strlen(payload)>2000||strlen(sig)!=512)return false;
    constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    uint8_t signature[384],digest[32];
    for(unsigned i=0;i<128;++i){
        uint32_t bits=0;for(unsigned j=0;j<4;++j){
            const char* ch=strchr(alphabet,sig[4*i+j]);if(!ch||!*ch)return false;
            bits=(bits<<6)|uint32_t(ch-alphabet);
        }
        signature[3*i]=bits>>16;signature[3*i+1]=bits>>8;signature[3*i+2]=bits;
    }
    if(!hashBytes((const uint8_t*)payload,strlen(payload),digest))return false;
    // PSA imports an RSA public key as PKCS#1 DER. RSA-3072, exponent 65537.
    uint8_t der[398]={0x30,0x82,0x01,0x8a,0x02,0x82,0x01,0x81,0x00};
    static_assert(sizeof(MB_OTA_MODULUS)==384,"RSA 3072 key required");
    memcpy(der+9,MB_OTA_MODULUS,384);
    constexpr uint8_t exponent[]={0x02,0x03,0x01,0x00,0x01};
    memcpy(der+393,exponent,sizeof(exponent));
    constexpr psa_algorithm_t algorithm=PSA_ALG_RSA_PKCS1V15_SIGN(PSA_ALG_SHA_256);
    psa_key_attributes_t attributes=PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attributes,PSA_KEY_TYPE_RSA_PUBLIC_KEY);
    psa_set_key_bits(&attributes,3072);
    psa_set_key_usage_flags(&attributes,PSA_KEY_USAGE_VERIFY_HASH);
    psa_set_key_algorithm(&attributes,algorithm);
    psa_key_id_t key=0;
    psa_status_t rc=psa_import_key(&attributes,der,sizeof(der),&key);
    psa_reset_key_attributes(&attributes);
    if(rc!=PSA_SUCCESS)return false;
    rc=psa_verify_hash(key,algorithm,digest,sizeof(digest),signature,sizeof(signature));
    psa_destroy_key(key);return rc==PSA_SUCCESS;
}
struct Transfer {
    String* text=nullptr; size_t max=0,received=0;
    esp_ota_handle_t ota=0;psa_hash_operation_t* sha=nullptr;
    std::atomic<int>* progress=nullptr;
    uint32_t started=0; bool failed=false; String location;
};
esp_err_t onHttp(esp_http_client_event_t* e){
    auto* t=static_cast<Transfer*>(e->user_data);
    if(t->failed||millis()-t->started>180000u){t->failed=true;return ESP_FAIL;}
    if(e->event_id==HTTP_EVENT_ON_HEADER&&e->header_key&&!strcasecmp(e->header_key,"Location")){
        if(!e->header_value||strlen(e->header_value)>4096){t->failed=true;return ESP_FAIL;}
        t->location=e->header_value;
    }
    if(e->event_id!=HTTP_EVENT_ON_DATA || esp_http_client_get_status_code(e->client)!=200)return ESP_OK;
    if(e->data_len<0||size_t(e->data_len)>t->max-t->received){t->failed=true;return ESP_FAIL;}
    if(t->text){if(!t->text->concat((const char*)e->data,e->data_len)){t->failed=true;return ESP_ERR_NO_MEM;}}
    else if(esp_ota_write(t->ota,e->data,e->data_len)!=ESP_OK||
            psa_hash_update(t->sha,(const uint8_t*)e->data,e->data_len)!=PSA_SUCCESS){t->failed=true;return ESP_FAIL;}
    t->received+=e->data_len;
    if(t->progress)t->progress->store(100*t->received/t->max);
    return ESP_OK;
}
bool https(const String& url,Transfer& t){
#if defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE) && CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
    String next=url;
    for(unsigned redirects=0;redirects<=5;++redirects){
        if(!next.startsWith("https://github.com/")&&!next.startsWith("https://release-assets.githubusercontent.com/")&&
           !next.startsWith("https://objects.githubusercontent.com/")&&!next.startsWith("https://github-releases.githubusercontent.com/"))return false;
        esp_http_client_config_t c{};
        c.url=next.c_str();c.crt_bundle_attach=esp_crt_bundle_attach;c.timeout_ms=10000;
        c.disable_auto_redirect=true;c.event_handler=onHttp;c.user_data=&t;c.buffer_size=2048;
        c.transport_type=HTTP_TRANSPORT_OVER_SSL;
        auto h=esp_http_client_init(&c);if(!h)return false;
        t.started=millis();t.location="";
        const auto err=esp_http_client_perform(h);
        const int status=esp_http_client_get_status_code(h);
        Serial.printf("[OTA] HTTPS status=%d error=%s received=%u\n",status,esp_err_to_name(err),static_cast<unsigned>(t.received));
        bool ok=!t.failed&&err==ESP_OK&&status==200&&esp_http_client_is_complete_data_received(h);
        esp_http_client_cleanup(h);
        if(ok)return true;
        if(t.failed||t.received||status<300||status>=400||t.location.isEmpty())return false;
        next=t.location;
    }
    return false;
#else
    (void)url;(void)t;return false;
#endif
}
bool networkReady(){return WiFi.status()==WL_CONNECTED&&time(nullptr)>=1735689600;}
}
void smartOtaEarlyBoot(){
    Preferences p;if(!p.begin("mb-ota",true))return;
    if(p.getBytesLength("trial")==sizeof(record))p.getBytes("trial",&record,sizeof(record));p.end();
    if(record.magic!=magic||record.stage!=1)return;
    const auto* running=esp_ota_get_running_partition();
    if(!running||running->address!=record.next){
        clearRecord();record={};return;
    }
    trial=true;
    esp_ota_img_states_t st;
    bootloaderTrial=esp_ota_get_state_partition(running,&st)==ESP_OK&&st==ESP_OTA_IMG_PENDING_VERIFY;
    if(bootloaderTrial)guarded=true;
    else {
        // On stock bootloader arm previous image before testing the candidate.
        const auto* previous=appAt(record.previous);
        guarded=previous&&esp_ota_set_boot_partition(previous)==ESP_OK;
    }
    if(!guarded)bootFault=true;
}
void SmartOTA::begin(SystemSnapshot& s,HeaterOutputs& outputs){
    s_=&s;outputs_=&outputs;
    if(trial){s_->otaInProgress=true;outputs_->allOff();trialStart_=millis();phase_.store(Trial);}
}
bool SmartOTA::stopHeat(){
    // OTA is a temporary interlock, not the operator's persistent STOP.
    // Keep the manual enable preference intact across success/failure/reboot.
    s_->otaInProgress=true;s_->manualHeat.cancel();outputs_->allOff();
    return outputs_->ready()&&outputs_->applied(0)==0&&outputs_->applied(1)==0&&outputs_->applied(2)==0;
}
void SmartOTA::connect(WebServer& server){
    const int phase=phase_.load();
    if(phase==Checking||phase==Installing||phase==Trial||phase==Restart){server.send(409);return;}
    String ssid=server.arg("ssid"),pw=server.arg("password");
    if(ssid.length()<1||ssid.length()>32||pw.length()>63){server.send(400);return;}
    WiFi.persistent(false);WiFi.mode(WIFI_AP_STA);WiFi.begin(ssid.c_str(),pw.c_str());
    clockStarted_=false;phase_.store(Idle);server.send(204);
}
bool SmartOTA::fetchManifest(Manifest& m){
    String wire;Transfer t;t.text=&wire;t.max=8192;
    if(!https(String(repo)+"latest/download/smartota-v2.json",t))return false;
    DynamicJsonDocument doc(10000);
    if(deserializeJson(doc,wire))return false;
    const char* body=doc["payload"]|"";const char* sig=doc["signature"]|"";
    if(!verifySignature(body,sig))return false;
    DynamicJsonDocument data(3500);
    if(deserializeJson(data,body))return false;
    if(strcmp(data["target"]|"",target)||data["schema"].as<int>()!=2||
        !data["build"].is<uint32_t>()||!data["size"].is<uint32_t>())return false;
    m.build=data["build"].as<uint32_t>();m.size=data["size"].as<uint32_t>();
    const char* notes=data["notes"]|"";
    if(!m.build||m.size<65536||m.size>0x640000||strlen(notes)>768||!hexHash(data["sha256"]|"",m.hash))return false;
    strlcpy(m.notes,notes,sizeof(m.notes));return true;
}
bool SmartOTA::install(){
    // Re-fetch and authenticate; never install a different release than approved in UI.
    Manifest fresh{};
    if(!fetchManifest(fresh)||fresh.build!=release_.build||fresh.size!=release_.size||
       memcmp(fresh.hash,release_.hash,32)||fresh.build<=MB_OTA_BUILD)return false;
    const auto* old=esp_ota_get_running_partition();const auto* next=esp_ota_get_next_update_partition(nullptr);
    if(!old||!next||old->address==next->address||!appAt(old->address)||!appAt(next->address)||fresh.size>next->size)return false;
    esp_ota_handle_t handle;
    if(esp_ota_begin(next,fresh.size,&handle)!=ESP_OK)return false;
    psa_hash_operation_t sha=PSA_HASH_OPERATION_INIT;
    Transfer t;t.max=fresh.size;t.ota=handle;t.sha=&sha;t.progress=&progress_;
    uint8_t digest[32];size_t hashLength=0;
    const String url=String(repo)+"download/mb2-"+String(fresh.build)+"/smartota-v2.bin";
    bool ok=psa_crypto_init()==PSA_SUCCESS&&psa_hash_setup(&sha,PSA_ALG_SHA_256)==PSA_SUCCESS&&https(url,t)&&t.received==fresh.size&&
        psa_hash_finish(&sha,digest,sizeof(digest),&hashLength)==PSA_SUCCESS&&hashLength==32&&!memcmp(digest,fresh.hash,32);
    psa_hash_abort(&sha);
    if(!ok){esp_ota_abort(handle);return false;}
    if(esp_ota_end(handle)!=ESP_OK)return false;
    const TrialRecord nextRecord{magic,old->address,next->address,1};
    if(!saveRecord(nextRecord))return false;
    if(esp_ota_set_boot_partition(next)!=ESP_OK){clearRecord();return false;}
    return true;
}
void SmartOTA::worker(void* ptr){
    auto& self=*static_cast<SmartOTA*>(ptr);
    if(self.phase_.load()==Checking){
        Manifest m{};
        if(!self.fetchManifest(m))self.fail("NO_SIGNED_RELEASE_OR_NETWORK");
        else{self.release_=m;self.phase_.store(m.build>MB_OTA_BUILD?Available:UpToDate);}
    } else {
        if(self.install()) self.phase_.store(Restart);else self.fail("UPDATE_FAILED");
    }
    vTaskDelete(nullptr);
}
void SmartOTA::action(WebServer& server){
    const String cmd=server.arg("action");const int p=phase_.load();
    if(p==Checking||p==Installing||p==Trial||p==Restart||p==Rollback){server.send(409);return;}
    if(cmd=="rollback"){
        const auto* running=esp_ota_get_running_partition();
        if(record.magic!=magic||record.stage!=2||!running||running->address!=record.next){server.send(409);return;}
        const auto* previous=appAt(record.previous);
        if(!previous||!stopHeat()||esp_ota_set_boot_partition(previous)!=ESP_OK){s_->otaInProgress=false;server.send(503);return;}
        phase_.store(Rollback);server.send(204);return;
    }
    if(!networkReady()){server.send(503);return;}
    if(cmd=="check"){phase_.store(Checking);}
    else if(cmd=="install"&&p==Available&&server.arg("build")==String(release_.build)&&!s_->resetLock){
        if(!stopHeat()){s_->otaInProgress=false;server.send(503);return;}
        // The inactive slot is about to be overwritten. Never expose it as a
        // rollback target again until it has passed signature and boot checks.
        if(!saveRecord(TrialRecord{})){s_->otaInProgress=false;server.send(503);return;}
        record={};progress_.store(0);phase_.store(Installing);
    }else{server.send(400);return;}
    error_.store("");
    if(xTaskCreate(worker,"smartota",16384,this,1,nullptr)!=pdPASS){fail("NO_MEMORY");s_->otaInProgress=false;server.send(503);return;}
    server.send(202,"application/json","{}");
}
void SmartOTA::tick(bool dashboardReady){
    if(WiFi.status()==WL_CONNECTED&&!clockStarted_){configTime(0,0,"pool.ntp.org","time.cloudflare.com");clockStarted_=true;}
    const int p=phase_.load();
    if(p==Trial){
        ++loops_;outputs_->allOff();
        // Validate boot, HTTP/AP initialization, the fail-off driver and loop
        // operation. A disconnected/frozen peripheral is not proof of bad
        // firmware: it remains a live heating interlock after trial completion.
        // An INA/BMS sensor failure must not make a recovery update impossible.
        bool good=guarded&&dashboardReady&&outputs_->ready()&&
            !outputs_->applied(0)&&!outputs_->applied(1)&&!outputs_->applied(2)&&loops_>100;
        if(millis()-trialStart_>=20000&&good){
            auto* running=esp_ota_get_running_partition();
            bool valid=bootloaderTrial?esp_ota_mark_app_valid_cancel_rollback()==ESP_OK:
                running&&esp_ota_set_boot_partition(running)==ESP_OK;
            if(valid){
                Serial.printf("[OTA] Boot trial PASS; INA=%u BMS=%u ENV=%u (live heat checks remain mandatory)\n",
                    s_->ina.fresh,s_->battery.frameFresh,s_->environmentFresh);
                record.stage=2; if(!saveRecord(record))Serial.println("[OTA] Could not store rollback record");
                s_->otaInProgress=false;trial=false;phase_.store(Idle);return;
            }
        }
        if(millis()-trialStart_>60000||bootFault){
            if(guarded){if(bootloaderTrial)esp_ota_mark_app_invalid_rollback_and_reboot();else{delay(50);esp_restart();}}
            // Failed to arm rollback: remain locked and require USB recovery.
        }
    } else if(p==Restart||p==Rollback){
        outputs_->allOff();delay(300);esp_restart();
    } else if(p==Error&&s_->otaInProgress){
        outputs_->allOff();s_->otaInProgress=false; // supervisor requalifies; manual STOP unchanged
    }
}
void SmartOTA::state(WebServer& server){
    int p=phase_.load();StaticJsonDocument<2048> doc;
    const char* names[]={"IDLE","CHECKING","AVAILABLE","UP_TO_DATE","INSTALLING","RESTART","ERROR","TRIAL","ROLLBACK"};
    doc["status"]=names[p];doc["build"]=MB_OTA_BUILD;doc["wifi"]=WiFi.status()==WL_CONNECTED;
    doc["clock"]=time(nullptr)>=1735689600;doc["progress"]=progress_.load();
#if defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE) && CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
    doc["tls"]=true;
#else
    doc["tls"]=false;
#endif
    doc["error"]=error_.load();
    if(p==Available||p==UpToDate){doc["next"]=release_.build;doc["notes"]=release_.notes;}
    const auto* running=esp_ota_get_running_partition();
    doc["rollback"]=record.magic==magic&&record.stage==2&&running&&running->address==record.next;
    String json;serializeJson(doc,json);server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",json);
}
}
