#pragma once
#include <time.h>
#include "ui_language.h"
#include "../core/live_weather.h"
#include <WiFi.h>
#include <Preferences.h>
namespace IdleClock {
static bool calendar=false, calendarDirty=true, forecast=false;
static int viewYear=0,viewMonth=0,selectedDay=0;
static void monthShift(int delta){viewMonth+=delta;if(viewMonth<0){viewMonth=11;--viewYear;}if(viewMonth>11){viewMonth=0;++viewYear;}viewYear=constrain(viewYear,1970,2099);selectedDay=0;}
static void calendarTouch(int x,int y){if(y<24){monthShift(x<120?-1:1);return;}if(y>=114){if(x<120){viewYear=0;selectedDay=0;}else calendar=false;return;}if(y>=40&&y<112){struct tm t={};t.tm_year=viewYear-1900;t.tm_mon=viewMonth;t.tm_mday=1;t.tm_hour=12;mktime(&t);int d=((y-40)/12)*7+x/34-(t.tm_wday+6)%7+1;t.tm_mon++;t.tm_mday=0;mktime(&t);if(d>=1&&d<=t.tm_mday)selectedDay=d;}}
static String holiday(int m,int d){const char* en="";const char* ru="";if(m==0&&d<=8){en="New Year holidays";ru="Новогодние праздники";}if(m==0&&d==7){en="Christmas";ru="Рождество";}if(m==1&&d==23){en="Defender Day";ru="День защитника Отечества";}if(m==2&&d==8){en="Women's Day";ru="8 Марта";}if(m==4&&d==1){en="Spring and Labour";ru="Праздник Весны и Труда";}if(m==4&&d==9){en="Victory Day";ru="День Победы";}if(m==5&&d==12){en="Russia Day";ru="День России";}if(m==10&&d==4){en="Unity Day";ru="День народного единства";}return PigNews::language?ru:en;}
static bool enabled=true, active=false, requested=false, ntpStarted=false;
static uint8_t delayMinutes=2;
static int utcOffset=0;
static uint32_t lastInput=0;
static time_t lastDraw=0;
static void applyZone(){char z[24];snprintf(z,sizeof(z),"UTC%+d",-utcOffset);setenv("TZ",z,1);tzset();}
static void begin(){Preferences p;p.begin("pig-clock",true);LiveWeather::enabled=p.getBool("realism",false);enabled=p.getBool("on",true);delayMinutes=p.getUChar("delay",2);utcOffset=p.getInt("utc",0);p.end();if(delayMinutes<1||delayMinutes>10)delayMinutes=2;if(utcOffset< -12||utcOffset>14)utcOffset=0;applyZone();lastInput=millis();}
static void save(){Preferences p;p.begin("pig-clock",false);p.putBool("realism",LiveWeather::enabled);p.putBool("on",enabled);p.putUChar("delay",delayMinutes);p.putInt("utc",utcOffset);p.end();applyZone();lastDraw=0;}
static void input(){lastInput=millis();}
static void update(){if(!ntpStarted&&WiFi.status()==WL_CONNECTED){configTime(0,0,"pool.ntp.org","time.google.com");applyZone();ntpStarted=true;}}
static void open(){active=true;lastDraw=0;}
static void outlined(M5Canvas& c,const String& text,int x,int y,int size=1){
 if(PigNews::language)c.setFont(&fonts::efontCN_12);else c.setFont(nullptr);c.setTextPadding(0);c.setTextDatum(lgfx::TC_DATUM);c.setTextSize(size);
 c.setTextColor(uint16_t(0));
 for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)if(dx||dy)c.drawString(UiLanguage::text(text),x+dx,y+dy);
 c.setTextColor(uint16_t(0xFFFF));c.drawString(UiLanguage::text(text),x,y);c.setTextSize(1);
}
static bool draw(M5Canvas& c){
 time_t now=time(nullptr);
 if(calendar){
  struct tm t;localtime_r(&now,&t);
  if(!viewYear){viewYear=t.tm_year+1900;viewMonth=t.tm_mon;selectedDay=t.tm_mday;}
  c.fillSprite(0x1082);
  char label[40];snprintf(label,sizeof(label),"<   %02d / %04d   >",viewMonth+1,viewYear);outlined(c,label,120,1);
  String h=holiday(viewMonth,selectedDay);outlined(c,h.length()?h:(PigNews::language?"Выберите день":"Select a day"),120,15);
  for(int i=0;i<7;i++){const char* en[]={"Mo","Tu","We","Th","Fr","Sa","Su"};const char* ru[]={"Пн","Вт","Ср","Чт","Пт","Сб","Вс"};outlined(c,PigNews::language?ru[i]:en[i],17+i*34,28);}
  struct tm firstTm={};firstTm.tm_year=viewYear-1900;firstTm.tm_mon=viewMonth;firstTm.tm_mday=1;firstTm.tm_hour=12;mktime(&firstTm);int first=(firstTm.tm_wday+6)%7;
  firstTm.tm_mon++;firstTm.tm_mday=0;mktime(&firstTm);int count=firstTm.tm_mday;
  for(int d=1;d<=count;d++){int cell=first+d-1,x=17+(cell%7)*34,y=40+(cell/7)*12;
   if(cell%7>=5||holiday(viewMonth,d).length())c.fillRect(x-14,y,28,12,0x7800);
   if(d==t.tm_mday&&viewMonth==t.tm_mon&&viewYear==t.tm_year+1900)c.drawRect(x-15,y,30,12,0xFFE0);
   if(d==selectedDay)c.drawRect(x-13,y,26,12,0x07E0);
   outlined(c,String(d),x,y);
  }
  outlined(c,PigNews::language?"Сегодня":"Today",60,118);outlined(c,PigNews::language?"Назад":"Back",205,118);return true;
 }
 lastDraw=now;
 if(now>1700000000){struct tm tm;localtime_r(&now,&tm);char s[32];strftime(s,sizeof(s),"%H:%M:%S",&tm);outlined(c,s,120,2,2);strftime(s,sizeof(s),"%d.%m.%Y",&tm);outlined(c,s,120,20);}
 else outlined(c,"Connect Wi-Fi for time",120,2);
 // Tap still returns to the game; leave the pig unobstructed.
 c.setTextDatum(lgfx::TL_DATUM);return true;
}
}
