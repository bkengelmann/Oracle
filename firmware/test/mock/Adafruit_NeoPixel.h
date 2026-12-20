#pragma once
#include "Arduino.h"
#define NEO_GRB 0
#define NEO_KHZ800 0
class Adafruit_NeoPixel { public: Adafruit_NeoPixel(int, int, int) {} void begin() {} void show() {}
  void setBrightness(int) {} void setPixelColor(int, uint8_t, uint8_t, uint8_t) {} };
