#pragma once
#include <time.h>
#include <Preferences.h>
#include "../audio/sfx.h"
#include "ui_language.h"
namespace PigAlarm {
static bool page=false,enabled=false,ringing=false;
static uint8_t hour=7,minute=0,days=127;
static int64_t lastMinute=-1;
static uint32_t started=0,lastBeep=0,snooze=0;
static bool snoozed=false;
static void save(){Preferences p;p.begin("pig-alarm",false);p.putBool("on",enabled);p.putUChar("hour",hour);p.putUChar("minute",minute);p.putUChar("days",days);p.end();}
static void begin(){Preferences p;p.begin("pig-alarm",true);enabled=p.getBool("on",false);hour=p.getUChar("hour",7)%24;minute=p.getUChar("minute",0)%60;days=p.getUChar("days",127)&127;p.end();}
static void start(){ringing=true;page=true;started=millis();lastBeep=millis()-2000;}
static void update(){time_t now=time(nullptr);if(now>1700000000){int64_t slot=now/60;if(slot!=lastMinute){bool fresh=lastMinute!=-1;lastMinute=slot;struct tm t;localtime_r(&now,&t);if(fresh&&enabled&&!ringing&&!snoozed&&hour==t.tm_hour&&minute==t.tm_min&&(days&(1<<((t.tm_wday+6)%7))))start();}}
 if(snoozed&&int32_t(millis()-snooze)>=0){snoozed=false;start();}
 if(ringing){if(millis()-started>=180000){ringing=false;SFX::stop();}else if(millis()-lastBeep>=2000){lastBeep=millis();SFX::tone(660,180);SFX::tone(880,180);SFX::tone(660,180);}}
}
static String tr(const char* en,const char* ru){return PigNews::language?ru:en;}
static void text(M5Canvas& c,String s,int x,int y){c.setTextDatum(lgfx::TC_DATUM);c.setTextColor(uint16_t(0xFFFF));c.drawString(s,x,y);}
static void draw(M5Canvas& c){c.fillSprite(0x1082);c.setTextSize(1);c.setFont(PigNews::language?&fonts::efontCN_12:nullptr);c.setTextPadding(0);
 text(c,tr("ALARM","БУДИЛЬНИК"),120,2);
 if(ringing){text(c,tr("Time to wake up!","Пора просыпаться!"),120,35);text(c,tr("Snooze 5 min","Ещё 5 минут"),60,85);text(c,tr("Dismiss","Выключить"),180,85);return;}
 char b[16];snprintf(b,sizeof(b),"%02u : %02u",hour,minute);text(c,b,120,24);text(c,"-     +",60,43);text(c,"-     +",180,43);
 text(c,enabled?tr("ON","ВКЛ"):tr("OFF","ВЫКЛ"),120,61);
 const char* en[]={"Mo","Tu","We","Th","Fr","Sa","Su"};const char* ru[]={"Пн","Вт","Ср","Чт","Пт","Сб","Вс"};for(int i=0;i<7;i++){if(days&(1<<i))c.drawRect(i*34+1,82,32,21,0x07E0);text(c,PigNews::language?ru[i]:en[i],i*34+17,85);}
 text(c,tr("Back","Назад"),35,117);text(c,SFX::volume()?tr("Test sound","Проверка"):tr("Volume is zero!","Громкость 0!"),165,117);
}
static void touch(int x,int y){if(ringing){ringing=false;SFX::stop();if(x<120){snoozed=true;snooze=millis()+300000;}else{snoozed=false;page=false;}return;}
 if(y>=112){if(x<80)page=false;else{SFX::tone(660,180);SFX::tone(880,180);}return;}
 if(y>=82&&y<108){days^=1<<min(6,x/34);save();return;}
 if(y>=59&&y<81){enabled=!enabled;if(!enabled)snoozed=false;save();return;}
 if(y>=20&&y<59){int delta=(x%120<60)?-1:1;if(x<120)hour=(hour+24+delta)%24;else minute=(minute+60+delta)%60;save();}
}
}
