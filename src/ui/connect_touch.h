#include "ui_language.h"
#pragma once
#include <WiFi.h>
#include <Preferences.h>
namespace ConnectTouch {
static bool active=false,dirty=true,connecting=false;
static int state=0,page=0,count=0;
static uint32_t started=0;
static String ssid,key,status;
static bool caps=false,symbols=false;
static void beginSaved(){Preferences p;p.begin("desk-net",true);ssid=p.getString("ssid","");key=p.getString("key","");p.end();WiFi.mode(WIFI_STA);if(ssid.length())WiFi.begin(ssid.c_str(),key.c_str());}
static void scan(){WiFi.scanDelete();WiFi.scanNetworks(true);state=0;count=0;page=0;status="Scanning...";dirty=true;}
static void open(){active=true;dirty=true;state=3;status=WiFi.status()==WL_CONNECTED?String("IP: ")+WiFi.localIP().toString():"Not connected";}
static void connect(){WiFi.begin(ssid.c_str(),key.c_str());connecting=true;started=millis();state=3;status="Connecting...";dirty=true;}
static const char* keys(){return symbols?"1234567890!@#$%^&*()-_+=/?:;.,":caps?"QWERTYUIOPASDFGHJKLZXCVBNM":"qwertyuiopasdfghjklzxcvbnm";}
static bool touch(int x,int y){
 if(y<22&&x<55){if(state==1){state=0;dirty=true;return false;}active=false;return true;}
 if(state==3){if(y>=108){if(x<120)scan();else {WiFi.disconnect();connecting=false;status="Disconnected";dirty=true;}}return false;}
 if(state==0){if(y>=108){if(x<80)page=max(0,page-1);else if(x<160)page=min(max(0,(count-1)/4),page+1);else scan();dirty=true;}
 else if(y>=24){int i=page*4+(y-24)/20;if(i<count){ssid=WiFi.SSID(i);key="";if(WiFi.encryptionType(i)==WIFI_AUTH_OPEN)connect();else {state=1;dirty=true;}}}return false;}
 if(state==1){if(y>=44&&y<104){int i=((y-44)/20)*10+x/24;const char* k=keys();if(i<(int)strlen(k)&&key.length()<63)key+=k[i];dirty=true;}
 else if(y>=108){int b=x/48;if(b==0)caps=!caps;else if(b==1)symbols=!symbols;else if(b==2&&key.length()<63)key+=' ';else if(b==3&&key.length())key.remove(key.length()-1);else if(b==4)connect();dirty=true;}return false;}return false;
}
static bool update(M5Canvas& c){
 if(state==0){int n=WiFi.scanComplete();if(n>=0&&status=="Scanning..."){count=n;status=n?"Select network":"No networks. RESCAN";dirty=true;}else if(n==WIFI_SCAN_FAILED&&status=="Scanning..."){status="Scan failed. RESCAN";dirty=true;}}
 if(connecting){if(WiFi.status()==WL_CONNECTED){connecting=false;Preferences p;p.begin("desk-net",false);p.putString("ssid",ssid);p.putString("key",key);p.end();status=String("IP: ")+WiFi.localIP().toString();dirty=true;}else if(millis()-started>20000){connecting=false;status="Failed. Check password / 2.4GHz";dirty=true;}}
 if(!dirty)return false;dirty=false;if(PigNews::language)c.setFont(&fonts::efontCN_12);else c.setFont(&fonts::Font0);c.fillSprite(0x2145);c.setTextSize(1);c.setTextDatum(lgfx::TL_DATUM);c.setTextColor(0xFFE0);c.drawString(PigNews::language?"< НАЗАД       СВЯЗЬ":"< BACK       CONNECT",4,6);c.drawLine(5,21,235,21,0xFFE0);
 if(state==3){c.setTextColor(0xEF5D);c.drawString(ssid.substring(0,32),5,32);c.drawString(UiLanguage::text(status),5,52);c.drawString(UiLanguage::text("Shared Wi-Fi for all modes"),5,78);c.setTextColor(0xFFE0);c.drawString(UiLanguage::text("SCAN / CONNECT"),5,118);c.drawString(UiLanguage::text("DISCONNECT"),145,118);}
 if(state==0){for(int r=0;r<4&&page*4+r<count;r++){int i=page*4+r,y=24+r*20;c.fillRect(5,y,230,18,0x3A8A);c.drawString(WiFi.SSID(i).substring(0,27),9,y+5);c.drawString(WiFi.encryptionType(i)==WIFI_AUTH_OPEN?"OPEN":"LOCK",205,y+5);}if(!count)c.drawString(UiLanguage::text(status),5,40);c.drawString(UiLanguage::text("< PREV     NEXT >    RESCAN"),5,118);}
 if(state==1){c.drawString(ssid.substring(0,32),5,25);String hidden;for(unsigned i=0;i<key.length();i++)hidden+='*';c.drawString(hidden.substring(max(0,(int)hidden.length()-35)),5,35);const char* k=keys();for(int i=0;i<(int)strlen(k);i++){int x=(i%10)*24,y=44+(i/10)*20;c.drawRect(x,y,23,19,0x3A8A);char s[2]={k[i],0};c.drawString(s,x+8,y+5);}c.drawString(UiLanguage::text("SHIFT   123    SPACE  DEL    OK"),2,118);}
 return true;
}
}
