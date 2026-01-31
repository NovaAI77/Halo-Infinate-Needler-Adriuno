#include <Adafruit_NeoPixel.h>
#include <SoftwareSerial.h>

// ===================== PIN CONFIG =====================
#define LED_PIN     6           // WS2812 DATA
#define LED_COUNT   8           // Number of LEDs in strip

const int BTN_FIRE   = 2;       // Fire button (momentary to GND)
const int BTN_RELOAD = 3;       // Reload button (momentary to GND)
const int LED_DEBUG  = 13;      // Built-in LED for fire debug

// DFPlayer: D10 = RX (from DF TX), D11 = TX (to DF RX via 1k resistor)
SoftwareSerial dfSerial(10, 11);
const uint8_t DF_VOLUME = 25;   // DFPlayer volume (0–30)

// WS2812 strip
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// Button state tracking
bool lastFireState   = HIGH;
bool lastReloadState = HIGH;

// Surge animation (fire)
bool surgeActive = false;
int  surgeIndex  = 0;
unsigned long lastSurgeStepMs = 0;
const unsigned long SURGE_STEP_INTERVAL_MS = 50; // red surge speed

// ===================== 7-SEG AMMO (COMMON CATHODE) =====================
// Display: 5161AS, COMMON CATHODE
// Physical pinout (front view, digits facing you, pins down):
//   Top row (left -> right): 10=g, 9=f, 8=COM, 7=a, 6=b
//   Bot row (left -> right): 1=e, 2=d, 3=COM, 4=c, 5=DP (unused)
//
// Wiring (each segment through 220–330Ω resistor):
//   Segment a (top)         -> D4
//   Segment b (upper right) -> D5
//   Segment c (lower right) -> D7  (pin 4 on the display, second from right on bottom row)
//   Segment d (bottom)      -> D8
//   Segment e (lower left)  -> D9
//   Segment f (upper left)  -> D12
//   Segment g (middle)      -> A0
//   COM pins (3 & 8)        -> GND
//   DP (pin 5)              -> not connected

const int SEG_A = 4;
const int SEG_B = 5;
const int SEG_C = 7;
const int SEG_D = 8;
const int SEG_E = 9;
const int SEG_F = 12;
const int SEG_G = A0;

const int segmentPins[7] = {
  SEG_A, SEG_B, SEG_C, SEG_D, SEG_E, SEG_F, SEG_G
};

// Digit patterns for 0–9 (bit0=a ... bit6=g), 1 = segment ON (logical)
const byte digitPatterns[10] = {
  // gfedcba
  0b00111111, // 0: a b c d e f
  0b00000110, // 1: b c
  0b01011011, // 2: a b d e g
  0b01001111, // 3: a b c d g
  0b01100110, // 4: b c f g
  0b01101101, // 5: a c d f g
  0b01111101, // 6: a c d e f g
  0b00000111, // 7: a b c
  0b01111111, // 8: a b c d e f g
  0b01101111  // 9: a b c d f g
};

// Current ammo (0–9). Start full.
int ammoCount = 9;

// ===================== DFPLAYER HELPERS =====================
void dfSend(uint8_t cmd, uint16_t param) {
  uint8_t p[10];
  p[0] = 0x7E;
  p[1] = 0xFF;
  p[2] = 0x06;
  p[3] = cmd;
  p[4] = 0x00;
  p[5] = (param >> 8) & 0xFF;
  p[6] = param & 0xFF;

  uint16_t sum = p[1] + p[2] + p[3] + p[4] + p[5] + p[6];
  uint16_t chk = 0xFFFF - sum + 1;

  p[7] = (chk >> 8) & 0xFF;
  p[8] = chk & 0xFF;
  p[9] = 0xEF;

  for (int i = 0; i < 10; i++) {
    dfSerial.write(p[i]);
  }
}

// Play /MP3/000X.mp3
void playMp3(uint16_t num) {
  dfSend(0x12, num);
}

// ===================== LED HELPERS =====================
void clearStrip() {
  for (int i = 0; i < LED_COUNT; i++) {
    strip.setPixelColor(i, 0, 0, 0);
  }
  strip.show();
}

// One step of the surge animation (fire)
void surgeStep() {
  clearStrip();

  if (surgeIndex >= 0 && surgeIndex < LED_COUNT) {
    strip.setPixelColor(surgeIndex, strip.Color(255, 0, 0)); // red
  }
  strip.show();

  surgeIndex++;
  if (surgeIndex >= LED_COUNT) {
    surgeIndex = 0;
  }
}

// Reload glow: quick ramp to full blue, then stay on until fire
void reloadGlow() {
  clearStrip();

  for (int b = 0; b <= 255; b += 32) { // quick ramp: 0,32,...,255
    uint32_t col = strip.Color(0, 0, b); // blue
    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, col);
    }
    strip.show();
    delay(25);
  }

  // Leave strip fully lit blue at the end (reload visual)
  uint32_t fullBlue = strip.Color(0, 0, 255);
  for (int i = 0; i < LED_COUNT; i++) {
    strip.setPixelColor(i, fullBlue);
  }
  strip.show();
}

// ===================== AMMO DISPLAY (COMMON CATHODE) =====================
void showAmmoDigit(int n) {
  if (n < 0) n = 0;
  if (n > 9) n = 9;

  byte pattern = digitPatterns[n];

  // COMMON CATHODE:
  // ON  = HIGH
  // OFF = LOW
  for (int i = 0; i < 7; i++) {
    bool on = (pattern >> i) & 0x01; // bit i
    digitalWrite(segmentPins[i], on ? HIGH : LOW);
  }
}

// ===================== SETUP =====================
void setup() {
  pinMode(BTN_FIRE,   INPUT_PULLUP);
  pinMode(BTN_RELOAD, INPUT_PULLUP);
  pinMode(LED_DEBUG,  OUTPUT);

  // 7-seg pins (COMMON CATHODE)
  for (int i = 0; i < 7; i++) {
    pinMode(segmentPins[i], OUTPUT);
    digitalWrite(segmentPins[i], LOW); // OFF initially
  }
  showAmmoDigit(ammoCount); // show 9 on boot

  // NeoPixel strip
  strip.begin();
  strip.setBrightness(255);
  strip.show(); // all off

  // DFPlayer
  dfSerial.begin(9600);
  delay(1500);              // allow DFPlayer to boot
  dfSend(0x06, DF_VOLUME);  // set volume
}

// ===================== LOOP =====================
void loop() {
  bool fireState   = digitalRead(BTN_FIRE);    // HIGH = not pressed, LOW = pressed
  bool reloadState = digitalRead(BTN_RELOAD);  // HIGH = not pressed, LOW = pressed

  // Debug: mirror fire button on built-in LED
  digitalWrite(LED_DEBUG, (fireState == LOW) ? HIGH : LOW);

  unsigned long now = millis();

  // ------- FIRE BUTTON (D2): fire only if ammo > 0 --------
  // Edge: HIGH -> LOW (press)
  if (lastFireState == HIGH && fireState == LOW) {
    if (ammoCount > 0) {
      // Kill any reload glow and start surge
      surgeActive      = true;
      surgeIndex       = 0;
      lastSurgeStepMs  = now;

      clearStrip();      // clears any reload glow
      playMp3(1);        // fire sound  /MP3/0001.mp3

      // Decrement ammo and update display
      ammoCount--;
      showAmmoDigit(ammoCount);
    } else {
      // Optional: add an "empty" sound as 0003.mp3 if you want
      // playMp3(3);
    }
  }

  // Edge: LOW -> HIGH (release)
  if (lastFireState == LOW && fireState == HIGH) {
    surgeActive = false;
    clearStrip();      // lights off when you stop firing
  }

  // If surge is active and button still held, advance animation
  if (surgeActive && (fireState == LOW)) {
    if (now - lastSurgeStepMs >= SURGE_STEP_INTERVAL_MS) {
      lastSurgeStepMs = now;
      surgeStep();
    }
  }

  // Safety: if surgeActive but button not held, shut it down
  if (surgeActive && fireState == HIGH) {
    surgeActive = false;
    clearStrip();
  }

  // ------- RELOAD BUTTON (D3): refill ammo, quick blue fill, stays on --------
  // Edge: HIGH -> LOW (press)
  if (lastReloadState == HIGH && reloadState == LOW) {
    playMp3(2);          // reload sound /MP3/0002.mp3

    ammoCount = 9;       // refill
    showAmmoDigit(ammoCount);

    reloadGlow();        // quick ramp to full blue, stays on until next fire
  }

  lastFireState   = fireState;
  lastReloadState = reloadState;

  delay(5);
}
