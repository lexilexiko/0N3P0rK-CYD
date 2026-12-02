// Slim personality config for the Tamagotchi pig.
// WiFi / API keys live in Net (Stamp NVS), not here.
#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <Preferences.h>
#include "../storage/littlefs_ops.h"

constexpr int8_t RADIO_RSSI_NO_LIMIT = INT8_MIN;

enum class SkyMode : uint8_t {
    AUTO = 0,
    DAY = 1,
    NIGHT = 2
};
static const uint8_t SKY_MODE_COUNT = 3;

enum class PigSkin : uint8_t {
    CLASSIC = 0,
    BLUSH   = 1,
    HOG     = 2,
    ZOMBIE  = 3,
    RETRO   = 4,
    SHADOW  = 5,
    CANDY   = 6,
    GOLD    = 7,
    DIRTY   = 8,  // alley / dumpster pig — unlock with CITY (lv 25)
    BOAR    = 9   // forest boar — available from the start
};
static const uint8_t PIG_SKIN_COUNT = 10;

enum class SeasonMode : uint8_t {
    AUTO   = 0,
    SPRING = 1,
    SUMMER = 2,
    AUTUMN = 3,
    WINTER = 4,
    RETRO  = 5,
    NOIR   = 6,
    CITY   = 7,  // urban alley — unlock lv 25
    DESERT = 8   // dunes / palms — unlock lv 30
};
static const uint8_t SEASON_MODE_COUNT = 9;

enum class Season : uint8_t {
    SPRING = 0,
    SUMMER = 1,
    AUTUMN = 2,
    WINTER = 3,
    RETRO  = 4,
    NOIR   = 5,
    CITY   = 6,
    DESERT = 7
};
static const uint8_t SEASON_COUNT = 4;

struct PersonalityConfig {
    char name[32] = "Pig";
    uint8_t soundLevel = 1;
    uint8_t brightness = 80;
    uint8_t dimLevel = 20;
    uint16_t dimTimeout = 30;
    uint8_t skyMode = 0;
    uint8_t pigSkin = 0;
    uint16_t fieldWidth = 590;  // Cyclic scene width in pixels (240..1230).
    uint8_t fruitTreeCount = 1; // PIG → FLORA, 1..3.
    uint8_t decorTreeCount = 1;
    uint8_t bushCount = 1;
    bool tusksEnabled = true;
    uint8_t pigSkinAlive = 0;  // last non-zombie skin (restore on 5 hearts)
    uint8_t nightWolfBites = 0;
    bool zombieSkinUnlocked = false;
    uint8_t seasonMode = 0;
    bool animTest = false;
    bool wolfEnabled = true;
    bool propsEnabled = true;  // seasonal daily props (lv35 / P0rkP0rk)
    bool friendEnabled = true; // companion pig (lv 40+)
    bool cardsEnabled = true;  // cards table toggle
    uint8_t scrollSpeed = 9;
    // Seconds between automatic snout monologues. 2..10 (PIG menu TALK SEC).
    uint8_t talkIntervalSec = 5;
    bool fruitTreesAmbient = true;
    bool freeLife = true;  // pig walks/jumps/hides even during functions
    // Cardputer RGB LED (WS2812)
    bool ledEnabled = true;
    uint8_t ledBright = 40;   // 0..100
    // MP3 player (SD /0N3P0rK/music) — playback volume in percent
    uint8_t mp3Volume = 70;   // 0..100
};


class Config { public: static PersonalityConfig& personality(){static PersonalityConfig p;return p;} static void loadLook(){Preferences n;n.begin("pig-look",true);auto& p=personality();p.pigSkin=n.getUChar("skin",0);if(p.pigSkin>=PIG_SKIN_COUNT)p.pigSkin=0;p.pigSkinAlive=p.pigSkin;p.seasonMode=n.getUChar("season",0);if(p.seasonMode>=SEASON_MODE_COUNT)p.seasonMode=0;n.end();} static void saveLook(){Preferences n;n.begin("pig-look",false);n.putUChar("skin",personality().pigSkin);n.putUChar("season",personality().seasonMode);n.end();} static bool isSDAvailable(){return Storage::available();} static void becomeZombie(){auto& p=personality();p.pigSkinAlive=p.pigSkin;p.pigSkin=3;} static void cureZombie(){personality().pigSkin=personality().pigSkinAlive;} };
