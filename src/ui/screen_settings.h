#pragma once
#include <Preferences.h>
namespace ScreenSettings {
static uint8_t brightness=160, rotation=1;
static bool changed=false;
static void load(){Preferences p;p.begin("pig-screen",true);brightness=p.getUChar("bright",160);rotation=p.getUChar("rotate",1);p.end();brightness=constrain(brightness,32,255);rotation%=4;}
static void adjust(int row,int dir){
 if(row==0)brightness=constrain(int(brightness)+dir*16,32,255);
 else if(row==1)rotation=(rotation+dir+4)%4;
 else {brightness=160;rotation=1;}
 changed=true;
}
template<class T> static void apply(T& lcd,bool save=false){lcd.setRotation(rotation);lcd.setBrightness(brightness);lcd.fillScreen(0);if(save){Preferences p;p.begin("pig-screen",false);p.putUChar("bright",brightness);p.putUChar("rotate",rotation);p.end();}changed=false;}
}
