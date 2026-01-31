#include <Adafruit_NeoPixel.h>
#include <SoftwareSerial.h>

// ===================== PIN CONFIG =====================
#define LED_PIN     6
#define LED_COUNT   9        // 9 LEDs = full clip

const int BTN_FIRE   = 2;
const int BTN_RELOAD = 3;

// DFPlayer
SoftwareSerial dfSerial(10, 11);
const uint8_t DF_VOLUME = 25;

// WS2812
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// Button edge tracking
bool lastFireState   = HIGH;
bool lastReloadState = HIGH;

// ===================== 7-SEG AMMO (COMMON CATHODE) =====================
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

// Digit patterns 0–9 (bit0=a ... bit6=g)
const byte digitPatterns[10] = {
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111  // 9
};

int ammoCount = 9;

// ===================== DFPLAYER =====================
void dfSend(uint8_t cmd, uint16_t param) {
  uint8_t p[10];
  p[0]=0x7E; p[1]=0xFF; p[2]=0x06;
  p[3]=cmd;  p[4]=0x00;
  p[5]=(param>>8)&0xFF;
  p[6]=param&0xFF;

  uint16_t sum = p[1]+p[2]+p[3]+p[4]+p[5]+p[6];
  uint16_t chk = 0xFFFF - sum + 1;

  p[7]=(chk>>8)&0xFF;
  p[8]=chk&0xFF;
  p[9]=0xEF;

  for(int i=0;i<10;i++) dfSerial.write(p[i]);
}

void playMp3(uint16_t num) {
  dfSend(0x12, num);
}

// ===================== LED AMMO DISPLAY =====================
void updateAmmoLEDs() {
  strip.clear();

  uint32_t purple = strip.Color(180, 0, 255);

  for (int i = 0; i < ammoCount; i++) {
    strip.setPixelColor(i, purple);
  }

  strip.show();
}

// ===================== 7-SEG =====================
void showAmmoDigit(int n) {
  byte pattern = digitPatterns[n];

  for (int i = 0; i < 7; i++) {
    bool on = (pattern >> i) & 0x01;
    digitalWrite(segmentPins[i], on ? HIGH : LOW);
  }
}

// ===================== SETUP =====================
void setup() {
  pinMode(BTN_FIRE,   INPUT_PULLUP);
  pinMode(BTN_RELOAD, INPUT_PULLUP);

  for (int i = 0; i < 7; i++) {
    pinMode(segmentPins[i], OUTPUT);
    digitalWrite(segmentPins[i], LOW);
  }

  strip.begin();
  strip.setBrightness(255);
  strip.show();

  dfSerial.begin(9600);
  delay(1500);
  dfSend(0x06, DF_VOLUME);

  ammoCount = 9;
  showAmmoDigit(ammoCount);
  updateAmmoLEDs();
}

// ===================== LOOP =====================
void loop() {
  bool fireState   = digitalRead(BTN_FIRE);
  bool reloadState = digitalRead(BTN_RELOAD);

  // FIRE (edge detect)
  if (lastFireState == HIGH && fireState == LOW) {
    if (ammoCount > 0) {
      playMp3(1);        // fire sound
      ammoCount--;
      showAmmoDigit(ammoCount);
      updateAmmoLEDs();
    } else {
      // optional empty click
      // playMp3(3);
    }
  }

  // RELOAD (edge detect)
  if (lastReloadState == HIGH && reloadState == LOW) {
    playMp3(2);          // reload sound
    ammoCount = 9;
    showAmmoDigit(ammoCount);
    updateAmmoLEDs();
  }

  lastFireState   = fireState;
  lastReloadState = reloadState;

  delay(5);
}
