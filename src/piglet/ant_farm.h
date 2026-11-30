#pragma once
#include <M5Unified.h>
#include <Preferences.h>
#include "ground.h"
#include "trees.h"
namespace AntFarm {
static bool enabled=true;
static uint16_t food=12, colony=8, larvae=2;
static uint32_t lastTick=0;
static void save(){Preferences p;p.begin("pig-ants",false);p.putUShort("food",food);p.putUShort("colony",colony);p.putUShort("larvae",larvae);p.putBool("on",enabled);p.end();}
static void begin(){Preferences p;p.begin("pig-ants",true);food=p.getUShort("food",12);colony=p.getUShort("colony",8);larvae=p.getUShort("larvae",2);enabled=p.getBool("on",true);p.end();food=min(food,uint16_t(99));colony=constrain(colony,8,60);larvae=min(larvae,uint16_t(12));lastTick=millis();}
static void feed(){food=min(uint16_t(99),uint16_t(food+10));save();}
// One active-play minute per cycle; no offline starvation or catch-up.
static void update(){if(!enabled||millis()-lastTick<60000)return;lastTick=millis();if(food){food--;if(larvae&&colony<60){larvae--;colony++;}else if(larvae<12)larvae++;save();}}
static void draw(M5Canvas& c){
 const uint16_t tunnel=0xD4A0,ant=0x4208;
 const int width=c.width(),world=Trees::worldWidth(),phase=Ground::burrowScrollPhase();
 const uint32_t tick=millis()/180;
 auto screenX=[&](int x){return ((x+phase)%world+world)%world;};
 c.drawFastHLine(0,5,width,tunnel);c.drawFastHLine(0,10,width,tunnel);
 const int chambers=2+colony/10;
 for(int i=0;i<chambers;i++){
  int x=screenX(i*world/chambers);
  for(int copy=0;copy<2;copy++){
   int sx=x-copy*world;c.fillEllipse(sx,8,12,4,tunnel);c.drawLine(sx,2,sx,10,tunnel);
   if(i==0)for(int j=0;j<min(int(food),8);j++)c.drawPixel(sx-6+j*2,9,0x07E0);
   if(i==1)for(int j=0;j<min(int(larvae),6);j++)c.fillRect(sx-7+j*3,7,2,2,0xFFFF);
  }
 }
 for(int i=0;i<colony;i++){
  int dir=i%3==0?-1:1;
  int x=screenX(i*world/colony+dir*int(tick%world)*(i%2+1));
  for(int copy=0;copy<2;copy++){
   int sx=x-copy*world,y=i%2?7:4,head=sx+(dir>0?5:0);
   c.fillRect(sx+(dir>0?0:5),y+1,3,3,ant);c.fillRect(sx+(dir>0?3:2),y,3,3,ant);c.fillRect(head,y,2,2,ant);
   c.drawPixel(head+dir,y-1,ant);c.drawPixel(head+dir*2,y-2,ant);
   int swing=(tick+i)%2?1:-1;
   c.drawPixel(sx+1,y+4,ant);c.drawPixel(sx+2,y+4+swing,ant);c.drawPixel(sx+4,y+4,ant);c.drawPixel(sx+5,y+4-swing,ant);
  }
 }
}
}
