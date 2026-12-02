#pragma once
#include "../audio/sfx.h"
#include "../core/config.h"
#include "screen_settings.h"
#include "ui_language.h"
#include "../piglet/scene_layers.h"
#include "../piglet/wolf.h"
#include "../piglet/mood.h"
#include "../core/xp.h"
#include "../piglet/cards_table.h"
#include "../piglet/props.h"
#include "idle_clock.h"
#include "pig_radio.h"
#include "pig_alarm.h"
#include "clock_location.h"
#include "../core/pig_news.h"
#include "../piglet/ant_farm.h"
namespace PigMenu {
enum Page { ROOT, PIG, TREES, EFFECTS, OTHER, FLORA, CODE, SCREEN, LOOK, WORLD, CARE, CLOCK, RESET_XP, FARM, LOCATION, WEATHER_KEY, METEO_HOME, NEWS_SETTINGS, SETTINGS };
static Page page=ROOT;
static bool dirty=true;
static bool deskRequested=false,connectRequested=false;
static int offset=0, selected=0;
struct Location { Page page; int offset, selected; };
static Location history[8];
static int depth=0;
static void enter(Page next){
 if(depth<8)history[depth++]={page,offset,selected};
 page=next;offset=selected=0;
}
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
 static const char* const voices[]={"MONOLOGUE","NEWS"};
 static const char* const languages[]={"ENGLISH","RUSSIAN"};
 static Item pig[]={
 {"SKIN",&p.pigSkin,nullptr,0,9,1,-1,skins},
 {"TUSKS",nullptr,&p.tusksEnabled,0,1,1,-1,nullptr},
 {"SEASON",&p.seasonMode,nullptr,0,8,1,-1,seasons},
 {"SKY",&p.skyMode,nullptr,0,2,1,-1,skies},
 {"FIELD",nullptr,nullptr,240,1230,50,-2,nullptr},
 {"SCROLL",&p.scrollSpeed,nullptr,1,10,1,-1,nullptr},
 {"TREES",nullptr,nullptr,0,0,0,TREES,nullptr},
 {"EFFECTS",nullptr,nullptr,0,0,0,EFFECTS,nullptr},
 {"OTHER",nullptr,nullptr,0,0,0,OTHER,nullptr},
 {"CARE",nullptr,nullptr,0,0,0,CARE,nullptr}};
 static Item look[]={
 {"SKIN",&p.pigSkin,nullptr,0,9,1,-1,skins},
 {"TUSKS",nullptr,&p.tusksEnabled,0,1,1,-1,nullptr},
 {"SHOW PIG",nullptr,&SceneLayers::pig,0,1,1,-1,nullptr}};
 static Item world[]={
 {"SEASON",&p.seasonMode,nullptr,0,8,1,-1,seasons},
 {"SKY",&p.skyMode,nullptr,0,2,1,-1,skies},
 {"FIELD",nullptr,nullptr,240,1230,50,-2,nullptr},
 {"SCROLL",&p.scrollSpeed,nullptr,1,10,1,-1,nullptr},
 {"TREES",nullptr,nullptr,0,0,0,TREES,nullptr},
 {"EFFECTS",nullptr,nullptr,0,0,0,EFFECTS,nullptr},
 {"UNDERGROUND",nullptr,&SceneLayers::underground,0,1,1,-1,nullptr}};
 static Item care[]={
 {"TALK SEC",&p.talkIntervalSec,nullptr,2,10,1,-1,nullptr},
 {"CODE",nullptr,nullptr,0,0,0,CODE,nullptr},
 {"RESET XP",nullptr,nullptr,0,0,0,RESET_XP,nullptr}};
 static Item trees[]={
 {"FLORA",nullptr,nullptr,0,0,0,FLORA,nullptr},
 {"TREES",nullptr,&SceneLayers::trees,0,1,1,-1,nullptr}};
 static Item effects[]={
 {"WEATHER",nullptr,&SceneLayers::weather,0,1,1,-1,nullptr},
 {"GRASS BACK",nullptr,&SceneLayers::grassBack,0,1,1,-1,nullptr},
 {"GRASS FRONT",nullptr,&SceneLayers::grassFront,0,1,1,-1,nullptr},
 {"SEASON FX",nullptr,&SceneLayers::seasonFx,0,1,1,-1,nullptr},
 {"MOOD",nullptr,&SceneLayers::mood,0,1,1,-1,nullptr},
 {"ANIM TEST",nullptr,&p.animTest,0,1,1,-1,nullptr}};
 static Item other[]={
 {"LIFE",nullptr,&p.freeLife,0,1,1,-1,nullptr},
 {"WOLF",nullptr,&p.wolfEnabled,0,1,1,-1,nullptr},
 {"PROPS",nullptr,&p.propsEnabled,0,1,1,-1,nullptr},
 {"FRIEND",nullptr,&p.friendEnabled,0,1,1,-1,nullptr},
 {"CARDS",nullptr,&p.cardsEnabled,0,1,1,-1,nullptr},
 {"SHOW PIG",nullptr,&SceneLayers::pig,0,1,1,-1,nullptr},
 {"UNDERGROUND",nullptr,&SceneLayers::underground,0,1,1,-1,nullptr},
 {"ANT FARM",nullptr,nullptr,0,0,0,FARM,nullptr},
 {"XP INFO",nullptr,nullptr,0,0,0,-7,nullptr}};
 static const char* const feeds[]={"TASS","RIA","BING"};
 static Item settings[]={
 {"LANGUAGE",&PigNews::language,nullptr,0,1,1,-1,languages},
 {"SCREEN",nullptr,nullptr,0,0,0,SCREEN,nullptr},
 {"VOLUME",nullptr,nullptr,0,100,10,-14,nullptr}};
 static Item hub[]={
 {"WEATHER",nullptr,nullptr,0,0,0,CLOCK,nullptr},
 {"NEWS",nullptr,nullptr,0,0,0,NEWS_SETTINGS,nullptr},
 {"OPEN CLOCK",nullptr,nullptr,0,0,0,-8,nullptr},
 {"FORECAST",nullptr,nullptr,0,0,0,-16,nullptr}};
 static Item news[]={
 {"SPEECH",&PigNews::mode,nullptr,0,1,1,-1,voices},
 {"NEWS SOURCE",&PigNews::source,nullptr,0,2,1,-1,feeds}};
 static Item clock[]={
 {"SOURCE",nullptr,nullptr,0,0,0,-13,nullptr},
 {"API KEY",nullptr,nullptr,0,0,0,WEATHER_KEY,nullptr},
 {"REALISM",nullptr,&LiveWeather::enabled,0,1,1,-1,nullptr},
 {"LOCATION",nullptr,nullptr,0,0,0,LOCATION,nullptr},
 {"UPDATE WEATHER",nullptr,nullptr,0,0,0,-12,nullptr},
 {"OPEN CLOCK",nullptr,nullptr,0,0,0,-8,nullptr},
 {"IDLE CLOCK",nullptr,&IdleClock::enabled,0,1,1,-1,nullptr},
 {"IDLE MIN",&IdleClock::delayMinutes,nullptr,1,10,1,-1,nullptr},
 {"UTC OFFSET",nullptr,nullptr,-12,14,1,-9,nullptr}};
 static Item farm[]={
 {"ROOTS",nullptr,&SceneLayers::underground,0,1,1,-1,nullptr}};
 static Item flora[]={
 {"FRUIT TREES",&p.fruitTreeCount,nullptr,1,3,1,-1,nullptr},
 {"DECOR TREES",&p.decorTreeCount,nullptr,1,3,1,-1,nullptr},
 {"BUSHES",&p.bushCount,nullptr,1,3,1,-1,nullptr}};
 switch(page){case SETTINGS:n=3;return settings;case METEO_HOME:n=4;return hub;case NEWS_SETTINGS:n=2;return news;case LOOK:n=3;return look;case WORLD:n=7;return world;case FARM:n=1;return farm;case CARE:n=3;return care;case PIG:n=10;return pig;case TREES:n=2;return trees;case EFFECTS:n=6;return effects;case CLOCK:n=9;return clock;case OTHER:n=9;return other;case FLORA:n=3;return flora;default:n=0;return nullptr;}
}
static void open(){page=ROOT;offset=selected=0;depth=0;dirty=true;}
static void change(Item& item,int dir) {
 auto& p=Config::personality();
 if(item.target==-15){PigRadio::open();return;}
 if(item.target==-14){int v=int(SFX::volume())+dir*10;if(v<0)v=0;if(v>100)v=100;SFX::setVolume(v);SFX::play(SFX::OINK_HAPPY);return;}
 if(item.target==-13){ClockLocation::selectProvider(dir);return;}
 if(item.target==WEATHER_KEY){ClockLocation::keyInput=ClockLocation::keys[ClockLocation::provider];ClockLocation::keyUpper=false;enter(WEATHER_KEY);return;}
 if(item.target==-12){ClockLocation::refresh();return;}
 if(item.target==-10){AntFarm::feed();return;}
 if(item.target==-11){Mood::say((String("ANTS ")+AntFarm::colony+" FOOD "+AntFarm::food+" LARVAE "+AntFarm::larvae).c_str());return;}
 if(item.toggle==&AntFarm::enabled){AntFarm::enabled=!AntFarm::enabled;AntFarm::save();return;}
 if(item.target==-7){Mood::say((String("L")+XP::getLevel()+" XP "+XP::intoLevel()+"/"+XP::needForNext()).c_str());return;}
 if(item.target==-8||item.target==-16){IdleClock::forecast=item.target==-16;IdleClock::requested=true;return;}
 if(item.target==-9){IdleClock::utcOffset+=dir;if(IdleClock::utcOffset>14)IdleClock::utcOffset=-12;if(IdleClock::utcOffset< -12)IdleClock::utcOffset=14;IdleClock::save();return;}
 if(item.toggle==&LiveWeather::enabled){LiveWeather::enabled=!LiveWeather::enabled;IdleClock::save();ClockLocation::lastAttempt=0;return;}
 if(item.toggle==&IdleClock::enabled){IdleClock::enabled=!IdleClock::enabled;IdleClock::save();return;}
 if(item.value==&IdleClock::delayMinutes){int v=IdleClock::delayMinutes+dir;if(v<1)v=10;if(v>10)v=1;IdleClock::delayMinutes=v;IdleClock::save();return;}
 if(item.target==-6){deskRequested=true;return;}
 if(item.target>=0){enter(Page(item.target));if(page==CODE){codeInput="";codeStatus="TYPE GAME CODE";codeNumbers=false;}return;}
 if(item.toggle){*item.toggle=!*item.toggle;if(item.toggle==&p.wolfEnabled){SceneLayers::wolf=p.wolfEnabled;if(!p.wolfEnabled)Wolf::reset();}return;}
 int v=item.target==-2?p.fieldWidth:*item.value;
 v+=dir*item.step;if(v>item.hi)v=item.lo;if(v<item.lo)v=item.hi;
 // Locked entries must not trap the selector before later unlocked choices.
 if(item.value==&p.pigSkin || item.value==&p.seasonMode){
  const bool skin=item.value==&p.pigSkin;
  for(int tries=0;tries<=item.hi-item.lo;tries++){
   if(!(skin?XP::isSkinLocked(v):XP::isSeasonLocked(v)))break;
   v+=dir*item.step;if(v>item.hi)v=item.lo;if(v<item.lo)v=item.hi;
  }
  if(skin?XP::isSkinLocked(v):XP::isSeasonLocked(v))return;
 }
 if(item.target==-2)p.fieldWidth=v;else *item.value=v;
 if(item.value==&p.pigSkin){p.pigSkinAlive=p.pigSkin;Config::saveLook();}
 if(item.value==&p.seasonMode)Config::saveLook();
 if(item.value==&PigNews::mode||item.value==&PigNews::language||item.value==&PigNews::source)PigNews::save();
}
// Returns true only when closing the menu back to the scene.
static bool touch(int x,int y) {
 dirty=true;
 if(y<22&&x<55){
  if(page==ROOT)return true;
  if(depth){Location prev=history[--depth];page=prev.page;offset=prev.offset;selected=prev.selected;}
  else {page=ROOT;offset=selected=0;}
  return false;
 }
 if(page==RESET_XP){
  if(y>=108){
   if(x>=120)XP::resetProgress();
   if(depth){Location prev=history[--depth];page=prev.page;offset=prev.offset;selected=prev.selected;}
   else {page=CARE;offset=selected=0;}
  }
  return false;
 }
 if(page==WEATHER_KEY){
  const char* chars=ClockLocation::keyUpper?"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_":"abcdefghijklmnopqrstuvwxyz0123456789-_";
  if(y>=35&&y<99){int i=((y-35)/16)*10+x/24;if(i>=0&&i<(int)strlen(chars)&&ClockLocation::keyInput.length()<128)ClockLocation::keyInput+=chars[i];}
  else if(y>=108){if(x<60)ClockLocation::keyUpper=!ClockLocation::keyUpper;else if(x<120){if(ClockLocation::keyInput.length())ClockLocation::keyInput.remove(ClockLocation::keyInput.length()-1);}else if(x<180)ClockLocation::keyInput="";else {ClockLocation::saveKey();if(depth){Location prev=history[--depth];page=prev.page;offset=prev.offset;selected=prev.selected;}}}
  return false;
 }
 if(page==LOCATION){
  if(ClockLocation::choosing){if(y>=25&&y<103)ClockLocation::choose((y-25)/26);else if(y>=108)ClockLocation::choosing=false;}
  else if(y>=44&&y<104){int cols=PigNews::language?11:10;int i=((y-44)/20)*cols+x/(PigNews::language?21:24);if(i>=0&&i<(PigNews::language?33:26)&&ClockLocation::query.length()<80)ClockLocation::query+=PigNews::language?UiLanguage::letter("йцукенгшщзхфывапролджэячсмитьбюёъ",i):String("qwertyuiopasdfghjklzxcvbnm ,"[i]);}
  else if(y>=108){if(x<80)ClockLocation::query="";else if(x<160){if(ClockLocation::query.length())UiLanguage::erase(ClockLocation::query);}else ClockLocation::search();}
  return false;
 }
 if(page==CODE){
  if(y>=44&&y<104){int i=((y-44)/20)*10+x/24;const char* k=codeKeys();if(i>=0&&i<(int)strlen(k)&&codeInput.length()<16){codeInput+=k[i];codeStatus="";}}
  else if(y>=108){if(x<80)codeNumbers=!codeNumbers;else if(x<160){if(codeInput.length())codeInput.remove(codeInput.length()-1);}else submitCode();}
  return false;
 }
 if(page==SCREEN){if(y>=24&&y<64){int r=(y-24)/20;ScreenSettings::adjust(r,x<120?-1:1);}else if(y>=84&&y<105&&x>=0&&x<240)ScreenSettings::selectRotation(x/60);else if(y>=108){if(x<80)ScreenSettings::adjust(1,-1);else if(x<160)ScreenSettings::flip();else ScreenSettings::adjust(1,1);}return false;}
 if(page==ROOT){
  // Three columns, three rows; labels and squares share one hit target.
  if(y>=23&&y<131&&x>=0&&x<240){
   int i=((y-23)/36)*3+x/80;
   if(i==0)enter(SETTINGS);
   else if(i==1)enter(PIG);
   else if(i==2)enter(METEO_HOME);
   else if(i==3)PigRadio::open();
   else if(i==4)connectRequested=true;
   else if(i==5)deskRequested=true;
   else if(i==6){IdleClock::calendar=true;IdleClock::calendarDirty=true;return true;}
   else if(i==7)PigAlarm::page=true;
  }return false;
 }
 int n;Item* items=list(n);
 if(y>=108){if(x<80)offset=max(0,offset-4);else if(x>=160)offset=min(((n-1)/4)*4,offset+4);return false;}
 if(y>=24&&y<104){int i=offset+(y-24)/20;if(i<n){selected=i;change(items[i],x<120?-1:1);if(CardsTable::isActive())return true;}}return false;
}
static String tr(const String& t){return UiLanguage::text(t);}
static void draw(M5Canvas& c){
 if(PigNews::language)c.setFont(&fonts::efontCN_12);else c.setFont(&fonts::Font0);
 dirty=false;
 const uint16_t bg=0x2145,panel=0x3A8A,title=0xFFE0,text=0xEF5D,dim=0x9CD3,sel=0xFDB6;
 c.fillSprite(bg);c.setTextSize(PigNews::language?1:2);c.setTextDatum(lgfx::TC_DATUM);c.setTextColor(title);
 const char* titles[]={"0N3P0rK","PIG","TREES","EFFECTS","OTHER","FLORA","CODE","SCREEN","LOOK","WORLD","CARE","METEO","RESET XP","ANT FARM","LOCATION","API KEY","METEO","NEWS","SETTINGS"};
 c.drawString(tr(titles[page]),120,2);c.drawLine(10,20,230,20,title);
 c.setTextSize(1);c.setTextDatum(lgfx::TL_DATUM);c.drawString(tr("< BACK"),5,6);
 if(page==WEATHER_KEY){
 c.setTextColor(text);c.drawString(String(ClockLocation::providerName())+(PigNews::language?" ключ: ":" key: ")+String(ClockLocation::keyInput.length()),5,23);
 const char* chars=ClockLocation::keyUpper?"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_":"abcdefghijklmnopqrstuvwxyz0123456789-_";
 for(int i=0;i<(int)strlen(chars);i++){int x=(i%10)*24,y=35+(i/10)*16;c.fillRect(x+1,y,22,15,panel);char b[2]={chars[i],0};c.drawString(b,x+8,y+3);}
 c.drawString(tr("Aa"),8,113);c.drawString(tr("DEL"),65,113);c.drawString(tr("CLEAR"),123,113);c.drawString(tr("SAVE"),187,113);
 c.drawString(tr("Key hidden. Back = cancel"),10,127);return;
 }
 if(page==LOCATION){
 c.setTextColor(text);
 if(ClockLocation::choosing){for(int i=0;i<ClockLocation::count;i++){auto& r=ClockLocation::results[i];int y=25+i*26;c.fillRect(3,y,234,25,panel);c.drawString(r.name.substring(0,36),6,y+1);c.drawString(r.region.substring(0,36),6,y+13);}c.drawString(tr("EDIT SEARCH"),75,116);}
 else {c.drawString(ClockLocation::query.length()?ClockLocation::query.substring(0,37):tr("City in Latin letters"),5,23);c.drawString(tr(ClockLocation::status),5,34);int cols=PigNews::language?11:10;int width=PigNews::language?21:24;for(int i=0;i<(PigNews::language?33:26);i++){int x=(i%cols)*width,y=44+(i/cols)*20;c.fillRect(x+1,y,width-2,19,panel);String key=PigNews::language?UiLanguage::letter("йцукенгшщзхфывапролджэячсмитьбюёъ",i):String("qwertyuiopasdfghjklzxcvbnm ,"[i]);c.drawString(key,x+6,y+3);}c.drawString(tr("CLEAR"),8,117);c.drawString(tr("DEL"),100,117);c.drawString(tr("FIND"),187,117);}
 return;
 }
 if(page==RESET_XP){
 c.setTextColor(text);
 c.drawString(tr("Reset XP + level unlocks?"),10,35);
 c.drawString(tr("Level 1 / XP 0"),10,55);
 c.drawString(tr("Locked look -> default"),10,75);
 c.setTextColor(title);
 c.drawString(tr("CANCEL"),25,117);c.drawString(tr("RESET"),160,117);return;
 }
 if(page==CODE){
 c.setTextColor(text);c.drawString(codeInput.length()?codeInput:codeStatus,6,28);
 const char* k=codeKeys();
 for(int i=0;i<(int)strlen(k);i++){int x=(i%10)*24,y=44+(i/10)*20;c.fillRect(x+1,y,22,19,panel);char b[2]={k[i],0};c.drawString(b,x+8,y+5);}
 c.setTextColor(title);c.drawString(codeNumbers?"ABC":"123",12,117);c.drawString(tr("DEL"),100,117);c.drawString(tr("OK"),190,117);return;
 }
 if(page==SCREEN){
 const char* rows[]={"BRIGHTNESS","ROTATION"};
 for(int i=0;i<2;i++){int y=24+i*20;c.fillRect(5,y-1,230,18,panel);c.setTextColor(text);c.drawString(tr(rows[i]),12,y+5);String v=i==0?String(int(ScreenSettings::brightness)*100/255)+"%":String(ScreenSettings::rotation*90)+" deg";c.setTextDatum(lgfx::TR_DATUM);c.drawString(v,228,y+5);c.setTextDatum(lgfx::TL_DATUM);}
 // Four direct choices; touch uses the same rotated logical coordinates.
 for(int r=0;r<4;r++){int x=r*60;c.fillRect(x+2,85,56,19,ScreenSettings::rotation==r?sel:panel);c.setTextColor(ScreenSettings::rotation==r?bg:text);c.setTextDatum(lgfx::TC_DATUM);c.drawString(String(r*90)+" deg",x+30,91);}
 c.setTextDatum(lgfx::TL_DATUM);c.setTextColor(dim);c.drawString(tr("< TURN"),10,118);c.drawString(tr("FLIP 180"),94,118);c.drawString(tr("TURN >"),190,118);return;
 }
 if(page==ROOT){
 const char* labels[]={"SETTINGS","PIG","METEO","RADIO","CONNECT","DESK","CALENDAR","ALARM"};
 const uint16_t colors[]={0x7BEF,0xFBB6,0xFDC0,0x5D9F,0x6E39,0xAD7F,0xFDC0,0xFB20};
 for(int i=0;i<8;i++){
  int cx=40+(i%3)*80,y=23+(i/3)*36;
  c.fillRoundRect(cx-12,y,24,24,4,panel);
  c.drawRoundRect(cx-12,y,24,24,4,colors[i]);
  uint16_t ink=colors[i];int cy=y+12;
  if(i==0){for(int k=0;k<3;k++){int yy=cy-6+k*6;c.drawLine(cx-8,yy,cx+8,yy,ink);c.fillCircle(cx+(k==1?4:-4),yy,2,ink);}}
  else if(i==1){c.fillTriangle(cx-8,cy-4,cx-8,cy-10,cx-2,cy-6,ink);c.fillTriangle(cx+8,cy-4,cx+8,cy-10,cx+2,cy-6,ink);c.fillRoundRect(cx-9,cy-6,18,14,3,ink);c.fillRect(cx-5,cy-3,2,2,bg);c.fillRect(cx+3,cy-3,2,2,bg);c.drawRect(cx-4,cy+2,8,4,bg);}
  else if(i==2){c.fillCircle(cx-4,cy-4,5,ink);c.fillRoundRect(cx-5,cy,14,7,3,text);}
  else if(i==3){c.drawLine(cx-6,cy-5,cx+6,cy-9,ink);c.drawRect(cx-8,cy-4,16,12,ink);c.drawCircle(cx-3,cy+2,4,ink);c.fillCircle(cx+5,cy+2,2,ink);}
  else if(i==4){c.drawLine(cx-8,cy-5,cx,cy-9,ink);c.drawLine(cx,cy-9,cx+8,cy-5,ink);c.drawLine(cx-5,cy,cx,cy-3,ink);c.drawLine(cx,cy-3,cx+5,cy,ink);c.fillCircle(cx,cy+5,2,ink);}
  else if(i==5){c.drawRect(cx-8,cy-7,16,12,ink);c.drawLine(cx,cy+5,cx,cy+8,ink);c.drawLine(cx-5,cy+8,cx+5,cy+8,ink);}
  else if(i==6){c.drawRect(cx-8,cy-8,16,16,ink);c.drawLine(cx-8,cy-3,cx+8,cy-3,ink);for(int k=0;k<6;k++)c.fillRect(cx-5+(k%3)*4,cy+(k/3)*4,2,2,ink);}
  else {c.drawCircle(cx,cy,7,ink);c.drawLine(cx,cy,cx,cy-5,ink);c.drawLine(cx,cy,cx+4,cy+2,ink);c.drawLine(cx-9,cy-7,cx-5,cy-10,ink);c.drawLine(cx+5,cy-10,cx+9,cy-7,ink);}
  c.setTextSize(1);c.setTextDatum(lgfx::TC_DATUM);c.setTextColor(text);
  c.drawString(tr(labels[i]),cx,y+24);
 }
 c.setTextDatum(lgfx::TL_DATUM);return;
 }
 int n;Item* items=list(n);
 for(int r=0;r<4&&offset+r<n;r++){
 int i=offset+r,y=24+r*20;Item& it=items[i];bool active=i==selected;
 c.fillRect(5,y-1,230,18,active?sel:panel);if(active)c.fillRect(5,y-1,3,18,title);
 c.setTextColor(active?bg:text);c.setTextSize(1);c.setTextDatum(lgfx::TL_DATUM);c.drawString(tr(it.label),12,y+3);
 String value;
 if(it.target==-14)value=String(SFX::volume())+"%";
 else if(it.target==-13)value=ClockLocation::providerName();
 else if(it.target==WEATHER_KEY)value=ClockLocation::provider==0?"NOT NEEDED":ClockLocation::keys[ClockLocation::provider].length()?"SAVED":"SET";
 else if(it.target==-9)value=String(IdleClock::utcOffset);
 else if(it.target<=-3)value="OPEN";
 else if(it.target>=0)value=">";
 else if(it.toggle)value=*it.toggle?"ON":"OFF";
 else {int v=it.target==-2?Config::personality().fieldWidth:*it.value;value=it.names?String(it.names[v]):String(v);}
 c.setTextSize(1);c.setTextDatum(lgfx::TR_DATUM);c.drawString(tr(value),228,y+5);
 }
 c.setTextDatum(lgfx::TL_DATUM);c.setTextSize(1);c.setTextColor(title);
 c.drawString(tr("^ PREV"),10,112);c.drawString(tr("NEXT v"),188,112);c.setTextColor(dim);c.drawString(String(offset/4+1)+"/"+String((n+3)/4),112,112);c.drawString(tr("LEFT - / RIGHT +"),74,126);
}
}
