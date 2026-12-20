# Pocket Oracle

A small stage prop. A spectator presses a brass button, the oracle's eye
swirls violet while it thinks, and a receipt printer hands over a one-line
prophecy that no person wrote. A tiny language model, trained from scratch
for this prop, runs on the ESP32-S3 itself. No internet, no phone.

## Web version

`index.html` runs the same model in a phone browser, with no server
(GitHub Pages: https://bkengelmann.github.io/Oracle/). Tap the brass button and
a receipt prints a fresh prophecy letter by letter. It uses the same bad-line
check and never prints a line it was taught word for word. After the first
visit it works offline, and it can be added to the home screen.

Performer controls: press and hold the top-left corner of the screen (or the
title) for about a second. Pick a card (value, then suit), or arm an exact line (a preset
or your own). The eye dips twice when armed, and a faint dot sits in the
top-left corner until the next press uses it.

```
index.html       the web page
web/             oracle-core.js (JS port of the model runner and filter),
                 worker.js, known.bin (training-line hashes), icons
sw.js            offline cache
firmware/        ESP32-S3 firmware (PlatformIO)
  src/main.cpp      buttons, eye, printer, secret controls
  src/config.h      pins, printer settings, forced lines  <- edit this one
  src/oracle_core.* the model runner (int8 Llama, from llama2.c)
  src/oracle_filter.* what is allowed to print
  data/             model.bin + tokenizer.bin (uploaded as the filesystem image)
  test/             desktop test harness and simulation
scripts/         how the model was made
  clean_corpus.py   public-domain gothic text -> data/prose.txt
  prophecies.py     original prophecy lines (hand-written + phrase grammar)
  train.py          tokenizer, data, two-stage training
  export.py         checkpoint -> int8 model.bin
samples/         printed lines from the finished model
```

## Parts

ESP32-S3 dev board with 8 MB PSRAM ("N16R8" or "N8R8"), a 5-9 V TTL serial
thermal receipt printer (built around the DFRobot DFR0503), a 9 V 4 A+ supply,
a 5 V 3 A buck converter (UBEC), a 12-LED NeoPixel ring, a 60 mm arcade button,
a small hidden momentary button (or reed switch), and an optional vibration
motor disc. Small parts: 330 ohm and 1 k resistors, 1000 uF capacitor, 2N2222
transistor, 1N4001 diode, 2.1 mm panel barrel jack. Paper: 57 mm thermal rolls,
30 mm diameter at most.

## Wiring

Everything shares one ground. Wire with the power unplugged.

| From | To | Note |
|---|---|---|
| 9 V jack + | Printer power red, UBEC input red | Printer runs straight off 9 V |
| 9 V jack - | Printer power black, UBEC input black | Ground |
| UBEC 5 V out | ESP32 5V pin, ring 5V | 1000 uF cap across 5 V and GND at the ring |
| UBEC GND out | ESP32 GND, ring GND | Common ground |
| GPIO 17 | Printer RX (data in) | Printer's TTL connector |
| Printer TX | Unconnected | Firmware never reads the printer |
| Printer data GND | ESP32 GND | Needed even with separate power |
| GPIO 4 | Arcade button, other leg to GND | Internal pull-up |
| GPIO 5 | Hidden button, other leg to GND | Internal pull-up |
| GPIO 6 | 330 ohm, then ring DIN | Keep it short |
| GPIO 7 | 1 k, then 2N2222 base | Emitter GND, collector to motor black, motor red to 5 V, 1N4001 across motor (stripe to 5 V) |

Pins avoid GPIO 26-37 (used by PSRAM). All pins are set in `config.h`.
Unplug the 9 V supply while uploading over USB so the two supplies never meet.

## Flashing (PlatformIO)

1. Install VS Code, then the PlatformIO extension.
2. Open the `firmware` folder.
3. Plug the board in by the port marked **UART** (or COM).
4. PlatformIO sidebar > `oracle` > Platform > **Upload Filesystem Image**. This copies the model.
5. Then **Upload**. Then **Monitor** to watch it think (115200 baud).
6. If the printer prints garbage, set `PRINTER_BAUD` in `config.h` to 19200
   (hold the printer's feed button while powering on to print its self-test
   page, which lists the speed).

Status: the firmware has passed a desktop simulation (`firmware/test`) but has
not yet been compiled for or run on a real ESP32-S3. The first upload is the
real hardware test.

## Secret controls

- **Force a card:** tap the hidden button VALUE times (A=1 ... K=13), pause,
  then SUIT times (1 Clubs, 2 Hearts, 3 Spades, 4 Diamonds), pause. The eye
  dips twice. The next press writes a fresh prophecy that names that card.
- **Exact line:** hold the hidden button while the spectator presses. Prints
  the next line from `PRESET_LINES` in `config.h`.
- **Disarm:** hold the hidden button 2 seconds.

## Retraining

Needs Python with `torch`, `sentencepiece`, `numpy`, and a copy of
[llama2.c](https://github.com/karpathy/llama2.c) (set `LLAMA2C=/path`).

```
python scripts/clean_corpus.py <folder of Gutenberg books>
python scripts/prophecies.py
python scripts/train.py tok
python scripts/train.py data
python scripts/train.py stage1 3000
python scripts/train.py stage2 600
python scripts/export.py out/stage2.pt firmware/data/model.bin
cp out/tok1024.bin firmware/data/tokenizer.bin
```

About 30 minutes on a 4-core laptop CPU, no GPU.

Not in this repo (you only need them to retrain, not to build or flash):

- **The gothic training text** (`data/prose.txt`, 8.2 MB after cleaning).
  Rebuild it by cloning the public-domain books listed below from GITenberg
  (Project Gutenberg mirrors on GitHub) into one folder and running
  `clean_corpus.py` on it.
- **The PyTorch checkpoint** (`out/stage2_final.pt`, 7 MB), left out by
  `.gitignore`. The finished int8 model the firmware uses is
  `firmware/data/model.bin`; the tokenizer is `firmware/data/tokenizer.bin`
  (also `out/tok1024.model` for training).

Training text: public-domain works published before 1929 (Poe, Le Fanu,
Blackwood, M. R. James, Machen, Chambers, Bierce, Stoker, Shelley, early
Lovecraft, Dickens, the King James Revelation, Isaiah and Ecclesiastes, the
FitzGerald Rubaiyat and several 1918-1921 ghost anthologies), via Project
Gutenberg. Inference code adapted from llama2.c by Andrej Karpathy (MIT).
