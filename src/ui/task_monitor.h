#pragma once
#include <Arduino.h>
#include <esp_heap_caps.h>
#include "connect_touch.h"
#include "files_touch.h"
#include "../modes/desk_touch.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
// Read-only diagnostics. No task suspension, extra task, sprite or SD access.
namespace TaskMonitor {
static bool active=false,dirty=true;
static uint32_t sampled=0;
static int selected=0,offset=0;
static bool confirm=false;
static const char* names[]={"WIFI","DESK","FILES","GPS","MESH","MP3","STOP ALL"};
static bool on(int r){return r==0?WiFi.getMode()!=WIFI_OFF:r==1?DeskTouch::active:r==2?FilesTouch::active:false;}
static void stopRow(int r){
 if(r==0||r==1||r==6){if(DeskTouch::active)DeskTouch::stop();}
 if(r==2||r==6)FilesTouch::active=false;
 if(r==0||r==6){ConnectTouch::connecting=false;WiFi.scanDelete();WiFi.disconnect(true,false);WiFi.mode(WIFI_OFF);}
}

struct Snapshot {
 uint32_t freeHeap,minHeap,largest,total,mhz,tasks,seconds,flash,sketch;
 bool operator==(const Snapshot& b) const {
  return freeHeap==b.freeHeap&&minHeap==b.minHeap&&largest==b.largest&&total==b.total&&mhz==b.mhz&&tasks==b.tasks&&seconds==b.seconds&&flash==b.flash&&sketch==b.sketch;
 }
};
static Snapshot previous={};
static void open(){active=true;dirty=true;selected=offset=0;confirm=false;sampled=millis()-1000;}
static bool touch(int x,int y){
 if(x<60&&y<22){active=false;return true;}
 if(y>=108){if(x<70){offset=max(0,offset-1);confirm=false;}else if(x<140){offset=min(2,offset+1);confirm=false;}else if(selected==6&&!confirm)confirm=true;else {stopRow(selected);confirm=false;}dirty=true;}
 else if(y>=44&&y<99){selected=offset+(y-44)/11;confirm=false;dirty=true;}
 return false;
}
static bool update(M5Canvas& c){
 uint32_t now=millis();if(!dirty&&uint32_t(now-sampled)<1000)return false;sampled=now;
 Snapshot s={heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
 heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
 heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
 heap_caps_get_total_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
 ESP.getCpuFreqMHz(),(uint32_t)uxTaskGetNumberOfTasks(),now/1000,ESP.getFlashChipSize(),ESP.getSketchSize()};
 if(!dirty&&s==previous)return false;previous=s;dirty=false;
 c.fillSprite(0x2145);c.setTextDatum(lgfx::TL_DATUM);c.setTextSize(1);c.setTextColor(0xFFE0);
 c.drawString("< BACK",5,6);c.setTextSize(2);c.drawString("TASKS",70,1);c.setTextSize(1);
 char line[64];int count=0;for(int i=0;i<6;i++)count+=on(i);
 snprintf(line,sizeof(line),"ON %d",count);c.drawString(line,200,6);c.drawLine(5,20,235,20,0x3A8A);
 c.setTextColor(0xEF5D);snprintf(line,sizeof(line),"FREE %uK  BIG %uK",s.freeHeap/1024,s.largest/1024);c.drawString(line,7,23);
 c.setTextColor(0x9CD3);snprintf(line,sizeof(line),"MIN %uK  INT %uK",s.minHeap/1024,s.freeHeap/1024);c.drawString(line,7,33);
 for(int i=0;i<5;i++){int r=offset+i,y=44+i*11;bool sel=r==selected;
 if(sel)c.fillRoundRect(4,y-1,232,11,2,0xFDB6);
 c.setTextColor(sel?0x2145:0xEF5D);c.drawString(names[r],8,y);
 const char* info=r==6?"ACTION":r>=3?"NOT PORTED":on(r)?"ON":"OFF";
 c.setTextDatum(lgfx::TR_DATUM);c.setTextColor(sel?0x2145:on(r)?0x07E0:0x9CD3);c.drawString(info,232,y);c.setTextDatum(lgfx::TL_DATUM);
 }
 c.setTextColor(0x9CD3);c.drawString("Select row, then STOP",5,101);
 c.setTextColor(0xFFE0);c.drawString("< PREV     NEXT >",5,119);c.drawString(confirm?"SURE?":"STOP",178,119);
 return true;
}
}
