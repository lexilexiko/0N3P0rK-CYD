#pragma once
#include <time.h>
#include "../core/live_weather.h"
#include <WiFi.h>
#include <Preferences.h>
namespace IdleClock {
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
 c.setFont(nullptr);c.setTextPadding(0);c.setTextDatum(lgfx::TC_DATUM);c.setTextSize(size);
 c.setTextColor(uint16_t(0));
 for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)if(dx||dy)c.drawString(text,x+dx,y+dy);
 c.setTextColor(uint16_t(0xFFFF));c.drawString(text,x,y);c.setTextSize(1);
}
static bool draw(M5Canvas& c){
 time_t now=time(nullptr);lastDraw=now;
 if(now>1700000000){struct tm tm;localtime_r(&now,&tm);char s[32];strftime(s,sizeof(s),"%H:%M:%S",&tm);outlined(c,s,120,2,2);strftime(s,sizeof(s),"%d.%m.%Y",&tm);outlined(c,s,120,20);}
 else outlined(c,"Connect Wi-Fi for time",120,2);
 // Tap still returns to the game; leave the pig unobstructed.
 c.setTextDatum(lgfx::TL_DATUM);return true;
}
}
