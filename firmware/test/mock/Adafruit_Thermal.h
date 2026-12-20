#pragma once
#include "Arduino.h"
extern std::string g_receipt;
class Adafruit_Thermal { public: Adafruit_Thermal(HardwareSerial *) {}
  void begin(int) {} void wake() {} void sleep() {} void justify(char) {} void setSize(char) {}
  void boldOn() {} void boldOff() {} void feed(int n) { while (n--) g_receipt += "\n"; }
  void println(const char *s) { g_receipt += s; g_receipt += "\n"; }
  void println(const String &s) { println(s.c_str()); } };
