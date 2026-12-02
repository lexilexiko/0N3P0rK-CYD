#include "sfx.h"
#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
namespace SFX {
struct Note{uint16_t frequency,duration;};
static QueueHandle_t queue=nullptr;
static volatile uint8_t level=20, muted=0;
static volatile bool playing=false;
static void worker(void*){
 Note n;
 for(;;){
  if(xQueueReceive(queue,&n,portMAX_DELAY)!=pdTRUE)continue;
  if(muted||!level)continue;
  playing=true;
  uint32_t end=millis()+n.duration;
  // Short DAC square-wave bursts; yield each millisecond so Wi-Fi stays responsive.
  while(int32_t(end-millis())>0&&!muted&&level){
   uint32_t half=500000u/n.frequency;
   uint8_t amplitude=uint8_t(level*40u/100u);
   dacWrite(26,128+amplitude);delayMicroseconds(half);
   dacWrite(26,128-amplitude);delayMicroseconds(half);
   if(n.frequency) vTaskDelay(1);
  }
  dacWrite(26,128);playing=false;
 }
}
void init(){Preferences p;p.begin("pig-audio",true);level=min(uint8_t(100),p.getUChar("volume",20));p.end();dacWrite(26,128);queue=xQueueCreate(8,sizeof(Note));if(queue)xTaskCreate(worker,"pig-audio",2048,nullptr,1,nullptr);}
uint8_t volume(){return level;}
void setVolume(uint8_t v){level=min(uint8_t(100),v);Preferences p;p.begin("pig-audio",false);p.putUChar("volume",level);p.end();if(!level)stop();}
void tone(uint16_t f,uint16_t d){if(!queue||!f||!d||muted||!level)return;Note n={f,uint16_t(min(unsigned(d),500u))};xQueueSend(queue,&n,0);}
void play(Event e){switch(e){
 case OINK_HAPPY: tone(340,65);tone(210,95);break;
 case OINK_GRUNT: tone(140,95);tone(110,70);break;
 case OINK_SQUEAL: tone(750,70);tone(1100,95);break;
 case OINK_CURIOUS: tone(300,60);tone(480,85);break;
 case LEVEL_UP: case ACHIEVEMENT: tone(440,70);tone(660,70);tone(880,120);break;
 case JUMP: tone(350,40);tone(560,40);break;
 case WOLF: case WOLF_HIT: tone(120,100);break;
 case CLICK: case CONFIRM: case MENU_CLICK: tone(600,30);break;
 default: break;
}}
bool update(){return playing;}
bool isPlaying(){return playing;}
void stop(){if(queue)xQueueReset(queue);dacWrite(26,128);}
static void mask(uint8_t bit,bool on){if(on)muted|=bit;else muted&=~bit;if(on)stop();}
void setMuted(bool b){mask(MUTE_IR,b);}void setScreenOffMuted(bool b){mask(MUTE_SCREEN_OFF,b);}void setMp3Muted(bool b){mask(MUTE_MP3,b);}void setUploadMuted(bool b){mask(MUTE_UPLOAD,b);}
bool isMuted(){return muted!=0;}uint8_t muteMask(){return muted;}void refreshVolume(){}
}
