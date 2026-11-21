#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
namespace Storage {
constexpr const char* DIR_TALK="/0N3P0rK/talk";
inline bool& mounted(){static bool value=false;return value;}
inline bool available(){return mounted();}
inline bool ensureDir(const char* path){return available() && (SD.exists(path)||SD.mkdir(path));}
inline bool begin(){
 if(mounted()) return true;
 // Built-in slot: VSPI, separate from display HSPI. No external wires.
 static SPIClass sdBus(VSPI);
 pinMode(5,OUTPUT);digitalWrite(5,HIGH);
 sdBus.begin(18,19,23,5);
 mounted()=SD.begin(5,sdBus,1000000,"/sd",1,false) && SD.cardType()!=CARD_NONE;
 if(!mounted()){SD.end();Serial.println("SD: no card or mount failed (check card / memory; no formatting performed)");return false;}
 Serial.printf("SD ready: %llu MB\n",SD.cardSize()/1024/1024);
 return true;
}
// Loot transfer is not ported yet: never claim or move files here.
inline uint8_t eatRandomLoot(uint8_t){return 0;}
inline uint8_t restoreWolfLoot(){return 0;}
}
