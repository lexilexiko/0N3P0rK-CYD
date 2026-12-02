#include <Arduino.h>
#define LGFX_AUTODETECT
#include <LovyanGFX.h>
#include "piglet/avatar.h"
#include "piglet/weather.h"
#include "piglet/seasonal_fx.h"
#include "piglet/scene_layers.h"
#include "piglet/mood.h"
#include "piglet/trees.h"
#include "piglet/ground.h"
#include "piglet/sky.h"
#include "piglet/wolf.h"
#include "ui/display.h"
#include "ui/pig_touch_menu.h"
#include "core/xp.h"
#include "modes/desk_touch.h"
#include "ui/connect_touch.h"
#include "ui/idle_clock.h"
#include "piglet/ant_farm.h"
namespace LiveWeather { bool enabled=false,valid=false,southern=false; int code=0; float temperature=20; }
LGFX lcd;
M5Canvas scene(&lcd), topBar(&lcd), bottomBar(&lcd), frame(&lcd);
uint32_t lastFrame=0;
enum class TouchAction { None, Left, Right, Jump, Sit };
TouchAction previousTouch = TouchAction::None;
TouchAction lastTapDirection = TouchAction::None;
uint32_t lastDirectionTap = 0;
bool menuOpen=false, touchWasDown=false, waitTouchRelease=false;
void stopTouchControl() {
 Avatar::playerWalkHold(0);
 Avatar::setDigging(false);
 previousTouch=TouchAction::None;
 lastTapDirection=TouchAction::None;
}
void releaseSceneForNetwork(){scene.deleteSprite();topBar.deleteSprite();bottomBar.deleteSprite();frame.deleteSprite();}
void restoreSceneAfterNetwork(){scene.setColorDepth(8);if(!scene.createSprite(240,105)||!topBar.createSprite(240,16)||!bottomBar.createSprite(240,14)||!frame.createSprite(240,135)){Serial.println("Scene restore failed");ESP.restart();}}
void drawMenu() { PigMenu::draw(frame); }
void handleTouch() {
 int32_t x=0, y=0;
 TouchAction action=TouchAction::None;
 bool down=lcd.getTouch(&x,&y);
 bool pressed=down&&!touchWasDown;
 touchWasDown=down;
 if(down)IdleClock::input();
 if(PigAlarm::page){if(pressed&&!waitTouchRelease){PigAlarm::touch(x*240/lcd.width(),y*135/lcd.height());waitTouchRelease=true;}if(!down)waitTouchRelease=false;return;}
 if(PigRadio::page){if(pressed&&!waitTouchRelease){PigRadio::touch(x*240/lcd.width(),y*135/lcd.height());waitTouchRelease=true;}if(!down)waitTouchRelease=false;return;}
 if(IdleClock::calendar){if(pressed&&!waitTouchRelease){IdleClock::calendarTouch(x*240/lcd.width(),y*135/lcd.height());IdleClock::calendarDirty=true;if(!IdleClock::calendar){PigMenu::open();menuOpen=true;}waitTouchRelease=true;}if(!down)waitTouchRelease=false;return;}
 if(IdleClock::active){if(pressed&&!waitTouchRelease){IdleClock::forecast=false;IdleClock::active=false;waitTouchRelease=true;}if(!down)waitTouchRelease=false;return;}
 if(waitTouchRelease) {
  if(!down) waitTouchRelease=false;
  return;
 }
 // Coordinates use the same logical 240x135 frame as the scene.
 int ux=down ? x*240/lcd.width() : -1;
 int uy=down ? y*135/lcd.height() : -1;
 if(ConnectTouch::active){
  if(pressed){if(ConnectTouch::touch(ux,uy))menuOpen=true;waitTouchRelease=true;}
  return;
 }
 if(DeskTouch::active){
  if(pressed){if(DeskTouch::touch(ux,uy)){menuOpen=true;PigMenu::open();}waitTouchRelease=true;}
  return;
 }
 if(menuOpen) {
  if(pressed) {
   if(PigMenu::touch(ux,uy)) menuOpen=false;
   if(PigMenu::connectRequested){PigMenu::connectRequested=false;stopTouchControl();ConnectTouch::open();menuOpen=false;}
   if(PigMenu::deskRequested){PigMenu::deskRequested=false;stopTouchControl();if(DeskTouch::start())menuOpen=false;else Mood::say("DESK MEMORY ERROR");}
   waitTouchRelease=true;
  }
  return;
 }
 if(CardsTable::isActive()){
  if(pressed)CardsTable::touch(ux,uy);
  return;
 }
 if(pressed&&((uy<16&&ux>=80&&ux<160)||(uy>=121&&ux>=170))){
  stopTouchControl();waitTouchRelease=true;
  if(uy>=121&&ux>=170)ClockLocation::refresh();
  else {IdleClock::forecast=false;IdleClock::open();}
  return;
 }
 if(pressed&&ux>=0&&ux<36&&uy>=0&&uy<24) {
  stopTouchControl();PigMenu::open();menuOpen=true;waitTouchRelease=true;
  return;
 }
 if(down && ux>=214 && uy>=0 && uy<16) {
  if(pressed) {
   stopTouchControl();
   CardsTable::usbTap();
   waitTouchRelease=true;
  }
  return;
 }
 if(down) {
  // Closest screen edge wins, including corners (normalized distances).
  float left=float(x)/lcd.width(), right=1.0f-left;
  float top=float(y)/lcd.height(), bottom=1.0f-top;
  float nearest=left; action=TouchAction::Left;
  if(right<nearest){nearest=right;action=TouchAction::Right;}
  if(top<nearest){nearest=top;action=TouchAction::Jump;}
  if(bottom<nearest){action=TouchAction::Sit;}
 }
 if(Avatar::isControlLocked()) action=TouchAction::None;

 bool wasWalking=previousTouch==TouchAction::Left||previousTouch==TouchAction::Right;
 bool walking=action==TouchAction::Left||action==TouchAction::Right;
 if(wasWalking&&!walking) Avatar::playerWalkHold(0);
 if(pressed && walking && !Avatar::isAttackHopping() && !Avatar::isJumping()) {
  uint32_t now=millis();
  if(lastTapDirection==action && now-lastDirectionTap<=350) {
   Avatar::playerWalkHold(0);
   Avatar::setSitting(false);Avatar::setDigging(false);
   if(action==TouchAction::Left)Avatar::setFacingLeft();else Avatar::setFacingRight();
   Avatar::notifyPlayerControl();Avatar::attackHop();
   lastTapDirection=TouchAction::None;
  } else {lastTapDirection=action;lastDirectionTap=now;}
 } else if(pressed && !walking) lastTapDirection=TouchAction::None;
 if(Avatar::isAttackHopping()) {
  Avatar::playerWalkHold(0);previousTouch=TouchAction::None;return;
 }
 if(walking) {
  Avatar::setSitting(false);
  Avatar::playerWalkHold(action==TouchAction::Left?-1:1);
 } else if(action==TouchAction::Jump&&previousTouch!=action&&!Avatar::isJumping()&&!Avatar::isAttackHopping()) {
  Avatar::setSitting(false);
  Avatar::notifyPlayerControl();
  Avatar::cuteJump();
 } else if(action==TouchAction::Sit&&previousTouch!=action&&!Avatar::isJumping()&&!Avatar::isAttackHopping()) {
  Avatar::setSitting(true);
 }
 Avatar::setDigging(action==TouchAction::Sit && Avatar::isSitPoseComplete() && !Avatar::isJumping());
 // Sitting remains until walking or jumping; digging stops on release.
 previousTouch=action;
}
void drawBars() {
 const bool retro=Weather::getActiveSeason()==Season::RETRO;
 const int hearts=Mood::getHearts();
 topBar.fillSprite(Avatar::getSkyColor());
 if(SceneLayers::weather) Weather::drawClouds(topBar,COLOR_FG,TOP_BAR_H);
 if(SceneLayers::trees) Avatar::drawTreeBarOverflow(topBar);
 topBar.setTextSize(1);topBar.setTextColor(COLOR_FG);topBar.setTextDatum(lgfx::TL_DATUM);
    const uint16_t heartOn = 0xF800;
    const uint16_t heartOff = retro ? (uint16_t)0x6B4D : (uint16_t)0x7BEF;
    uint16_t appleOn = 0xE2C0;
    uint16_t stemOn = 0x4A00;
    switch (Weather::getActiveSeason()) {
        case Season::SPRING: appleOn = 0xFDB6; stemOn = 0x07E0; break;
        case Season::SUMMER: appleOn = 0xE2C0; stemOn = 0x4A00; break;
        case Season::AUTUMN: appleOn = 0xFD20; stemOn = 0x8200; break;
        case Season::WINTER: appleOn = 0xC618; stemOn = 0x7BEF; break;
        case Season::RETRO:  appleOn = 0xC618; stemOn = 0x8410; break;
        case Season::NOIR:   appleOn = 0xFE60; stemOn = 0xC480; break;
        case Season::CITY:   appleOn = 0xFD20; stemOn = 0x7BEF; break;
        case Season::DESERT: appleOn = 0xFFE0; stemOn = 0x6B40; break;
    }
    if (retro) { appleOn = 0xC618; stemOn = 0x8410; }
    auto fat = [&](int px, int py, uint16_t c) {
        topBar.fillRect(px, py, 2, 2, c);
    };
    auto drawHeart = [&](int ox, uint16_t c) {
        fat(ox + 0, 2, c); fat(ox + 8, 2, c);
        fat(ox + 0, 4, c); fat(ox + 2, 4, c); fat(ox + 6, 4, c); fat(ox + 8, 4, c);
        fat(ox + 0, 6, c); fat(ox + 2, 6, c); fat(ox + 4, 6, c); fat(ox + 6, 6, c); fat(ox + 8, 6, c);
        fat(ox + 2, 8, c); fat(ox + 4, 8, c); fat(ox + 6, 8, c);
        fat(ox + 4, 10, c);
    };
    auto drawApple = [&](int ox, uint16_t body, uint16_t stem) {
        fat(ox + 5, 1, stem);
        fat(ox + 0, 3, body); fat(ox + 2, 3, body); fat(ox + 4, 3, body); fat(ox + 6, 3, body);
        fat(ox + 0, 5, body); fat(ox + 2, 5, body); fat(ox + 4, 5, body); fat(ox + 6, 5, body);
        fat(ox + 0, 7, body); fat(ox + 2, 7, body); fat(ox + 4, 7, body); fat(ox + 6, 7, body);
        fat(ox + 2, 9, body); fat(ox + 4, 9, body);
    };
    int x = 2;
    for (int i = 0; i < 5; i++) {
        drawHeart(x, (i < hearts) ? heartOn : heartOff);
        x += 12;
    }


    char sky[22];
    time_t hudNow=time(nullptr);
    if(hudNow>1700000000){struct tm local;localtime_r(&hudNow,&local);strftime(sky,sizeof(sky),"%H:%M:%S",&local);}
    else snprintf(sky,sizeof(sky),"--:--:--");
    topBar.setTextDatum(lgfx::TC_DATUM);
    if(!IdleClock::active){
     topBar.setTextColor(uint16_t(0));
     for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)if(dx||dy)topBar.drawString(sky, DISPLAY_W / 2+dx, 4+dy);
     topBar.setTextColor(uint16_t(0xFFFF));topBar.drawString(sky, DISPLAY_W / 2, 4);
    }
    topBar.setTextColor(COLOR_FG);
    topBar.setTextDatum(lgfx::TL_DATUM);

 drawApple(178,appleOn,stemOn);
 char food[12];snprintf(food,sizeof(food),"%d%%",Mood::getHunger());
 topBar.drawString(food,190,4);
 // CYD has no battery gauge: show its actual USB power source, not a fake percentage.
 topBar.drawString("USB",220,4);
 uint16_t dirt=0x8A40,fringe=0x45A0;
 switch(Weather::getActiveSeason()) {
 case Season::SPRING: fringe=0x8F20;break;
 case Season::AUTUMN: fringe=0x8AC0;break;
 case Season::WINTER: fringe=0xDEFB;dirt=0x6B6D;break;
 case Season::RETRO: fringe=0x9CF3;dirt=0x4208;break;
 case Season::NOIR: fringe=0xFE60;dirt=0x2104;break;
 case Season::CITY: fringe=0x8410;dirt=0x4208;break;
 case Season::DESERT: fringe=0xE5C0;dirt=0xD4A0;break;
 default:break;
 }
 bottomBar.fillSprite(dirt);bottomBar.fillRect(0,0,240,2,fringe);
 if(SceneLayers::underground) {
 Ground::drawUndergroundRoots(bottomBar,0x6240,fringe);
 if(SceneLayers::trees) {
 Trees::drawUnderground(bottomBar,fringe,0x6240);

 }
 }
 // Ant farm removed from the scene.
}
// Numeric HUD uses the compact 8-pixel font in every language. Its outline
// fits entirely inside rows 121..134; independent of the clock's Cyrillic font.
static void drawBottomLabel(const String& text,int x){
 frame.setFont(nullptr);frame.setTextSize(1);frame.setTextPadding(0);
 frame.setTextDatum(lgfx::TC_DATUM);
 frame.setTextColor(uint16_t(0));
 for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)
  if(dx||dy)frame.drawString(text,x+dx,124+dy);
 frame.setTextColor(uint16_t(0xFFFF));frame.drawString(text,x,124);
}
void setup(){
 Serial.begin(115200);
 Config::loadLook();SFX::init();
 lcd.init();ScreenSettings::load();ScreenSettings::apply(lcd);
 // Reserve Wi-Fi driver / RF memory before the large drawing buffers.
 ConnectTouch::beginSaved();
 // Mount without formatting; existing files are left untouched.
 Storage::begin();
 scene.setColorDepth(8);
 // The composite frame uses RGB332: halves its RAM, while scene art stays RGB565.
 topBar.setColorDepth(8); bottomBar.setColorDepth(8); frame.setColorDepth(8);
 if(!topBar.createSprite(240,16)||!bottomBar.createSprite(240,14)||!frame.createSprite(240,135)||!scene.createSprite(240,105)){Serial.println("Scene allocation failed");while(true)delay(1000);}
 SceneLayers::init();Weather::init();SeasonalFx::init();Wolf::init();Avatar::init();Mood::init();XP::begin();
 PigRadio::begin();PigAlarm::begin();PigNews::begin();IdleClock::begin();ClockLocation::begin();AntFarm::begin();
 Serial.println("Original pig scene ready");
}
void loop(){
 uint32_t now=millis();if(now-lastFrame<50){delay(1);return;}lastFrame=now;
 XP::tick();
 SFX::setScreenOffMuted(ScreenSettings::brightness==0);
 if(PigAlarm::ringing){PigRadio::stop();if(PigRadio::busy){delay(1);return;}}
 PigAlarm::update();
 SFX::update();
 handleTouch();
 static bool radioSceneReleased=false;
 if(PigRadio::page&&!radioSceneReleased){scene.deleteSprite();topBar.deleteSprite();bottomBar.deleteSprite();radioSceneReleased=true;}
 if(PigRadio::page&&!PigAlarm::page){stopTouchControl();IdleClock::lastInput=now;if(PigRadio::draw(frame))frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,lcd.width()/240.0f,lcd.height()/135.0f);return;}
 if(PigRadio::busy&&!PigAlarm::page){delay(1);return;}
 if(radioSceneReleased&&!PigRadio::page&&!PigRadio::busy){
  if(!scene.createSprite(240,105)||!topBar.createSprite(240,16)||!bottomBar.createSprite(240,14)){Serial.println("Scene restore after radio failed");ESP.restart();}
  radioSceneReleased=false;PigMenu::dirty=true;
 }
 IdleClock::update();
 ClockLocation::updateWeather();
 if(!IdleClock::active&&!ConnectTouch::active&&!DeskTouch::active&&!CardsTable::isActive()&&!menuOpen)PigNews::update(ClockLocation::saved.name);
 ScreenSettings::updateNightBrightness(lcd,Sky::isNight());
 if(IdleClock::requested){IdleClock::requested=false;menuOpen=false;stopTouchControl();IdleClock::open();}
 if(!IdleClock::calendar&&!menuOpen&&!ConnectTouch::active&&!DeskTouch::active&&!CardsTable::isActive()&&!touchWasDown&&!IdleClock::active&&IdleClock::enabled&&now-IdleClock::lastInput>=uint32_t(IdleClock::delayMinutes)*60000){stopTouchControl();IdleClock::open();}
 // Clock is an overlay on the original living scene, not a separate mascot screen.
 if(ScreenSettings::changed){
  stopTouchControl();
  waitTouchRelease=true; // Ignore the finger until released after rotating.
  ScreenSettings::apply(lcd,true);PigMenu::dirty=true;
 }
 if(PigAlarm::page){stopTouchControl();PigAlarm::draw(frame);frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,lcd.width()/240.0f,lcd.height()/135.0f);return;}
 if(IdleClock::calendar){stopTouchControl();if(IdleClock::calendarDirty){IdleClock::calendarDirty=false;IdleClock::draw(frame);frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,lcd.width()/240.0f,lcd.height()/135.0f);}return;}
 if(ConnectTouch::active){
  if(ConnectTouch::update(frame))frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,lcd.width()/240.0f,lcd.height()/135.0f);
  return;
 }
 if(DeskTouch::active){
  DeskTouch::update(frame,lcd);
  return;
 }
 if(menuOpen) {
  if(!PigMenu::dirty)return;
  drawMenu();
  frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,
                       lcd.width()/240.0f,lcd.height()/135.0f);
  return;
 }

 // CLOCK shares autonomous life by day, rests at local night, and stays speechless.
 static bool clockResting=false, wasSittingBeforeClock=false;
 if(IdleClock::active){
  if(!clockResting){wasSittingBeforeClock=Avatar::isSitting();clockResting=true;}
  time_t clockNow=time(nullptr);
  struct tm localClock={};
  bool clockNight=false;
  if(clockNow>1700000000){localtime_r(&clockNow,&localClock);clockNight=localClock.tm_hour<7||localClock.tm_hour>=23;}
  Avatar::setDigging(false);
  if(clockNight){
   Avatar::playerWalkHold(0);
   Avatar::setSitting(true);
   Avatar::setManualWalk(false);
  }else if(Avatar::isSitting()){
   Avatar::setSitting(false);
  }
 }else if(clockResting){
  Avatar::setSitting(wasSittingBeforeClock);
  clockResting=false;
 }
 Weather::update();SeasonalFx::update();
 if(!IdleClock::active)Wolf::update();
 Mood::update();Mood::onIdle();
 // No duplicate full-size grass outside the scaled scene.
 frame.fillRect(0,16,240,105,Sky::topColor());
 // The original sky/grass redraw only the upper scene. Clear the entire
 // sprite first so feet, sitting poses and particles cannot leave trails.
 scene.fillSprite(COLOR_BG);
 Avatar::draw(scene);
 if(!CardsTable::isActive()){
 if(SceneLayers::wolf) Wolf::draw(scene);
 if(SceneLayers::weather) {Weather::drawBirds(scene,COLOR_FG);Weather::draw(scene,COLOR_FG,COLOR_BG);}
 if(SceneLayers::seasonFx) SeasonalFx::draw(scene);

 }else{
 topBar.setTextSize(1);
 }
 drawBars();
 topBar.pushSprite(&frame,0,0);
 scene.pushSprite(&frame,0,16);
 if(SceneLayers::mood&&!CardsTable::isActive()&&!IdleClock::active){Mood::draw(frame,16);}
 topBar.pushSprite(&frame,0,0);
 // Underground and UI retain their original speed and size.
 bottomBar.pushSprite(&frame,0,121);
 // Real local date and the selected city's measured weather; UI never scales with scene.
 if(!IdleClock::active&&!CardsTable::isActive()){
  char date[16]="--.--.----";
  time_t nowDate=time(nullptr);
  if(nowDate>1700000000){struct tm local;localtime_r(&nowDate,&local);strftime(date,sizeof(date),"%d.%m",&local);}
  drawBottomLabel(date,29);
  String weather="-- C";
  if(LiveWeather::valid){
   weather=String(LiveWeather::temperature,1)+"C";
   if(!ClockLocation::fetchOK)weather+="*";
  }
  drawBottomLabel(weather,211);
 }
 // Transparent centred label, lower on the screen, with a thin outline.
 drawBottomLabel(String("L")+XP::getLevel()+" XP "+XP::intoLevel(),120);
 frame.setTextDatum(lgfx::TL_DATUM);
 if(IdleClock::active){
  IdleClock::draw(frame);
  if(IdleClock::forecast){
   frame.fillSprite(0x0843);
   IdleClock::outlined(frame,PigNews::language?"ПОГОДА НА ДВА ДНЯ":"TWO-DAY OUTLOOK",120,2);
   IdleClock::outlined(frame,ClockLocation::saved.name,120,16);
   if(ClockLocation::forecastValid){
    for(int i=0;i<2;i++){
     auto& d=ClockLocation::forecastDays[i];
     int x=5+i*118, cx=x+56;
     frame.fillRoundRect(x,32,112,81,5,0x1927);
     frame.drawRoundRect(x,32,112,81,5,0x3A6C);
     frame.drawFastHLine(x+12,49,88,0x3A6C);
     int yy=0,mm=0,dd=0;
     sscanf(d.date.c_str(),"%d-%d-%d",&yy,&mm,&dd);
     struct tm day={};day.tm_year=yy-1900;day.tm_mon=mm-1;day.tm_mday=dd;day.tm_hour=12;day.tm_isdst=-1;
     mktime(&day);
     const char* en[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
     const char* ru[]={"ВС","ПН","ВТ","СР","ЧТ","ПТ","СБ"};
     String date=String(PigNews::language?ru[day.tm_wday]:en[day.tm_wday])+"  "+d.date.substring(8,10)+"."+d.date.substring(5,7);
     IdleClock::outlined(frame,date,cx,36);
     // Compact pixel-like weather glyph, kept inside its own column.
     int ix=x+18,iy=62;
     if(d.code<=2){
      frame.fillCircle(ix,iy,6,0xFFE0);
      for(int k=-1;k<=1;k+=2){frame.drawFastHLine(ix+k*10-1,iy,3,0xFFE0);frame.drawFastVLine(ix,iy+k*10-1,3,0xFFE0);}
     }
     if(d.code>0){
      frame.fillCircle(ix-4,iy+2,5,0xBDF7);frame.fillCircle(ix+2,iy,7,0xBDF7);
      frame.fillRect(ix-8,iy+2,18,6,0xBDF7);
     }
     if(d.code>=51){
      bool snow=(d.code>=71&&d.code<=77)||d.code==85||d.code==86;
      for(int k=0;k<3;k++){int px=ix-6+k*6;frame.drawLine(px,iy+11,px-1,iy+14,snow?0xFFFF:0x55DF);if(snow)frame.drawFastHLine(px-2,iy+12,3,0xFFFF);}
     }
     String high=(d.high>0?String("+"):String(""))+String(d.high,0);
     IdleClock::outlined(frame,high+" C",x+73,55,2);
     String low=(d.low>0?String("+"):String(""))+String(d.low,0);
     IdleClock::outlined(frame,(PigNews::language?String("Ночью "):String("Night "))+low+" C",cx,83);
     IdleClock::outlined(frame,ClockLocation::skyLabel(d.code),cx,98);
    }
   }else IdleClock::outlined(frame,ClockLocation::provider?"Forecast: Open-Meteo only":"Forecast unavailable",120,58);
   IdleClock::outlined(frame,"Tap to return",120,119);
  }else if(!IdleClock::calendar){
   IdleClock::outlined(frame,ClockLocation::saved.name.isEmpty()?String("Choose LOCATION"):ClockLocation::saved.name,120,34);
   if(LiveWeather::valid){
    IdleClock::outlined(frame,String(LiveWeather::temperature,1)+" C  "+ClockLocation::skyLabel(LiveWeather::code),120,49);
   }else IdleClock::outlined(frame,ClockLocation::weatherStatus,120,49);
  }
  frame.setTextDatum(lgfx::TL_DATUM);
 }


 // Random two-axis impact: fresh direction each frame, then soft decay.
 // Clock and card table stay steady. No old-frame trails or black gaps.
 float dx=0,dy=0;
 if(Display::isShaking()&&!CardsTable::isActive()&&!IdleClock::active){
  float decay=Display::getShakeDecay();
  float amp=Display::getShakeIntensity()*decay;
  dx=(int32_t(esp_random()%2001)-1000)*amp/1000.0f;
  dy=(int32_t(esp_random()%2001)-1000)*amp/1000.0f;
 }
 float sx=lcd.width()/240.0f,sy=lcd.height()/135.0f;
 frame.pushRotateZoom(&lcd,(120+dx)*sx,(67.5f+dy)*sy,0,sx,sy);
 // Fill only exposed strips from this very same complete frame.
 int wrapX=dx>0?-240:dx<0?240:0;
 int wrapY=dy>0?-135:dy<0?135:0;
 if(wrapX)frame.pushRotateZoom(&lcd,(120+dx+wrapX)*sx,(67.5f+dy)*sy,0,sx,sy);
 if(wrapY)frame.pushRotateZoom(&lcd,(120+dx)*sx,(67.5f+dy+wrapY)*sy,0,sx,sy);
 if(wrapX&&wrapY)frame.pushRotateZoom(&lcd,(120+dx+wrapX)*sx,(67.5f+dy+wrapY)*sy,0,sx,sy);
}
