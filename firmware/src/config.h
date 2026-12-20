// =====================================================================
//  POCKET ORACLE  -  settings you may want to change
// =====================================================================
#pragma once

// ---------- pins (ESP32-S3-DevKitC-1 N16R8; avoid GPIO 26-37) ----------
#define PIN_PRINTER_TX   17   // ESP32 -> printer RX (data the printer receives)
#define PIN_PRINTER_RX   18   // printer TX -> ESP32 (optional, through a divider; may leave unwired)
#define PIN_BUTTON       4    // the spectator's big button, other leg to GND
#define PIN_SECRET       5    // your hidden button, other leg to GND
#define PIN_EYE          6    // NeoPixel ring data in (set to -1 if you skip the ring)
#define PIN_HUM          7    // small vibration motor through a transistor (-1 = none)
#define EYE_PIXELS       12

// ---------- printer ----------
#define PRINTER_BAUD     9600   // most CSN-A2 clones: 9600. Adafruit's own printer: 19200 (see its test page)
#define PRINTER_HEAT     120    // darker print = higher (up to ~200), lighter = lower
#define PRINTER_COLS     32     // characters per line on 58 mm paper, normal size

// ---------- the voice ----------
#define GEN_TEMPERATURE  0.85f  // higher = stranger, lower = safer and more repetitive
#define GEN_TOP_P        0.90f
#define LINE_MIN_CHARS   24
#define LINE_MAX_CHARS   150
#define MAX_TRIES        10     // regenerations before falling back to a stored line
#define MIN_FLUENCY      -0.72f // lines the model itself finds awkward score lower; they get rewritten

// Header and footer printed on every receipt. Use plain ASCII only.
#define RECEIPT_HEADER   "~ THE ORACLE SPEAKS ~"
#define RECEIPT_FOOTER   "It will not be written again."

// ---------- forced lines ----------
// Secret taps: tap the hidden button VALUE times (A=1 ... K=13), pause,
// then SUIT times (1 Clubs, 2 Hearts, 3 Spades, 4 Diamonds - CHaSeD), pause.
// The eye flickers twice: armed. The next spectator press weaves that card
// into a freshly written prophecy. Hold the hidden button 2 s to disarm.
//
// The model writes the rest of the line after one of these openings.
// {CARD} becomes e.g. "Seven of Spades".
static const char *FORCED_OPENINGS[] = {
    "The {CARD} has been waiting",
    "The {CARD} will find you",
    "Before the moon is full, the {CARD} will",
    "The cards have spoken: the {CARD} will",
    "The {CARD} is",
    "Watch for the {CARD}. It",
};
// If the model can't finish an opening cleanly, one of these prints instead.
static const char *FORCED_FALLBACKS[] = {
    "The {CARD} was chosen for you long before you touched the deck.",
    "The {CARD} has been waiting in the dark for your hand. It found it.",
    "Before the candle gutters, the {CARD} will be in your hand.",
};

// Hold the hidden button while the spectator presses: prints the next of
// these exact lines, in order. Write whatever your routine needs.
static const char *PRESET_LINES[] = {
    "The name you are thinking of begins with the letter that ends your own.",
    "You will choose a card. You will choose the one I have already seen.",
    "Look under your chair. The oracle left something for you.",
};

// Printed if the model ever fails to load, so the prop never goes silent on stage.
static const char *EMERGENCY_LINES[] = {
    "The spirits are quiet tonight. They are listening to you instead.",
    "Something old has been waiting for you to be ready. You are almost ready.",
    "The door you closed last winter has not forgotten the sound of your hand.",
    "Your shadow arrived a moment before you did.",
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
