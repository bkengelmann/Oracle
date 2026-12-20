// =====================================================================
//  POCKET ORACLE  -  ESP32-S3 firmware
//  A spectator presses the button; a tiny language model running on this
//  chip writes a prophecy nobody wrote, and the receipt printer prints it.
// =====================================================================
#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <Adafruit_Thermal.h>
#include <Adafruit_NeoPixel.h>
#include "esp_random.h"
#include "config.h"
#include "oracle_core.h"
#include "oracle_filter.h"
#include "known_lines.h"

static HardwareSerial PrinterSerial(1);
static Adafruit_Thermal printer(&PrinterSerial);
static Adafruit_NeoPixel eye(EYE_PIXELS, PIN_EYE < 0 ? 0 : PIN_EYE, NEO_GRB + NEO_KHZ800);
static Preferences prefs;

static OracleModel model;
static OracleFilter filt;
static bool modelReady = false;
static uint32_t prophecyNo = 0;

// ------------------------------------------------------------- the eye
static void eyeFill(uint8_t r, uint8_t g, uint8_t b) {
    if (PIN_EYE < 0) return;
    for (int i = 0; i < EYE_PIXELS; i++) eye.setPixelColor(i, r, g, b);
    eye.show();
}

// idle: a low ember that flickers like a candle
static void eyeIdle() {
    if (PIN_EYE < 0) return;
    static uint32_t last = 0;
    if (millis() - last < 60) return;
    last = millis();
    for (int i = 0; i < EYE_PIXELS; i++) {
        uint8_t f = 10 + (esp_random() % 18);
        eye.setPixelColor(i, f, f / 6, 0);
    }
    eye.show();
}

// thinking: a slow violet swirl, called after every token the model writes
static void onToken(int n, void *) {
    if (PIN_EYE >= 0) {
        float t = millis() / 400.0f;
        for (int i = 0; i < EYE_PIXELS; i++) {
            float w = 0.5f + 0.5f * sinf(t + i * 6.2832f / EYE_PIXELS);
            eye.setPixelColor(i, (uint8_t)(20 + 70 * w), 0, (uint8_t)(40 + 120 * w));
        }
        eye.show();
    }
    if (PIN_HUM >= 0) analogWrite(PIN_HUM, (n & 1) ? 90 : 60);   // an uneven hum
    yield();
}

static void humOff() { if (PIN_HUM >= 0) analogWrite(PIN_HUM, 0); }

// two quick dips: your private "armed" signal; reads as a candle gutter
static void eyeAck(int times) {
    for (int k = 0; k < times; k++) { eyeFill(0, 0, 0); delay(90); eyeFill(30, 5, 0); delay(120); }
}

// ------------------------------------------------------------- loading
static void *loadFile(const char *path, size_t *len) {
    File f = LittleFS.open(path, "r");
    if (!f) { Serial.printf("missing %s (did you upload the filesystem image?)\n", path); return nullptr; }
    *len = f.size();
    void *buf = ps_malloc(*len);
    if (!buf) { Serial.printf("no PSRAM for %s\n", path); f.close(); return nullptr; }
    size_t got = f.read((uint8_t *)buf, *len);
    f.close();
    if (got != *len) { Serial.printf("short read %s\n", path); free(buf); return nullptr; }
    return buf;
}

static bool loadModel() {
    if (!psramFound()) { Serial.println("No PSRAM found. Needs an ESP32-S3 with 8 MB PSRAM (N16R8)."); return false; }
    if (!LittleFS.begin(false)) { Serial.println("LittleFS mount failed."); return false; }
    size_t ml = 0, tl = 0;
    void *mb = loadFile("/model.bin", &ml);
    void *tb = loadFile("/tokenizer.bin", &tl);
    if (!mb || !tb) return false;
    int rc = oracle_load(&model, mb, ml, tb, tl);
    if (rc) { Serial.printf("model load error %d\n", rc); return false; }
    oracle_seed(&model, ((uint64_t)esp_random() << 32) | esp_random());
    Serial.printf("Oracle awake: dim %d, %d layers, %u KB weights. Free PSRAM %u KB\n",
                  model.c.dim, model.c.n_layers, (unsigned)(ml / 1024), (unsigned)(ESP.getFreePsram() / 1024));
    return true;
}

// ------------------------------------------------------------- printing
static void printWrapped(const String &text) {
    String line, word;
    auto flushWord = [&]() {
        if (!word.length()) return;
        if (line.length() + (line.length() ? 1 : 0) + word.length() > PRINTER_COLS) { printer.println(line); line = ""; }
        if (line.length()) line += ' ';
        line += word; word = "";
    };
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        if (c == ' ') flushWord(); else word += c;
    }
    flushWord();
    if (line.length()) printer.println(line);
}

static void printReceipt(const String &text) {
    eyeFill(160, 20, 0);
    printer.wake();
    printer.justify('C');
    printer.setSize('S');
    printer.println(F(RECEIPT_HEADER));
    printer.println(F("--------------------------------"));
    printer.feed(1);
    printer.justify('L');
    printer.boldOn();
    printWrapped(text);
    printer.boldOff();
    printer.feed(1);
    printer.justify('C');
    printer.println(F("--------------------------------"));
    char no[40];
    snprintf(no, sizeof no, "Prophecy No. %04lu", (unsigned long)prophecyNo);
    printer.println(no);
    printer.println(F(RECEIPT_FOOTER));
    printer.feed(4);
    printer.sleep();
    Serial.printf("[%lu] %s\n", (unsigned long)prophecyNo, text.c_str());
}

// ------------------------------------------------------------- writing
static const char *VALUES[] = {"Ace", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten", "Jack", "Queen", "King"};
static const char *SUITS[]  = {"Clubs", "Hearts", "Spades", "Diamonds"};

static String fillCard(const char *tmpl, int value, int suit) {
    String s(tmpl);
    s.replace("{CARD}", String(VALUES[value - 1]) + " of " + SUITS[suit - 1]);
    return s;
}

static String writeProphecy(const char *prefix) {
    char buf[400];
    OracleGenArgs a = { GEN_TEMPERATURE, GEN_TOP_P, 60, prefix, onToken, nullptr };
    for (int t = 0; t < MAX_TRIES; t++) {
        uint32_t t0 = millis();
        int n = oracle_generate(&model, &a, buf, sizeof buf);
        Serial.printf("  try %d: %d tokens in %lu ms, fluency %.2f: %s\n", t + 1, n, (unsigned long)(millis() - t0), model.last_score, buf);
        if (model.last_score >= MIN_FLUENCY && oracle_line_ok(&filt, buf, LINE_MIN_CHARS, LINE_MAX_CHARS)) {
            oracle_remember(&filt, buf);
            return String(buf);
        }
    }
    return String();
}

static void prophesy(int cardValue, int cardSuit, int preset) {
    prophecyNo++;
    prefs.putUInt("count", prophecyNo);
    String line;
    if (preset >= 0) {
        line = PRESET_LINES[preset % COUNT(PRESET_LINES)];
        for (int i = 0; i < 25; i++) { onToken(i, nullptr); delay(80); }   // same theatre as a real one
    } else if (!modelReady) {
        line = EMERGENCY_LINES[esp_random() % COUNT(EMERGENCY_LINES)];
        for (int i = 0; i < 25; i++) { onToken(i, nullptr); delay(80); }
    } else if (cardValue) {
        String open = fillCard(FORCED_OPENINGS[esp_random() % COUNT(FORCED_OPENINGS)], cardValue, cardSuit);
        line = writeProphecy(open.c_str());
        if (!line.length()) line = fillCard(FORCED_FALLBACKS[esp_random() % COUNT(FORCED_FALLBACKS)], cardValue, cardSuit);
    } else {
        line = writeProphecy(nullptr);
        if (!line.length()) line = EMERGENCY_LINES[esp_random() % COUNT(EMERGENCY_LINES)];
    }
    humOff();
    printReceipt(line);
}

// ------------------------------------------------------------- buttons
struct Btn {
    int pin; bool down = false; uint32_t changed = 0;
    // returns +1 on press, -1 on release, 0 otherwise (debounced)
    int poll() {
        bool d = digitalRead(pin) == LOW;
        if (d != down && millis() - changed > 25) { down = d; changed = millis(); return d ? 1 : -1; }
        return 0;
    }
};
static Btn mainBtn{PIN_BUTTON}, secretBtn{PIN_SECRET};

// secret tap state
static int taps = 0, stage = 0;          // stage 0 = counting value, 1 = counting suit
static int pendValue = 0;
static int armedValue = 0, armedSuit = 0;
static uint32_t lastTap = 0;
static bool secretChord = false;          // secret was held during a main press
static int presetIndex = 0;

static void secretLogic() {
    int ev = secretBtn.poll();
    static uint32_t pressedAt = 0;
    if (ev == 1) { pressedAt = millis(); if (mainBtn.down) secretChord = true; }
    if (ev == -1) {
        uint32_t held = millis() - pressedAt;
        if (secretChord) { secretChord = false; return; }       // was a chord, not a tap
        if (held >= 2000) {                                      // long hold: disarm everything
            taps = stage = pendValue = armedValue = armedSuit = 0;
            eyeAck(1);
            Serial.println("disarmed");
            return;
        }
        taps++; lastTap = millis();
    }
    // a pause ends a group of taps
    if (taps && !secretBtn.down && millis() - lastTap > 1200) {
        if (stage == 0) {
            if (taps >= 1 && taps <= 13) { pendValue = taps; stage = 1; }
        } else {
            if (taps >= 1 && taps <= 4) {
                armedValue = pendValue; armedSuit = taps;
                Serial.printf("armed: %s of %s\n", VALUES[armedValue - 1], SUITS[armedSuit - 1]);
                eyeAck(2);
            }
            stage = 0; pendValue = 0;
        }
        taps = 0;
    }
    // abandon a half-entered card after 6 s
    if (stage == 1 && !taps && millis() - lastTap > 6000) { stage = 0; pendValue = 0; }
}

// ------------------------------------------------------------- setup / loop
void setup() {
    Serial.begin(115200);
    delay(300);
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    pinMode(PIN_SECRET, INPUT_PULLUP);
    if (PIN_HUM >= 0) { pinMode(PIN_HUM, OUTPUT); analogWrite(PIN_HUM, 0); }
    if (PIN_EYE >= 0) { eye.begin(); eye.setBrightness(120); eyeFill(0, 0, 0); }

    PrinterSerial.begin(PRINTER_BAUD, SERIAL_8N1, PIN_PRINTER_RX, PIN_PRINTER_TX);
    printer.begin(PRINTER_HEAT);
    printer.sleep();

    prefs.begin("oracle", false);
    prophecyNo = prefs.getUInt("count", 0);
    oracle_filter_init(&filt);
    oracle_set_known(KNOWN_LINES, KNOWN_LINES_COUNT);
    modelReady = loadModel();
    if (!modelReady) Serial.println("Running on emergency lines only.");
    eyeAck(1);
}

void loop() {
    secretLogic();
    int ev = mainBtn.poll();
    if (ev == 1) {
        if (secretBtn.down) {                     // chord: hidden + main = preset line
            secretChord = true;
            prophesy(0, 0, presetIndex++);
        } else {
            int v = armedValue, s = armedSuit;
            armedValue = armedSuit = 0;           // a forced line is used once
            prophesy(v, s, -1);
        }
        // ignore button bounces that happened while printing
        mainBtn.down = digitalRead(PIN_BUTTON) == LOW; mainBtn.changed = millis();
    }
    eyeIdle();
    delay(5);
}
