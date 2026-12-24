#include "SmartOTA.h"
#include "../../include/SmartOTAKey.h"
#include "../../include/SmartOTAVersion.h"
#include "../core/ManualHeatStop.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <mbedtls/base64.h>
#include <psa/crypto.h>

namespace Magadan {
namespace {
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
bool SmartOTA::parseManifest(const String& wire,Manifest& m){
    if(wire.length()==0||wire.length()>8192)return false;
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
void SmartOTA::abortTransfer(const char* reason){
    if(writerOpen_)esp_ota_abort(handle_);
    writerOpen_=false;psa_hash_abort(&sha_);
    handle_=0;next_=nullptr;session_=0;
    outputs_->allOff();s_->otaInProgress=false;
    fail(reason);
}
void SmartOTA::manifest(WebServer& server){
    const int p=phase_.load();
    if(p==Installing||p==Trial||p==Restart||p==Rollback){server.send(409);return;}
    Manifest m{};
    if(!parseManifest(server.arg("plain"),m)){
        fail("INVALID_SIGNED_MANIFEST");server.send(400);return;
    }
    release_=m;error_.store("");progress_.store(0);
    phase_.store(m.build>MB_OTA_BUILD?Available:UpToDate);
    state(server);
}
void SmartOTA::action(WebServer& server){
    const String cmd=server.arg("action");const int p=phase_.load();
    if(cmd=="cancel"&&p==Installing){abortTransfer("CANCELLED");server.send(204);return;}
    if(p==Installing||p==Trial||p==Restart||p==Rollback){server.send(409);return;}
    if(cmd=="rollback"){
        const auto* running=esp_ota_get_running_partition();
        if(record.magic!=magic||record.stage!=2||!running||running->address!=record.next){server.send(409);return;}
        const auto* previous=appAt(record.previous);
        if(!previous||!stopHeat()||esp_ota_set_boot_partition(previous)!=ESP_OK){s_->otaInProgress=false;server.send(503);return;}
        phase_.store(Rollback);server.send(204);return;
    }
    if(cmd!="install"||p!=Available||server.arg("build")!=String(release_.build)||
       release_.build<=MB_OTA_BUILD||s_->resetLock){server.send(400);return;}
    const auto* old=esp_ota_get_running_partition();
    next_=esp_ota_get_next_update_partition(nullptr);
    if(!old||!next_||old->address==next_->address||!appAt(old->address)||
       !appAt(next_->address)||release_.size>next_->size){server.send(503);return;}
    if(!stopHeat()){s_->otaInProgress=false;server.send(503);return;}
    // Overwriting the inactive slot invalidates the previous user rollback target.
    if(!saveRecord(TrialRecord{})){abortTransfer("ROLLBACK_RECORD");server.send(503);return;}
    record={};
    if(esp_ota_begin(next_,release_.size,&handle_)!=ESP_OK){abortTransfer("OTA_BEGIN");server.send(503);return;}
    writerOpen_=true;
    if(psa_crypto_init()!=PSA_SUCCESS||psa_hash_setup(&sha_,PSA_ALG_SHA_256)!=PSA_SUCCESS){
        abortTransfer("HASH_INIT");server.send(503);return;
    }
    do{session_=esp_random();}while(!session_);
    received_=0;started_=lastChunk_=millis();progress_.store(0);
    error_.store("");phase_.store(Installing);state(server);
}
void SmartOTA::chunk(WebServer& server){
    if(phase_.load()!=Installing||!writerOpen_||server.arg("session")!=String(session_)||
        server.arg("offset")!=String(received_)){server.send(409);return;}
    if(s_->resetLock){abortTransfer("RESET_LOCK");server.send(409);return;}
    const size_t remaining=release_.size-received_;
    const size_t expected=remaining<sizeof(chunk_)?remaining:sizeof(chunk_);
    const String wire=server.arg("plain");
    size_t n=0;
    if(!expected||wire.length()!=4*((expected+2)/3)||
       mbedtls_base64_decode(chunk_,sizeof(chunk_),&n,(const unsigned char*)wire.c_str(),wire.length())!=0||n!=expected){
        server.send(400);return;
    }
    outputs_->allOff();
    if(esp_ota_write(handle_,chunk_,n)!=ESP_OK||psa_hash_update(&sha_,chunk_,n)!=PSA_SUCCESS){
        abortTransfer("OTA_WRITE");server.send(503);return;
    }
    received_+=n;lastChunk_=millis();progress_.store(100u*received_/release_.size);
    state(server);
}
void SmartOTA::finish(WebServer& server){
    if(phase_.load()!=Installing||!writerOpen_||server.arg("session")!=String(session_)||
        received_!=release_.size){server.send(409);return;}
    if(s_->resetLock){abortTransfer("RESET_LOCK");server.send(409);return;}
    uint8_t digest[32];size_t n=0;
    if(psa_hash_finish(&sha_,digest,sizeof(digest),&n)!=PSA_SUCCESS||n!=32||memcmp(digest,release_.hash,32)){
        abortTransfer("SHA256_MISMATCH");server.send(400);return;
    }
    const auto* old=esp_ota_get_running_partition();
    if(!old||!next_){abortTransfer("OTA_SLOT");server.send(503);return;}
    const esp_err_t ended=esp_ota_end(handle_);writerOpen_=false;
    if(ended!=ESP_OK){abortTransfer("INVALID_IMAGE");server.send(400);return;}
    const TrialRecord nextRecord{magic,old->address,next_->address,1};
    if(!saveRecord(nextRecord)){abortTransfer("ROLLBACK_RECORD");server.send(503);return;}
    if(esp_ota_set_boot_partition(next_)!=ESP_OK){clearRecord();abortTransfer("BOOT_SLOT");server.send(503);return;}
    session_=0;phase_.store(Restart);state(server);
}
void SmartOTA::tick(bool dashboardReady){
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
    } else if(p==Installing){
        outputs_->allOff();
        if(s_->resetLock||millis()-lastChunk_>45000u||millis()-started_>600000u)abortTransfer("TRANSFER_TIMEOUT");
    } else if(p==Restart||p==Rollback){
        outputs_->allOff();delay(300);esp_restart();
    } else if(p==Error&&s_->otaInProgress){
        outputs_->allOff();s_->otaInProgress=false; // supervisor requalifies; manual STOP unchanged
    }
}
void SmartOTA::state(WebServer& server){
    int p=phase_.load();StaticJsonDocument<2048> doc;
    const char* names[]={"IDLE","CHECKING","AVAILABLE","UP_TO_DATE","INSTALLING","RESTART","ERROR","TRIAL","ROLLBACK"};
    doc["status"]=names[p];doc["build"]=MB_OTA_BUILD;doc["progress"]=progress_.load();
    doc["error"]=error_.load();doc["phoneUpload"]=true;
    if(p==Available||p==UpToDate||p==Installing){doc["next"]=release_.build;doc["notes"]=release_.notes;}
    if(p==Installing){doc["session"]=session_;doc["received"]=received_;doc["size"]=release_.size;}
    const auto* running=esp_ota_get_running_partition();
    doc["rollback"]=record.magic==magic&&record.stage==2&&running&&running->address==record.next;
    String json;serializeJson(doc,json);server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",json);
}
}
