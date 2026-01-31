# Laser Gun Project — Wiring Reference

## Board
- Arduino Uno or Nano (5V board)

## Overview
This project uses:
- 1× WS2812 (NeoPixel) LED strip (8 pixels used)
- 1× DFPlayer Mini MP3 module + speaker
- 1× 5161AS single 7-segment display (COMMON CATHODE) as ammo counter
- 2× momentary push buttons:
  - Fire
  - Reload

All grounds are common.

---

## Power

- External 5V supply recommended.
- Connect:

  - External 5V → Arduino **5V**
  - External 5V → WS2812 **+5V**
  - External 5V → DFPlayer **VCC**

  - External GND → Arduino **GND**
  - External GND → WS2812 **GND**
  - External GND → DFPlayer **GND**
  - External GND → Both 7-seg **COM** pins
  - External GND → Fire and Reload button **other leg**

> All grounds must be tied together.

---

## Buttons

### Fire Button
- One leg → Arduino **D2**
- Other leg → **GND**
- Configured as `INPUT_PULLUP` in code.

### Reload Button
- One leg → Arduino **D3**
- Other leg → **GND**
- Also `INPUT_PULLUP`.

---

## WS2812 (NeoPixel) LED Strip

- Use **DIN** end of the strip (arrow pointing away from Arduino).
- Connections:

  - Strip **+5V** → 5V
  - Strip **GND** → GND
  - Strip **DIN** → Arduino **D6** (through ~330 Ω resistor recommended)

- Optional but recommended: 1000 µF capacitor across 5V and GND near the strip.

---

## DFPlayer Mini

### Power
- DFPlayer **VCC** → 5V
- DFPlayer **GND** → GND

### Serial
- DFPlayer **TX** → Arduino **D10**  (SoftwareSerial RX)
- DFPlayer **RX** → Arduino **D11**  (SoftwareSerial TX) **through 1 kΩ resistor**

### Speaker
- Speaker **+** → DFPlayer **SPK+**
- Speaker **−** → DFPlayer **SPK−**

### SD Card Layout
- Format SD card as FAT32.
- Create folder: `/MP3/`
- Place sounds:

  - `/MP3/0001.mp3` → Fire sound
  - `/MP3/0002.mp3` → Reload sound
  - (Optional) `/MP3/0003.mp3` → Empty magazine click

---

## 5161AS 7-Segment Display (COMMON CATHODE)

### Orientation

- Look at the display **from the front**, digits facing you, pins pointing downward.
- The decimal point (DP) LED is at **bottom-right**.

### Pinout (Front View)

Top row (left → right):
- Pin 10 = **g** (middle segment)
- Pin  9 = **f** (upper left)
- Pin  8 = **COM** (common cathode)
- Pin  7 = **a** (top)
- Pin  6 = **b** (upper right)

Bottom row (left → right):
- Pin 1 = **e** (lower left)
- Pin 2 = **d** (bottom)
- Pin 3 = **COM** (common cathode)
- Pin 4 = **c** (lower right, **NOT** the corner pin)
- Pin 5 = **DP** (decimal point, unused)

### Connections

- Pin 8 (COM) → **GND**
- Pin 3 (COM) → **GND**
- Pin 5 (DP) → **no connection**

Each segment must have its own current-limiting resistor (220–330 Ω):

- Segment **a** (pin 7) → resistor → Arduino **D4**
- Segment **b** (pin 6) → resistor → Arduino **D5**
- Segment **c** (pin 4) → resistor → Arduino **D7**  (second from right on bottom row)
- Segment **d** (pin 2) → resistor → Arduino **D8**
- Segment **e** (pin 1) → resistor → Arduino **D9**
- Segment **f** (pin 9) → resistor → Arduino **D12**
- Segment **g** (pin 10) → resistor → Arduino **A0**

The code treats the display as **COMMON CATHODE**:
- Segment ON → Arduino pin **HIGH**
- Segment OFF → Arduino pin **LOW**

---

## Full Pin Summary

- **D2** → Fire button (to GND)
- **D3** → Reload button (to GND)
- **D4** → 7-seg segment **a**
- **D5** → 7-seg segment **b**
- **D6** → WS2812 DATA
- **D7** → 7-seg segment **c**
- **D8** → 7-seg segment **d**
- **D9** → 7-seg segment **e**
- **D10** → DFPlayer **TX**
- **D11** → DFPlayer **RX** (via 1 kΩ)
- **D12** → 7-seg segment **f**
- **A0** → 7-seg segment **g**
- **5V** → Arduino, WS2812, DFPlayer
- **GND** → Arduino, WS2812, DFPlayer, buttons, 7-seg COM pins

---

## Behavior Summary

- On power-up:
  - Ammo display shows **9**.
  - LED strip is off.
- **Fire button (D2)**:
  - If ammo > 0:
    - Plays `/MP3/0001.mp3`
    - Starts red “surge” animation along WS2812 strip **while held**
    - Decrements ammo count by 1 and updates 7-seg digit
  - When released:
    - Surge stops
    - Strip goes dark
- **Reload button (D3)**:
  - Plays `/MP3/0002.mp3`
  - Refills ammo to **9** and updates the 7-seg
  - Runs a quick blue ramp on the strip and leaves it fully blue until the next fire
