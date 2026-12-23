#include "DualLogger.h"
#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <time.h>
#include <sys/time.h>
#include "../core/History.h"

namespace Magadan {
// Local calendar: Magadan UTC+11. Sunday 00:00 through Saturday 23:59.
inline uint32_t weekStart(uint32_t t) {
    return ((t+39600u-259200u)/604800u)*604800u+259200u-39600u;
}
inline bool validEpoch(uint64_t t) { return t>=1735689600ULL && t<4102444800ULL; }

class WeeklyHistory {
    static constexpr unsigned bins=1008, step=600;
    static constexpr const char* path="/mb-week-v1.log";
    struct Point { uint32_t week, at; int16_t v[6]; uint32_t crc; };
    static_assert(sizeof(Point)==24,"week record layout");
    uint32_t week_=0, last_=0, rev_=0, attempted_=0, diskWeek_=0;
    int16_t values_[bins][6];
    QueueHandle_t queue_=nullptr;
    TaskHandle_t task_=nullptr;
    static uint32_t checksum(const Point& p) {
        const auto* b=reinterpret_cast<const uint8_t*>(&p);
        uint32_t h=2166136261u;
        for(unsigned i=0;i<offsetof(Point,crc);++i)h=(h^b[i])*16777619u;
        return h;
    }
    void clear(uint32_t w) {
        week_=w; last_=0; ++rev_;
        for(auto& row:values_)for(auto& v:row)v=INT16_MIN;
    }
    bool accept(const Point& p) {
        if(p.crc!=checksum(p)||!validEpoch(p.at)||p.week!=weekStart(p.at)||
            p.at<p.week||p.at-p.week>=604800u||p.week<week_||p.at<last_)return false;
        if(p.week!=week_)clear(p.week);
        unsigned i=(p.at-p.week)/step;
        memcpy(values_[i],p.v,sizeof(p.v)); last_=p.at;++rev_;
        return true;
    }
    static int16_t encode(float v){return isfinite(v)&&v>-100&&v<150?int16_t(lroundf(v*10)):INT16_MIN;}
    static void worker(void* ctx) {
        auto& self=*static_cast<WeeklyHistory*>(ctx);
        uint32_t storedWeek=self.diskWeek_;
        Point p;
        while(xQueueReceive(self.queue_,&p,portMAX_DELAY)==pdTRUE){
            // Leading newline makes a torn final record independently skippable.
            auto f=LittleFS.open(path,p.week==storedWeek?"a":"w");
            if(!f)continue;
            char line[120];
            int len=snprintf(line,sizeof(line),"\n%lu,%lu,%d,%d,%d,%d,%d,%d,%lu\n",
                (unsigned long)p.week,(unsigned long)p.at,p.v[0],p.v[1],p.v[2],p.v[3],p.v[4],p.v[5],(unsigned long)p.crc);
            if(len>0&&len<int(sizeof(line))&&f.write((const uint8_t*)line,len)==size_t(len))storedWeek=p.week;
            f.close();
        }
    }
public:
    void begin(bool fsReady) {
        clear(0);
        if(!fsReady)return;
        auto f=LittleFS.open(path,"r");
        if(f){
            char line[120];size_t n=0;
            while(f.available()){
                int c=f.read();
                if(c=='\n'){
                    if(n&&n<sizeof(line)){
                        line[n]=0;Point p{};unsigned long week,at,crc;int v[6];char extra;
                        if(sscanf(line,"%lu,%lu,%d,%d,%d,%d,%d,%d,%lu%c",&week,&at,&v[0],&v[1],&v[2],&v[3],&v[4],&v[5],&crc,&extra)==9){
                            bool ok=true; for(unsigned i=0;i<6;++i){if(v[i]<INT16_MIN||v[i]>INT16_MAX)ok=false; p.v[i]=int16_t(v[i]);}
                            p.week=week;p.at=at;p.crc=crc;if(ok)accept(p);
                        }
                    }n=0;
                }else if(n<sizeof(line))line[n++]=char(c);
            }
            f.close();
        }
        diskWeek_=week_;queue_=xQueueCreate(4,sizeof(Point));
        if(queue_&&xTaskCreate(worker,"mb-week",4096,this,1,&task_)!=pdPASS){vQueueDelete(queue_);queue_=nullptr;}
    }
    bool sync(uint64_t epoch) {
        if(!validEpoch(epoch)||epoch<last_)return false;
        const time_t current=time(nullptr);
        // Browser bootstraps the clock; do not overwrite an established NTP/RTC time.
        if(validEpoch(current))return true;
        timeval t{};t.tv_sec=epoch;return settimeofday(&t,nullptr)==0;
    }
    void update(const SystemSnapshot& s,uint32_t now) {
        if(now-attempted_<1000)return;attempted_=now;
        const time_t epoch=time(nullptr);
        if(!validEpoch(epoch)||epoch<last_)return;
        uint32_t w=weekStart(epoch);
        if(w<week_)return;
        if(w!=week_)clear(w);
        if(last_&&(epoch-week_)/step==(last_-week_)/step)return;
        const auto d=displayTemperatures(s,now);
        float temp[HistoryData::series];temperatures(s,temp);
        Point p{};p.week=w;p.at=epoch;
        for(unsigned i=0;i<4;++i)p.v[i]=encode(temp[i]+d.correction);
        p.v[4]=encode(temp[8]);p.v[5]=encode(temp[9]);p.crc=checksum(p);
        if(!accept(p))return;
        if(queue_&&xQueueSend(queue_,&p,0)!=pdTRUE)Log.println("[WEEK] Archive queue full");
    }
    uint32_t week()const{return week_;}
    uint32_t revision()const{return rev_;}
    void send(WebServer& server) const {
        server.sendHeader("Cache-Control","no-store");server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200,"application/json","");
        String part="{\"week\":"+String(week_)+",\"rev\":"+String(rev_)+",\"samples\":[";
        bool first=true;
        for(unsigned i=0;i<bins;++i){
            bool valid=false;for(auto v:values_[i])if(v!=INT16_MIN)valid=true;
            if(!valid)continue;
            if(!first)part+=',';first=false;
            part+='[';part+=i*step;
            for(auto v:values_[i]){part+=',';if(v==INT16_MIN)part+="null";else part+=v;}
            part+=']';if(part.length()>900){server.sendContent(part);part="";}
        }
        part+="]}";server.sendContent(part);server.sendContent("");
    }
};
}
