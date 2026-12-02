#pragma once
#include <WiFi.h>
#include <atomic>
#include <AudioGeneratorMP3.h>
#include <AudioFileSourceICYStream.h>
#include <AudioFileSourceBuffer.h>
#include <AudioOutput.h>
#include <freertos/task.h>
#include "ui_language.h"
#include "../audio/sfx.h"
// Use DAC2 ONLY: DAC1/GPIO25 belongs to the touch controller.
namespace PigRadio {
static bool page=false,dirty=true;
static volatile bool busy=false;
static volatile int state=0;
struct Station { const char* name; const char* url; };
// Keep presets in flash; only one decoder and stream run at a time.
static constexpr Station russian[]={
 {"Европа Плюс", "http://ep128.hostingradio.ru:8030/ep128"},
 {"Дорожное радио", "http://dorognoe.hostingradio.ru:8000/radio"},
 {"Ретро FM", "http://retroserver.streamr.ru:8043/retro128"},
 {"Авторадио", "http://ic7.101.ru:8000/a100"},
 {"Радио Energy", "http://ic7.101.ru:8000/a99"},
 {"Радио Дача", "http://listen.vdfm.ru:8000/dacha"}
};
static constexpr Station english[]={
 {"Classic FM (UK)", "http://media-ice.musicradio.com/ClassicFMMP3"},
 {"Capital (UK)", "http://media-ice.musicradio.com/CapitalMP3"},
 {"Smooth (UK)", "http://media-ice.musicradio.com/SmoothLondonMP3"},
 {"FIP (France)", "http://icecast.radiofrance.fr/fip-midfi.mp3"},
 {"France Musique", "http://icecast.radiofrance.fr/francemusique-midfi.mp3"},
 {"SomaFM Groove Salad", "http://ice5.somafm.com/groovesalad-128-mp3"}
};
static constexpr unsigned count=6;
static_assert(sizeof(russian)/sizeof(*russian)==count && sizeof(english)/sizeof(*english)==count,"Preset count");
static unsigned indexByLanguage[2]={};
// A single atomic request carries both the selected preset and playback flag.
static std::atomic<unsigned> request{0};
static unsigned language(){return PigNews::language?1:0;}
static unsigned preset(){return language()*count+indexByLanguage[language()];}
static const Station& station(unsigned n){return n>=count?russian[n-count]:english[n];}
class Speaker: public AudioOutput {
 uint8_t bytes[256]; size_t used=0;
 public:
 bool begin() override{return true;}
 bool SetRate(int rate) override{hertz=rate;return true;}
 bool ConsumeSample(int16_t s[2]) override {
  int32_t mono=(int32_t(s[0])+s[1])/2;
  int32_t value=128+mono*int(SFX::volume())/100/1024;
  dacWrite(26,constrain(value,0,255));
  return true;
 }
 bool stop() override{used=0;dacWrite(26,128);return true;}
};
static void worker(void*){
 for(;;){unsigned job=request.load();if(!(job&1)){vTaskDelay(pdMS_TO_TICKS(20));continue;}
 busy=true;state=1;
 if(WiFi.status()!=WL_CONNECTED){state=3;request.compare_exchange_strong(job,job&~1u);busy=false;continue;}
 SFX::setMp3Muted(true);vTaskDelay(pdMS_TO_TICKS(30));
 {
 AudioFileSourceICYStream stream;
 // Public direct stream; personal listening only. No browser/player page.
 bool ok=stream.open(station(job>>1).url);
 if(ok&&request.load()==job){AudioFileSourceBuffer buffer(&stream,4096);Speaker speaker;AudioGeneratorMP3 mp3;
 if(mp3.begin(&buffer,&speaker)){state=2;while(state!=5&&request.load()==job&&WiFi.status()==WL_CONNECTED&&mp3.isRunning()){if(!mp3.loop())break;vTaskDelay(1);}mp3.stop();}else state=4;
 speaker.stop();buffer.close();}
 stream.close();
 }
 bool failed=request.compare_exchange_strong(job,job&~1u);SFX::setMp3Muted(false);dacWrite(26,128);busy=false;if(failed&&state!=4)state=5;else if(!failed)state=0;
 }
}
static void begin(){if(xTaskCreate(worker,"pig-radio",6144,nullptr,1,nullptr)!=pdPASS)state=4;}
static void stop(){request.store(preset()<<1);}
static void open(){page=true;dirty=true;}
static String tr(const char* en,const char* ru){return PigNews::language?ru:en;}
static bool draw(M5Canvas& c){static int oldState=-1,oldVolume=-1;if(oldState!=state||oldVolume!=SFX::volume()){dirty=true;oldState=state;oldVolume=SFX::volume();}if(!dirty)return false;dirty=false;
 c.fillSprite(0x1082);c.setTextSize(1);c.setFont(PigNews::language?&fonts::efontCN_12:nullptr);c.setTextDatum(lgfx::TC_DATUM);c.setTextColor(0xFFFF);c.setTextPadding(0);
 c.drawString(tr("INTERNET RADIO","ИНТЕРНЕТ-РАДИО"),120,3);c.drawString(station(preset()).name,120,24);
 c.drawString(String(indexByLanguage[language()]+1)+" / "+count,120,36);c.drawString("<",20,26);c.drawString(">",220,26);
 String status=tr("Stopped","Остановлено");if(state==1)status=tr("Connecting...","Подключение...");if(state==2)status=tr("Playing","Играет");if(state==3)status=tr("Connect Wi-Fi in CONNECT","Подключите Wi-Fi в CONNECT");if(state==4)status=tr("Could not start audio","Не удалось запустить звук");if(state==5)status=tr("Stream lost. Try again","Поток недоступен. Повторите");c.drawString(status,120,48);
 c.drawString(tr("Volume","Громкость")+": "+SFX::volume()+"%",120,72);c.drawString("-",27,72);c.drawString("+",213,72);
 c.drawString(request.load()&1?tr("STOP","СТОП"):tr("PLAY","СЛУШАТЬ"),120,96);c.drawString(tr("Back (stops radio)","Назад (выключить радио)"),120,118);return true;}
static void touch(int x,int y){dirty=true;if(y>=113){stop();page=false;return;}if(y>=67&&y<91){SFX::setVolume(constrain(int(SFX::volume())+(x<120?-10:10),0,100));return;}if(y>=91){if(request.load()&1)stop();else request.store((preset()<<1)|1);return;}if(y>=17&&y<46&& (x<55||x>=185)){auto& n=indexByLanguage[language()];n=(n+count+(x<55?-1:1))%count;request.store((preset()<<1)|(request.load()&1));}}
}
