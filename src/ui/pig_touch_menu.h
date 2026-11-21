#pragma once
#include "../core/config.h"
#include "screen_settings.h"
#include "../piglet/scene_layers.h"
#include "../piglet/wolf.h"
#include "../piglet/mood.h"
#include "../core/xp.h"
#include "../piglet/cards_table.h"
#include "../piglet/props.h"
namespace PigMenu {
enum Page { ROOT, PIG, TREES, EFFECTS, OTHER, FLORA, CODE, SCREEN };
static Page page=ROOT;
static bool deskRequested=false,connectRequested=false,filesRequested=false,taskRequested=false;
static int offset=0, selected=0;
static String codeInput,codeStatus;
static bool codeNumbers=false;
static const char* codeKeys(){return codeNumbers?"1234567890":"qwertyuiopasdfghjklzxcvbnm";}
static void submitCode(){
 String value=codeInput;value.toLowerCase();
 if(value=="l3xik0"){XP::unlockAll();codeStatus="ALL OPEN";}
 else if(value=="p0rkp0rk"||value=="pork4"||value=="o1nk4"){
  Props::unlockAllFour();codeStatus="PROPS OPEN";
 }else codeStatus="NOPE";
 codeInput="";
}

struct Item { const char* label; uint8_t* value; bool* toggle; int lo,hi,step; int target; const char* const* names; };
static const char* const skins[]={"CLASSIC","BLUSH","HOG","ZOMBIE","RETRO","SHADOW","CANDY","GOLD","DIRTY","BOAR"};
static const char* const seasons[]={"AUTO","SPRING","SUMMER","AUTUMN","WINTER","RETRO","NOIR","CITY","DESERT"};
static const char* const skies[]={"AUTO","DAY","NIGHT"};
static Item* list(int& n) {
 auto& p=Config::personality();
 static Item pig[]={
 {"CODE",nullptr,nullptr,0,0,0,CODE,nullptr},
 {"PET",nullptr,nullptr,0,0,0,-3,nullptr},
 {"FEED",nullptr,nullptr,0,0,0,-4,nullptr},
 {"SKIN",&p.pigSkin,nullptr,0,9,1,-1,skins},
 {"TUSKS",nullptr,&p.tusksEnabled,0,1,1,-1,nullptr},
 {"SEASON",&p.seasonMode,nullptr,0,8,1,-1,seasons},
 {"SKY",&p.skyMode,nullptr,0,2,1,-1,skies},
 {"FIELD",nullptr,nullptr,240,1230,50,-2,nullptr},
 {"SCROLL",&p.scrollSpeed,nullptr,1,10,1,-1,nullptr},
 {"TREES",nullptr,nullptr,0,0,0,TREES,nullptr},
 {"EFFECTS",nullptr,nullptr,0,0,0,EFFECTS,nullptr},
 {"OTHER",nullptr,nullptr,0,0,0,OTHER,nullptr}};
 static Item trees[]={
 {"FLORA",nullptr,nullptr,0,0,0,FLORA,nullptr},
 {"TREES",nullptr,&SceneLayers::trees,0,1,1,-1,nullptr}};
 static Item effects[]={
 {"WEATHER",nullptr,&SceneLayers::weather,0,1,1,-1,nullptr},
 {"GRASS BACK",nullptr,&SceneLayers::grassBack,0,1,1,-1,nullptr},
 {"GRASS FRONT",nullptr,&SceneLayers::grassFront,0,1,1,-1,nullptr},
 {"SEASON FX",nullptr,&SceneLayers::seasonFx,0,1,1,-1,nullptr},
 {"MOOD",nullptr,&SceneLayers::mood,0,1,1,-1,nullptr}};
 static Item other[]={
 {"LIFE",nullptr,&p.freeLife,0,1,1,-1,nullptr},
 {"WOLF",nullptr,&p.wolfEnabled,0,1,1,-1,nullptr},
 {"PROPS",nullptr,&p.propsEnabled,0,1,1,-1,nullptr},
 {"FRIEND",nullptr,&p.friendEnabled,0,1,1,-1,nullptr},
 {"CARDS",nullptr,&p.cardsEnabled,0,1,1,-1,nullptr},
 {"SHOW PIG",nullptr,&SceneLayers::pig,0,1,1,-1,nullptr},
 {"TALK SEC",&p.talkIntervalSec,nullptr,2,10,1,-1,nullptr},
 {"UNDERGROUND",nullptr,&SceneLayers::underground,0,1,1,-1,nullptr}};
 static Item flora[]={
 {"FRUIT TREES",&p.fruitTreeCount,nullptr,1,3,1,-1,nullptr},
 {"DECOR TREES",&p.decorTreeCount,nullptr,1,3,1,-1,nullptr},
 {"BUSHES",&p.bushCount,nullptr,1,3,1,-1,nullptr}};
 switch(page){case PIG:n=12;return pig;case TREES:n=2;return trees;case EFFECTS:n=5;return effects;case OTHER:n=8;return other;case FLORA:n=3;return flora;default:n=0;return nullptr;}
}
static void open(){page=ROOT;offset=selected=0;}
static void change(Item& item,int dir) {
 auto& p=Config::personality();
 if(item.target==-3){Mood::pet();return;}
 if(item.target==-4){Mood::feed();return;}
 if(item.target>=0){page=Page(item.target);offset=selected=0;if(page==CODE){codeInput="";codeStatus="TYPE GAME CODE";codeNumbers=false;}return;}
 if(item.toggle){*item.toggle=!*item.toggle;if(item.toggle==&p.wolfEnabled){SceneLayers::wolf=p.wolfEnabled;if(!p.wolfEnabled)Wolf::reset();}return;}
 int v=item.target==-2?p.fieldWidth:*item.value;
 v+=dir*item.step;if(v>item.hi)v=item.lo;if(v<item.lo)v=item.hi;
 if(item.value==&p.pigSkin && XP::isSkinLocked(v)){Mood::say("SKIN LOCKED");return;}
 if(item.value==&p.seasonMode && XP::isSeasonLocked(v)){Mood::say("SEASON LOCKED");return;}
 if(item.target==-2)p.fieldWidth=v;else *item.value=v;
}
// Returns true only when closing the menu back to the scene.
static bool touch(int x,int y) {
 if(y<22&&x<55){if(page==ROOT)return true;page=(page==FLORA?TREES:((page==PIG||page==SCREEN)?ROOT:PIG));offset=selected=0;return false;}
 if(page==CODE){
  if(y>=44&&y<104){int i=((y-44)/20)*10+x/24;const char* k=codeKeys();if(i>=0&&i<(int)strlen(k)&&codeInput.length()<16){codeInput+=k[i];codeStatus="";}}
  else if(y>=108){if(x<80)codeNumbers=!codeNumbers;else if(x<160){if(codeInput.length())codeInput.remove(codeInput.length()-1);}else submitCode();}
  return false;
 }
 if(page==SCREEN){if(y>=24&&y<84)ScreenSettings::adjust((y-24)/20,x<120?-1:1);return false;}
 if(page==ROOT){
  if(y>=108){if(x<120)offset=max(0,offset-4);else offset=min(4,offset+4);return false;}
  if(y>=24&&y<104){int i=offset+(y-24)/20;
   if(i==0){page=SCREEN;offset=selected=0;}
   else if(i==1){page=PIG;offset=selected=0;}
   else if(i==2)connectRequested=true;
   else if(i==3)filesRequested=true;
   else if(i==4)deskRequested=true;
   else if(i==6)taskRequested=true;
   else if(i==5)Mood::say("MP3 NOT PORTED");
  }return false;
 }
 int n;Item* items=list(n);
 if(y>=108){if(x<80)offset=max(0,offset-4);else if(x>=160)offset=min(max(0,n-4),offset+4);return false;}
 if(y>=24&&y<104){int i=offset+(y-24)/20;if(i<n){selected=i;change(items[i],x<120?-1:1);if(CardsTable::isActive())return true;}}return false;
}
static void draw(M5Canvas& c){
 const uint16_t bg=0x2145,panel=0x3A8A,title=0xFFE0,text=0xEF5D,dim=0x9CD3,sel=0xFDB6;
 c.fillSprite(bg);c.setTextSize(2);c.setTextDatum(lgfx::TC_DATUM);c.setTextColor(title);
 const char* titles[]={"0N3P0rK","PIG","TREES","EFFECTS","OTHER","FLORA","CODE","SCREEN"};
 c.drawString(titles[page],120,2);c.drawLine(10,20,230,20,title);
 c.setTextSize(1);c.setTextDatum(lgfx::TL_DATUM);c.drawString("< BACK",5,6);
 if(page==CODE){
 c.setTextColor(text);c.drawString(codeInput.length()?codeInput:codeStatus,6,28);
 const char* k=codeKeys();
 for(int i=0;i<(int)strlen(k);i++){int x=(i%10)*24,y=44+(i/10)*20;c.fillRect(x+1,y,22,19,panel);char b[2]={k[i],0};c.drawString(b,x+8,y+5);}
 c.setTextColor(title);c.drawString(codeNumbers?"ABC":"123",12,117);c.drawString("DEL",100,117);c.drawString("OK",190,117);return;
 }
 if(page==SCREEN){
 const char* rows[]={"BRIGHTNESS","ROTATION","RESET SCREEN"};
 for(int i=0;i<3;i++){int y=24+i*20;c.fillRect(5,y-1,230,18,panel);c.setTextColor(text);c.drawString(rows[i],12,y+5);String v=i==0?String(int(ScreenSettings::brightness)*100/255)+"%":i==1?String(ScreenSettings::rotation*90)+" deg":"TAP";c.setTextDatum(lgfx::TR_DATUM);c.drawString(v,228,y+5);c.setTextDatum(lgfx::TL_DATUM);}
 c.setTextColor(dim);c.drawString("LEFT - / RIGHT +",60,100);c.drawString("Saved automatically",60,118);return;
 }
 if(page==ROOT){
 const char* rows[]={"SETTINGS","^. PIG","CONNECT","SD CARD","DESK","MP3","TASK MANAGER"};
 for(int r=0;r<4&&offset+r<7;r++){int i=offset+r,y=24+r*20;c.fillRect(5,y-1,230,18,panel);c.setTextColor(text);c.setTextSize(2);c.drawString(rows[i],12,y);c.setTextSize(1);if(i==3)c.drawString(Storage::available()?"READY":"OFF",182,y+5);else if(i==5)c.drawString("NOT PORTED",164,y+5);}
 c.setTextColor(title);c.drawString("< PREV",10,117);c.drawString("NEXT >",188,117);return;
 }
 int n;Item* items=list(n);
 for(int r=0;r<4&&offset+r<n;r++){
 int i=offset+r,y=24+r*20;Item& it=items[i];bool active=i==selected;
 c.fillRect(5,y-1,230,18,active?sel:panel);if(active)c.fillRect(5,y-1,3,18,title);
 c.setTextColor(active?bg:text);c.setTextSize(strlen(it.label)>10?1:2);c.setTextDatum(lgfx::TL_DATUM);c.drawString(it.label,12,y+ (strlen(it.label)>10?5:0));
 String value;
 if(it.target==-3||it.target==-4||it.target==-5)value="TAP";
 else if(it.target>=0)value=">";
 else if(it.toggle)value=*it.toggle?"ON":"OFF";
 else {int v=it.target==-2?Config::personality().fieldWidth:*it.value;value=it.names?String(it.names[v]):String(v);}
 c.setTextSize(1);c.setTextDatum(lgfx::TR_DATUM);c.drawString(value,228,y+5);
 }
 c.setTextDatum(lgfx::TL_DATUM);c.setTextSize(1);c.setTextColor(title);
 c.drawString("^ PREV",10,112);c.drawString("NEXT v",188,112);c.setTextColor(dim);c.drawString("LEFT - / RIGHT +",74,126);
}
}
