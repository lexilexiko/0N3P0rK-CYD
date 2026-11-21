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
#include "piglet/wolf.h"
#include "ui/display.h"
#include "ui/pig_touch_menu.h"
#include "core/xp.h"
#include "modes/desk_touch.h"
#include "ui/connect_touch.h"
#include "ui/files_touch.h"
#include "ui/task_monitor.h"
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
void drawMenu() { PigMenu::draw(frame); }
void handleTouch() {
 int32_t x=0, y=0;
 TouchAction action=TouchAction::None;
 bool down=lcd.getTouch(&x,&y);
 bool pressed=down&&!touchWasDown;
 touchWasDown=down;
 if(waitTouchRelease) {
  if(!down) waitTouchRelease=false;
  return;
 }
 // Coordinates use the same logical 240x135 frame as the scene.
 int ux=down ? x*240/lcd.width() : -1;
 int uy=down ? y*135/lcd.height() : -1;
 if(TaskMonitor::active){
  if(pressed){if(TaskMonitor::touch(ux,uy)){menuOpen=true;PigMenu::open();}waitTouchRelease=true;}
  return;
 }
 if(FilesTouch::active){
  if(pressed){if(FilesTouch::touch(ux,uy))menuOpen=true;waitTouchRelease=true;}
  return;
 }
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
   if(PigMenu::taskRequested){PigMenu::taskRequested=false;stopTouchControl();TaskMonitor::open();menuOpen=false;}
   if(PigMenu::filesRequested){PigMenu::filesRequested=false;stopTouchControl();FilesTouch::open();menuOpen=false;}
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
    Avatar::getSkyHud(sky, sizeof(sky));
    topBar.setTextDatum(lgfx::TC_DATUM);
    topBar.drawString(sky, DISPLAY_W / 2, 4);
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
 if(SceneLayers::trees) Trees::drawUnderground(bottomBar,fringe,0x6240);
 }
 bottomBar.fillRect(2,3,236,10,dirt);
 bottomBar.setTextSize(1);bottomBar.setTextDatum(lgfx::TL_DATUM);bottomBar.setTextColor(0xFFFF);
 char xpText[40];snprintf(xpText,sizeof(xpText),"L%u  XP %lu/%lu",unsigned(XP::getLevel()),(unsigned long)XP::intoLevel(),(unsigned long)XP::needForNext());
 bottomBar.drawString(xpText,3,3);
 bottomBar.drawRect(159,4,78,7,0xFFFF);
 bottomBar.fillRect(160,5,76*XP::intoLevel()/XP::needForNext(),5,0xFFE0);
}
void setup(){
 Serial.begin(115200);
 lcd.init();ScreenSettings::load();ScreenSettings::apply(lcd);
 // Reserve Wi-Fi driver / RF memory before the large drawing buffers.
 ConnectTouch::beginSaved();
 // Mount without formatting; existing files are left untouched.
 Storage::begin();
 scene.setColorDepth(16);
 // The composite frame uses RGB332: halves its RAM, while scene art stays RGB565.
 topBar.setColorDepth(16); bottomBar.setColorDepth(16); frame.setColorDepth(8);
 if(!topBar.createSprite(240,16)||!bottomBar.createSprite(240,14)||!frame.createSprite(240,135)||!scene.createSprite(240,105)){Serial.println("Scene allocation failed");while(true)delay(1000);}
 SceneLayers::init();Weather::init();SeasonalFx::init();Wolf::init();Avatar::init();Mood::init();XP::begin();
 Serial.println("Original pig scene ready");
}
void loop(){
 uint32_t now=millis();if(now-lastFrame<50){delay(1);return;}lastFrame=now;
 XP::tick();
 handleTouch();
 if(ScreenSettings::changed)ScreenSettings::apply(lcd,true);
 if(TaskMonitor::active){
  if(TaskMonitor::update(frame))frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,lcd.width()/240.0f,lcd.height()/135.0f);
  return;
 }
 if(FilesTouch::active){
  if(FilesTouch::update(frame))frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,lcd.width()/240.0f,lcd.height()/135.0f);
  return;
 }
 if(ConnectTouch::active){
  if(ConnectTouch::update(frame))frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,lcd.width()/240.0f,lcd.height()/135.0f);
  return;
 }
 if(DeskTouch::active){
  DeskTouch::update(frame,lcd);
  return;
 }
 if(menuOpen) {
  drawMenu();
  frame.pushRotateZoom(&lcd,lcd.width()/2.0f,lcd.height()/2.0f,0,
                       lcd.width()/240.0f,lcd.height()/135.0f);
  return;
 }
 Weather::update();SeasonalFx::update();Wolf::update();Mood::update();Mood::onIdle();
 // The original sky/grass redraw only the upper scene. Clear the entire
 // sprite first so feet, sitting poses and particles cannot leave trails.
 scene.fillSprite(COLOR_BG);
 Avatar::draw(scene);
 if(!CardsTable::isActive()){
 if(SceneLayers::wolf) Wolf::draw(scene);
 if(SceneLayers::weather) {Weather::drawBirds(scene,COLOR_FG);Weather::draw(scene,COLOR_FG,COLOR_BG);}
 if(SceneLayers::seasonFx) SeasonalFx::draw(scene);
 if(SceneLayers::mood) Mood::draw(scene);
 }else{
 topBar.setTextSize(1);
 }
 drawBars();
 topBar.pushSprite(&frame,0,0);
 scene.pushSprite(&frame,0,16);
 bottomBar.pushSprite(&frame,0,121);
 // Pure horizontal translation: no zoom pulse. Wrap the narrow exposed
 // edge with the opposite edge of this same frame, never an old frame.
 float dx=0;
 if(Display::isShaking()&&!CardsTable::isActive()){
  float amp=Display::getShakeIntensity()*Display::getShakeDecay();
  dx=((millis()/25)%2 ? 1.0f : -1.0f)*amp;
 }
 float sx=lcd.width()/240.0f,sy=lcd.height()/135.0f;
 frame.pushRotateZoom(&lcd,(120+dx)*sx,67.5f*sy,0,sx,sy);
 if(dx>0)frame.pushRotateZoom(&lcd,(120+dx-240)*sx,67.5f*sy,0,sx,sy);
 else if(dx<0)frame.pushRotateZoom(&lcd,(120+dx+240)*sx,67.5f*sy,0,sx,sy);
}
