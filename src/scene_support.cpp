#include "core/xp.h"
#include "audio/sfx.h"
#include "ui/display.h"
namespace Display {uint32_t shakeUntil=0,shakeStart=0;uint8_t shakePower=0;}
namespace SFX { bool isPlaying(){return false;} void play(Event){} void tone(uint16_t,uint16_t){} }
