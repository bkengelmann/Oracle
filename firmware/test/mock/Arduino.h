// Minimal desktop stand-ins for the Arduino/ESP32 APIs main.cpp uses (test only).
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#define F(s) s
#define LOW 0
#define HIGH 1
#define INPUT_PULLUP 2
#define OUTPUT 1
#define SERIAL_8N1 0
extern uint32_t g_millis; extern int g_pins[64];
inline uint32_t millis() { return g_millis; }
inline void delay(uint32_t ms) { g_millis += ms; }
inline void yield() {}
inline void pinMode(int, int) {}
inline int digitalRead(int p) { return g_pins[p]; }
inline void analogWrite(int, int) {}
inline void *ps_malloc(size_t n) { return malloc(n); }
inline bool psramFound() { return true; }
struct EspClass { uint32_t getFreePsram() { return 6000000; } }; extern EspClass ESP;
class String {
  std::string s;
 public:
  String() {} String(const char *c) : s(c ? c : "") {} String(const std::string &x) : s(x) {}
  size_t length() const { return s.size(); }
  char operator[](size_t i) const { return s[i]; }
  String &operator+=(char c) { s += c; return *this; }
  String &operator+=(const String &o) { s += o.s; return *this; }
  String &operator=(const char *c) { s = c; return *this; }
  friend String operator+(const String &a, const String &b) { return String(a.s + b.s); }
  friend String operator+(const String &a, const char *b) { return String(a.s + b); }
  void replace(const char *f, const String &r) { size_t p; std::string ff(f); while ((p = s.find(ff)) != std::string::npos) s.replace(p, ff.size(), r.s); }
  const char *c_str() const { return s.c_str(); }
};
struct SerialMock {
  void begin(int) {}
  template <typename... A> void printf(const char *f, A... a) { std::printf(f, a...); }
  void println(const char *s) { std::printf("%s\n", s); }
}; extern SerialMock Serial;
class HardwareSerial { public: HardwareSerial(int) {} void begin(int, int, int, int) {} };
