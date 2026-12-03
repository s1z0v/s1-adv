#!/usr/bin/env python3
"""Run the actual Phuket parser, bounded HTTPS orchestration and renderer offline."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / 'bots/CardputerADV'
SRC = PROJECT / 'src'
JSON = Path(os.environ.get('ARDUINOJSON_INCLUDE', PROJECT / '.pio/libdeps/cardputer_adv/ArduinoJson/src'))
APP = (SRC / 'main_parts/075_main.cpp.inc').read_text()
assert (JSON / 'ArduinoJson.h').is_file(), 'Run the firmware build to install the pinned ArduinoJson dependency'

STUB = r'''
#include "phuket_weather.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <memory>
#include <string>
#include <vector>
using namespace phuket_weather;
constexpr time_t epoch=1796267700;
time_t wall=epoch+300;time_t fakeTime(time_t*){return wall;}
uint32_t tick=75000;uint32_t millis(){return tick;}void delay(uint32_t n){tick+=n;}
bool gInboxCancelRequested=false,gWifiReady=true,gInboxHttpBusy=false,gInboxWeatherRequest=false;
bool gScreensaverActive=true,gScreenOffActive=false,gLauncherVisible=false,gSetupPortalActive=false;
bool gVoiceNoticeVisible=false,gPendingRestart=false,gPendingLogsUpload=false,gPendingOtaCheckAction=false;
bool gPendingOtaApplyAction=false,gVoiceReplyPending=false,gG0VoiceHeld=false,gVoiceCapturePreparing=false;
bool httpAllowed=true;bool backgroundHttpWorkAllowed(){return httpAllowed&&gWifiReady;}
bool hasValidSystemTime(){return wall>=1700000000;}
std::deque<int> gInboxAckQueue;
struct{bool screensaverEnabled=true;}gDeviceSettings;
struct{unsigned data=90000;unsigned getFreeHeap(){return data;}}ESP;
constexpr int MALLOC_CAP_8BIT=1;
unsigned largest=32000;unsigned heap_caps_get_largest_free_block(int){return largest;}
enum class UiMode{PhuketWeather,Home};UiMode gUiMode=UiMode::PhuketWeather;
int frames=0;struct{void invalidate(){++frames;}}gUiFramePolicy;
Cache gPhuketWeather;
struct InboxHttpResult{int code=0;Sample weather;};struct InboxHttpPayload{bool weather=false;};
int starts=0;bool launchOk=true;
bool startInboxNetworkRequest(std::unique_ptr<InboxHttpPayload> p){assert(p->weather);++starts;return launchOk;}
constexpr int WL_CONNECTED=3;
struct{int status(){return gWifiReady?WL_CONNECTED:0;}}WiFi;
std::string api=R"({"latitude":7.908612,"longitude":98.37031,"generationtime_ms":0.086188,"utc_offset_seconds":0,"timezone":"GMT","timezone_abbreviation":"GMT","elevation":18.0,"current_units":{"time":"unixtime","interval":"seconds","temperature_2m":"°C","relative_humidity_2m":"%","weather_code":"wmo code","is_day":""},"current":{"time":1796267700,"interval":900,"temperature_2m":29.0,"relative_humidity_2m":77,"weather_code":0,"is_day":1}})";
struct WiFiClientSecure{
 bool configured=false;
 void setHandshakeTimeout(int s){assert(configured&&s==2);}
};
void configureSecureClient(WiFiClientSecure& c){c.configured=true;}
struct Stream {
 std::string bytes; size_t pos=0; bool neverClose=false, waitForever=false;
 int available(){return waitForever?0:static_cast<int>(bytes.size()-pos);}
 bool connected(){return neverClose||pos<bytes.size();}
 int read(uint8_t* out,size_t n){assert(n>0&&n<=bytes.size()-pos);size_t count=n>7?7:n;memcpy(out,bytes.data()+pos,count);pos+=count;return count;}
};
constexpr int HTTPC_DISABLE_FOLLOW_REDIRECTS=0;
int code=200,declared=-1,gets=0,ended=0;bool stalled=false;
struct HTTPClient {
 bool http10=false,follow=false,identity=false;
 Stream stream{api,0,stalled,stalled};
 void useHTTP10(bool b){http10=b;}
 void setConnectTimeout(int n){assert(n==1800);}
 void setTimeout(int n){assert(n==1500);}
 void setFollowRedirects(int n){assert(n==0);follow=true;}
 bool begin(WiFiClientSecure& c,const char* url){assert(c.configured&&http10&&follow&&std::string(url)==kUrl);return true;}
 void addHeader(const char* key,const char* val){assert(!strcmp(key,"Accept-Encoding")&&!strcmp(val,"identity"));identity=true;}
 int GET(){assert(identity);++gets;return code;}
 Stream* getStreamPtr(){return &stream;}
 int getSize(){return declared;}
 void end(){++ended;}
};
namespace fonts{int Font0=0,Font2=2,Font4=4;}
struct Canvas{
 int x=0,y=0;const int* font=&fonts::Font0;std::vector<std::string> lines;
 void rect(int a,int b,int w,int h){assert(a>=0&&b>=0&&w>0&&h>0&&a+w<=240&&b+h<=135);}
 void fillScreen(int){lines.clear();}
 void fillRoundRect(int a,int b,int w,int h,int,int){rect(a,b,w,h);}
 void fillCircle(int a,int b,int r,int){rect(a-r,b-r,2*r+1,2*r+1);}
 void drawCircle(int a,int b,int r,int c){fillCircle(a,b,r,c);}
 void drawFastHLine(int a,int b,int w,int){rect(a,b,w,1);}
 void drawFastVLine(int a,int b,int h,int){rect(a,b,1,h);}
 void drawLine(int a,int b,int c,int d,int){rect(a,b,1,1);rect(c,d,1,1);}
 void fillTriangle(int a,int b,int c,int d,int e,int f,int k){drawLine(a,b,c,d,k);rect(e,f,1,1);}
 void setFont(const int* f){font=f;}
 void setTextSize(int n){assert(n==1);}
 void setTextColor(int,int){}
 void setCursor(int a,int b){x=a;y=b;}
 int textWidth(const char* s){return int(strlen(s))*(*font==0?6:*font==2?8:19);}
 void print(const char* s){rect(x,y,textWidth(s),*font==0?8:*font==2?16:26);lines.emplace_back(s);}
 bool has(const char* s){for(const auto& l:lines)if(l==s)return true;return false;}
}gCanvas;
'''
TEST = r'''
Sample parse(std::string s,int64_t t=epoch+300){return decode(s.data(),s.size(),t);}
std::string replace(std::string s,const std::string& a,const std::string& b){s.replace(s.find(a),a.size(),b);return s;}
int main(){
 auto sample=parse(api);assert(sample.stamp==epoch&&sample.temperatureTenths==290&&sample.humidity==77&&sample.day&&sample.code==0);
 const auto realApi=api;
 api=replace(api,"29.0","29");assert(parse(api).temperatureTenths==290);
 for(auto s:{replace(api,"29","null"),replace(api,"29","\"29\""),replace(api,"29","100"),
              replace(api,"77","101"),replace(api,"77","-1"),replace(api,"77","5.5"),
              replace(api,"\"is_day\":1","\"is_day\":2"),replace(api,"\"weather_code\":0","\"weather_code\":250"),
              std::string("{}"),std::string("{\"current\":[]}"),api.substr(0,api.size()-2),api+std::string(1200,' ')})
   assert(!parse(s).stamp);
 assert(!parse(api,0).stamp&&!parse(api,epoch-901).stamp&&!parse(api,epoch+86401).stamp);
 assert(parse(api,epoch+1800).stale(epoch+1800));
 char body[kBodyLimit+1];
 auto read=[&](Stream stream,int len,uint32_t cancelAt=0){return readBody(stream,len,body,
     []{return millis();},[]{delay(1);},[&]{return cancelAt&&millis()==cancelAt;});};
 assert(read(Stream{api},-1)==api.size());assert(read(Stream{api},api.size())==api.size());
 assert(!read(Stream{api},api.size()+1));assert(!read(Stream{api},1025));
 assert(read(Stream{std::string(1024,'x')},-1)==1024);assert(!read(Stream{std::string(1025,'x')},-1));
 tick=UINT32_MAX-400;const auto start=tick;assert(!read(Stream{"",0,true},-1));assert(tick-start==2500);
 const auto cancelledAt=tick+21;assert(!read(Stream{"",0,true},-1,cancelledAt));assert(tick==cancelledAt);
 Cache cache;cache.defer(UINT32_MAX-100);assert(!cache.due(10));assert(cache.due(kRetryMs));
 cache.accept(sample,tick,wall);assert(!cache.due(tick+kRefreshMs-1)&&cache.due(tick+kRefreshMs));
 auto older=sample;older.stamp-=900;cache.accept(older,tick+1,wall);assert(cache.sample.stamp==sample.stamp);
 assert(skyFor(3)==Sky::Cloud&&skyFor(48)==Sky::Fog&&skyFor(57)==Sky::Drizzle&&skyFor(82)==Sky::Rain);
 assert(skyFor(86)==Sky::Snow&&skyFor(99)==Sky::Storm&&skyFor(10)==Sky::Unknown);
 api=realApi;Sample out;assert(fetchPhuketWeather(out)==200&&out.stamp==epoch&&gets==1&&ended==1);
 code=302;out={};assert(fetchPhuketWeather(out)==302&&!out.stamp&&gets==2&&ended==2);
 code=200;declared=1025;assert(fetchPhuketWeather(out)==200&&!out.stamp);declared=-1;
 gInboxCancelRequested=true;assert(fetchPhuketWeather(out)==0&&!out.stamp&&gets==3);gInboxCancelRequested=false;
 stalled=true;const auto getStart=tick;assert(fetchPhuketWeather(out)==200&&!out.stamp&&tick-getStart==2500);stalled=false;
 for(bool* p:{&gScreenOffActive,&gLauncherVisible,&gSetupPortalActive,&gVoiceNoticeVisible,&gPendingRestart,
              &gInboxHttpBusy,&gPendingLogsUpload,&gPendingOtaCheckAction,&gPendingOtaApplyAction,
              &gVoiceReplyPending,&gG0VoiceHeld,&gVoiceCapturePreparing}){*p=true;servicePhuketWeather();*p=false;}
 for(bool* p:{&gDeviceSettings.screensaverEnabled,&gScreensaverActive,&gWifiReady,&httpAllowed}){
    *p=false;servicePhuketWeather();*p=true;}
 gUiMode=UiMode::Home;servicePhuketWeather();gUiMode=UiMode::PhuketWeather;
 gInboxAckQueue.push_back(1);servicePhuketWeather();gInboxAckQueue.clear();
 ESP.data=1000;servicePhuketWeather();ESP.data=90000;
 largest=1000;servicePhuketWeather();largest=32000;
 wall=0;servicePhuketWeather();wall=epoch+300;assert(starts==0);
 launchOk=false;servicePhuketWeather();assert(starts==1);launchOk=true;
 servicePhuketWeather();assert(starts==1);tick+=kRetryMs;servicePhuketWeather();assert(starts==2);
 InboxHttpResult response{429,{}};finishPhuketWeather(&response,false);assert(gPhuketWeather.intervalMs==kRefreshMs);
 response={200,sample};finishPhuketWeather(&response,true);assert(!gPhuketWeather.sample.stamp);
 renderPhuketWeather();assert(gCanvas.has("Weather unavailable")&&gCanvas.has("Open-Meteo"));
 gWifiReady=false;renderPhuketWeather();assert(gCanvas.has("Waiting for Wi-Fi"));gWifiReady=true;
 gInboxWeatherRequest=true;renderPhuketWeather();assert(gCanvas.has("Updating weather..."));gInboxWeatherRequest=false;
 finishPhuketWeather(&response,false);assert(gPhuketWeather.sample.stamp==epoch);
 renderPhuketWeather();assert(gCanvas.has("29.0")&&gCanvas.has("Humidity 77%")&&gCanvas.has("Clear skies"));
 wall=epoch+1800;renderPhuketWeather();assert(gCanvas.has("Stale 10:15 ICT"));
 for(unsigned w=0;w<100;++w)for(bool day:{false,true}){
  gPhuketWeather.sample.code=w;gPhuketWeather.sample.day=day;gPhuketWeather.sample.humidity=100;
  gPhuketWeather.sample.temperatureTenths=-600;renderPhuketWeather();assert(gCanvas.has("Humidity 100%"));
 }
 wall=epoch+86401;renderPhuketWeather();assert(gCanvas.has("Weather unavailable"));
 puts("PASS actual Phuket Weather: JSON/ranges, capped HTTP framing/timeout/cancel, TLS request boundaries, refresh guards/cache, stale/offline states and all 200 icon variants within 240x135");
}
'''
loop = (SRC / 'main_parts/061_main.cpp.inc').read_text()
assert loop.index('traceUiService("serviceAutoInboxPoll"') < loop.index('  servicePhuketWeather();')
mode = (SRC / 'main_parts/024_main.cpp.inc').read_text()
assert 'gUiMode == UiMode::PhuketWeather && gInboxWeatherRequest' in mode
with tempfile.TemporaryDirectory(prefix='s1-weather-') as d:
    cpp = Path(d) / 'test.cpp'
    binary = Path(d) / 'test'
    cpp.write_text(STUB + '\n#define time fakeTime\n' + APP + '\n#undef time\n' + TEST)
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O1', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-no-pie', f'-I{SRC}', '-isystem', str(JSON),
                    str(cpp), '-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True, timeout=30)
