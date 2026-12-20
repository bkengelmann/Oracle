#pragma once
#include "Arduino.h"
class Preferences { uint32_t v = 0; public: void begin(const char *, bool) {} uint32_t getUInt(const char *, uint32_t d) { return v ? v : d; } void putUInt(const char *, uint32_t x) { v = x; } };
