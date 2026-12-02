#pragma once
#include <Arduino.h>
namespace PigNews {
extern uint8_t mode, language, source;
void begin();
void save();
void update(const String& city);
String next();
String page(const String& text, unsigned index);
}
