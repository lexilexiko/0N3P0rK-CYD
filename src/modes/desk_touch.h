#pragma once
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <esp_system.h>
#include <Preferences.h>
#include "desk_script.h"
// Adapted from the user's deskview.cpp: same JPEG chunks and zoom commands.
namespace DeskTouch {
static WiFiUDP udp;
static WebServer web(80);
static bool active=false,dirty=true,havePeer=false,paused=false;
static char password[17];
static Preferences prefs;
static bool configuring=false,connecting=false,pending=false;
static String ssid,key;
static uint32_t connectAt=0;
static IPAddress candidate;
static uint16_t candidatePort=0;
static uint8_t* buf=nullptr;
static uint32_t fid=0,mask=0,started=0,lastRx=0;
static uint8_t need=0;
static bool seenFrame=false;
static uint16_t finalLen=0;
static IPAddress peer;
static uint16_t peerPort=0;
static bool start(){
 buf=(uint8_t*)malloc(16800);if(!buf)return false;
 configuring=false;connecting=WiFi.status()!=WL_CONNECTED;
 connectAt=millis();
 if(!connecting&&!udp.begin(1234)){free(buf);buf=nullptr;return false;}
 active=true;dirty=true;havePeer=false;paused=false;pending=false;mask=0;need=0;seenFrame=false;
 return true;
}
static void command(const char* cmd){
 if(!havePeer)return;
 udp.beginPacket(peer,peerPort);udp.print(cmd);udp.endPacket();
}
static void stop(){command("STOP");udp.stop();web.stop();free(buf);buf=nullptr;active=false;havePeer=false;}
static bool touch(int x,int y){
 if(y<22&&x<55){stop();return true;}
 if(pending&&y>=22&&y<112){
  if(x>=120){peer=candidate;peerPort=candidatePort;havePeer=true;}
  pending=false;mask=0;need=0;seenFrame=false;dirty=true;return false;
 }
 if(y>=112){
 if(x<48){paused=!paused;dirty=true;}
 else if(x<96)command("Z+");else if(x<144)command("Z-");else if(x<192)command("Z0");else {havePeer=false;pending=false;mask=0;need=0;dirty=true;}
 }else if(havePeer){if(x<60)command("L");else if(x>180)command("R");else if(y<65)command("U");else command("D");}
 return false;
}
static void chrome(M5Canvas& c){
 // No solid bars: labels sit on the background.
 c.setTextSize(1);c.setTextDatum(lgfx::TL_DATUM);c.setTextColor(0xFFE0);
 c.drawString("< BACK      DESK",4,5);
 c.drawString(paused?"PLAY":"PAUSE",3,120);c.drawString("ZOOM+",50,120);c.drawString("ZOOM-",98,120);c.drawString("RESET",146,120);c.drawString("PAIR",195,120);
}
// Draw readable transparent hints directly over each new desktop frame.
static void overlay(lgfx::LGFX_Device& screen){
 screen.setTextSize(1);screen.setTextDatum(lgfx::TL_DATUM);
 auto label=[&](const char* text,int x,int y){
  screen.setTextColor(0x0000);screen.drawString(text,x+1,y+1);
  screen.setTextColor(0xFFE0);screen.drawString(text,x,y);
 };
 label("< BACK    DESK",4,5);
 const int y=120*screen.height()/135;
 label(paused?"PLAY":"PAUSE",3,y);
 label("ZOOM+",50*screen.width()/240,y);
 label("ZOOM-",98*screen.width()/240,y);
 label("RESET",146*screen.width()/240,y);
 label("PAIR",195*screen.width()/240,y);
}
static void setupScreen(M5Canvas& c){
 c.fillSprite(0x2145);chrome(c);c.setTextColor(0xEF5D);
 if(pending){
 c.drawString("Allow screen from PC?",5,32);c.drawString(candidate.toString(),5,48);
 c.drawString("NO                  YES",15,85);return;
 }
 if(connecting){c.drawString("Open CONNECT in main menu",5,35);c.drawString("Connect to home Wi-Fi first",5,52);return;}
 if(configuring){
 c.drawString("1 Wi-Fi: PIG-DESK",5,25);c.drawString(String("PW: ")+password,5,38);
 c.drawString("2 Browser: 192.168.4.1",5,54);c.drawString("Enter home Wi-Fi there",5,70);
 }else{
 c.drawString(String("IP: ")+WiFi.localIP().toString(),5,28);
 c.drawString("Run your OLD script on PC:",5,45);
 c.drawString(String("python on3desk.py ")+WiFi.localIP().toString(),5,60);
 c.drawString("Same home Wi-Fi. Then allow PC.",5,84);
 }

}
static bool update(M5Canvas& c, lgfx::LGFX_Device& screen){
 web.handleClient();
 if(connecting){
  if(WiFi.status()==WL_CONNECTED){
   connecting=false;configuring=false;WiFi.softAPdisconnect(true);WiFi.mode(WIFI_STA);
   if(!udp.begin(1234)){stop();return false;}dirty=true;
  }else if(millis()-connectAt>20000){connectAt=millis();dirty=true;}
 }
 bool changed=dirty;
 if(dirty){
  if(!havePeer)setupScreen(c);else {c.fillSprite(0);chrome(c);}
  c.pushRotateZoom(&screen,screen.width()/2.0f,screen.height()/2.0f,0,screen.width()/240.0f,screen.height()/135.0f);
  dirty=false;
 }
 for(int k=0;k<12;k++){
 int n=udp.parsePacket();if(!n)break;
 if(n<8||n>1407){udp.flush();continue;}
 uint8_t pkt[1407];int got=udp.read(pkt,sizeof(pkt));
 if(got!=n||pkt[0]!=0xAA)continue;
 if(havePeer&&(udp.remoteIP()!=peer||udp.remotePort()!=peerPort))continue;
 uint32_t id=uint32_t(pkt[1])|(uint32_t(pkt[2])<<8)|(uint32_t(pkt[3])<<16)|(uint32_t(pkt[4])<<24);
 uint8_t count=pkt[5],idx=pkt[6];int len=got-7;
 if(!count||count>12||idx>=count||len<1||len>1400||(idx+1<count&&len!=1400))continue;
 if(!havePeer){
 if(!pending){candidate=udp.remoteIP();candidatePort=udp.remotePort();pending=true;dirty=true;}
 continue;
 }
 if(paused)continue;
 // Never mix frames or restart on an older, reordered datagram.
 if(seenFrame && id!=fid && int32_t(id-fid)<=0)continue;
 if(!seenFrame||id!=fid){fid=id;need=count;mask=0;finalLen=0;started=millis();seenFrame=true;}
 if(!need||count!=need||millis()-started>300)continue;
 if(mask&(1UL<<idx))continue;
 memcpy(buf+idx*1400,pkt+7,len);mask|=1UL<<idx;
 if(idx+1==count)finalLen=len;
 if(mask==((1UL<<count)-1)){
 size_t total=(count-1)*1400+finalLen;
 if(total>=4&&buf[0]==0xFF&&buf[1]==0xD8&&buf[total-2]==0xFF&&buf[total-1]==0xD9){
 // Decode directly to the RGB565 display, bypassing the RGB332 scene frame.
 // Fill the entire CYD display; controls remain transparent overlays.
 screen.drawJpg(buf,total,0,0,screen.width(),screen.height(),0,0,
                screen.width()/240.0f,screen.height()/135.0f);
 overlay(screen);
 changed=true;lastRx=millis();}
 mask=0;need=0;
 }
 }
 return changed;
}
}
