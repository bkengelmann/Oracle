// Runs the real main.cpp against desktop mocks with scripted button presses.
#include "mock/Arduino.h"
uint32_t g_millis = 0; int g_pins[64]; EspClass ESP; SerialMock Serial;
#include "mock/LittleFS.h"
LittleFSMock LittleFS;
#include "mock/Adafruit_Thermal.h"
std::string g_receipt;
#include "../src/main.cpp"

static void run(uint32_t ms) { uint32_t end = g_millis + ms; while (g_millis < end) loop(); }
static void press(int pin, uint32_t hold = 100) { g_pins[pin] = LOW; run(hold); g_pins[pin] = HIGH; run(150); }
static void receipt(const char *title) {
  std::printf("\n===== %s =====\n%s", title, g_receipt.c_str()); g_receipt.clear(); }

int main() {
  for (int &p : g_pins) p = HIGH;
  srand(7);
  setup();
  press(PIN_BUTTON); receipt("normal press 1");
  press(PIN_BUTTON); receipt("normal press 2");
  for (int i = 0; i < 7; i++) press(PIN_SECRET, 80);   // Seven
  run(1500);
  for (int i = 0; i < 3; i++) press(PIN_SECRET, 80);   // Spades
  run(1500);
  press(PIN_BUTTON); receipt("forced: Seven of Spades");
  press(PIN_BUTTON); receipt("after forced (should be normal)");
  g_pins[PIN_SECRET] = LOW; run(100); press(PIN_BUTTON); g_pins[PIN_SECRET] = HIGH; run(1500);
  receipt("chord: preset line 1");
  for (int i = 0; i < 12; i++) press(PIN_SECRET, 80); run(1500);   // Queen
  for (int i = 0; i < 2; i++) press(PIN_SECRET, 80); run(1500);    // Hearts
  press(PIN_SECRET, 2500); run(200);                                // long hold: disarm
  press(PIN_BUTTON); receipt("after disarm (should be normal)");
  return 0;
}
