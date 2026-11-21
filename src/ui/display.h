#pragma once
#include <M5Unified.h>
#define DISPLAY_W 240
#define DISPLAY_H 135
#define TOP_BAR_H 16
#define BOTTOM_BAR_H 14
#define MAIN_H 105
inline uint16_t getColorFG(){return 0xEF5D;}
inline uint16_t getColorBG(){return 0x2145;}
#define COLOR_FG getColorFG()
#define COLOR_BG getColorBG()
enum class NoticeKind { REWARD, STATUS, WARNING, ERROR };
enum class NoticeChannel { AUTO, TOAST, TOP_BAR };
namespace Display {
extern uint32_t shakeUntil, shakeStart; extern uint8_t shakePower;
inline void showToast(const char*,uint32_t=2000){}
inline void notify(NoticeKind,const char*,uint32_t=2000,NoticeChannel=NoticeChannel::AUTO){}
inline bool isShaking(){return int32_t(shakeUntil-millis())>0;}
inline uint8_t getShakeIntensity(){return isShaking()?shakePower:0;}
inline float getShakeDecay(){return isShaking()?float(shakeUntil-millis())/float(shakeUntil-shakeStart):0;}
inline void triggerScreenShake(uint8_t p,uint32_t ms){shakeStart=millis();shakeUntil=shakeStart+ms;shakePower=p;}
inline uint8_t* mainCanvasBuffer(){return nullptr;}
inline size_t mainCanvasBufferSize(){return 0;}
}
