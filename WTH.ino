#include <Adafruit_NeoPixel.h>

// ---------------- Food Buttons ----------------
#define BTN_KUIH    19
#define BTN_THOSAI  3
#define BTN_MEE     5
#define BTN_GEM     7
#define BTN_ICE     8

// ---------------- Control Button ----------------
#define BTN_START   1   // one button used for both Start + Stop

// ---------------- Food LED Strips ----------------
#define LED_KUIH    18
#define LED_THOSAI  2
#define LED_MEE     4
#define LED_GEM     6
#define LED_ICE     10

#define NUM_LEDS    30   // LEDs per strip

// ---------------- Buzzer -----------
#define BUZZER_PIN  0   // connect HW-508 -----"S" pin here

// Enum for foods
enum Food : uint8_t {
  KUIH = 0,
  THOSAI,
  MEE,
  GEM,
  ICE,
  FOOD_COUNT
};

// Button pins
const uint8_t BUTTONS[FOOD_COUNT] = {
  BTN_KUIH, BTN_THOSAI, BTN_MEE, BTN_GEM, BTN_ICE
};

// LED strips (one per food)
Adafruit_NeoPixel strips[FOOD_COUNT] = {
  Adafruit_NeoPixel(NUM_LEDS, LED_KUIH,   NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(NUM_LEDS, LED_THOSAI, NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(NUM_LEDS, LED_MEE,    NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(NUM_LEDS, LED_GEM,    NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(NUM_LEDS, LED_ICE,    NEO_GRB + NEO_KHZ800)
};

// Colors
uint32_t C_OFF   = 0;
uint32_t C_WHITE = 0xFFFFFF;
uint32_t C_GREEN = 0x00FF00;
uint32_t C_RED   = 0xFF0000;

// Timings
const uint16_t SHOW_MS = 600;
const uint16_t GAP_MS  = 250;
const uint16_t HIT_MS  = 250;
const uint16_t MISS_MS = 500;

// High score tracker
int highScore = 0;

// ---------------- LED Helpers ----------------
void setStrip(Food f, uint32_t color) {
  for (int i = 0; i < NUM_LEDS; i++) {
    strips[f].setPixelColor(i, color);
  }
  strips[f].show();
}

void allOff() {
  for (int f = 0; f < FOOD_COUNT; f++) setStrip((Food)f, C_OFF);
}

void flash(Food f, uint32_t color, uint16_t ms) {
  setStrip(f, color);
  delay(ms);
  setStrip(f, C_OFF);
}

// ---------------- Sound Helpers ----------------
void beep(int freq, int dur) {
  tone(BUZZER_PIN, freq, dur);
  delay(dur + 20);
  noTone(BUZZER_PIN);
}

void victoryMelody() {
  int melody[] = { 1000, 1200, 1400, 1600 };
  for (int i = 0; i < 4; i++) {
    beep(melody[i], 150);
  }
}

// ---------------- Game Feedback ----------------
void rainbowCelebrate(uint16_t cycles=100, uint8_t wait=10) {
  victoryMelody();
  for (uint16_t j=0; j<cycles; j++) {
    for (int f=0; f<FOOD_COUNT; f++) {
      for (int i=0; i<NUM_LEDS; i++) {
        uint8_t WheelPos = ((i * 256 / NUM_LEDS) + j) & 255;
        WheelPos = 255 - WheelPos;
        uint32_t col;
        if (WheelPos < 85) {
          col = strips[f].Color(255 - WheelPos * 3, 0, WheelPos * 3);
        } else if (WheelPos < 170) {
          WheelPos -= 85;
          col = strips[f].Color(0, WheelPos * 3, 255 - WheelPos * 3);
        } else {
          WheelPos -= 170;
          col = strips[f].Color(WheelPos * 3, 255 - WheelPos * 3, 0);
        }
        strips[f].setPixelColor(i, col);
      }
      strips[f].show();
    }
    delay(wait);
    if (digitalRead(BTN_START) == LOW) return; // allow stop mid-celebration
  }
  allOff();
}

// ---------------- Button Helpers ----------------
Food waitForPress() {
  while (true) {
    if (digitalRead(BTN_START) == LOW) {
      unsigned long pressStart = millis();
      while (digitalRead(BTN_START) == LOW) delay(5);
      unsigned long pressDuration = millis() - pressStart;
      if (pressDuration > 1000) return FOOD_COUNT; // treat as STOP
    }
    for (int f=0; f<FOOD_COUNT; f++) {
      if (digitalRead(BUTTONS[f]) == LOW) {
        while (digitalRead(BUTTONS[f]) == LOW) delay(5); // debounce
        return (Food)f;
      }
    }
    delay(1);
  }
}

// ---------------- Game Logic ----------------
void showSequence(Food* seq, uint8_t len) {
  for (int i=0; i<len; i++) {
    setStrip(seq[i], C_WHITE);
    delay(SHOW_MS);
    setStrip(seq[i], C_OFF);
    delay(GAP_MS);
    if (digitalRead(BTN_START) == LOW) {
      unsigned long pressStart = millis();
      while (digitalRead(BTN_START) == LOW) delay(5);
      if (millis() - pressStart > 1000) return; // allow stop mid-sequence
    }
  }
}

bool inputPhase(Food* seq, uint8_t len) {
  for (int i=0; i<len; i++) {
    Food pressed = waitForPress();
    if (pressed == FOOD_COUNT) return false; // stop requested
    if (pressed == seq[i]) {
      flash(pressed, C_GREEN, HIT_MS);
      beep(1500, 150); // correct sound
    } else {
      flash(pressed, C_RED, MISS_MS);
      beep(400, 400); // wrong sound
      for (int f=0; f<FOOD_COUNT; f++) setStrip((Food)f, C_RED);
      delay(800);
      allOff();
      return false;
    }
  }
  return true;
}

bool playRound(Food* seq, uint8_t len) {
  allOff();
  showSequence(seq, len);
  allOff();

  if (inputPhase(seq, len)) {
    rainbowCelebrate();
    return true;
  } else {
    return false;
  }
}

void generateRandomSequence(Food* seq, uint8_t len) {
  for (uint8_t i = 0; i < len; i++) {
    seq[i] = (Food) random(0, FOOD_COUNT);
  }
}

// ---------------- Start/Stop Button ----------------
bool waitForStartOrStop(bool &stopRequested) {
  while (true) {
    if (digitalRead(BTN_START) == LOW) {
      unsigned long pressStart = millis();
      while (digitalRead(BTN_START) == LOW) delay(5); // wait for release
      unsigned long pressDuration = millis() - pressStart;

      if (pressDuration > 1000) { // long press = STOP
        stopRequested = true;
        return true;
      } else { // short press = START
        stopRequested = false;
        return true;
      }
    }
    delay(10);
  }
}

// ---------------- Setup & Loop ----------------
void setup() {
  Serial.begin(115200);

  for (int f=0; f<FOOD_COUNT; f++) {
    pinMode(BUTTONS[f], INPUT_PULLUP);
  }
  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  for (int f=0; f<FOOD_COUNT; f++) {
    strips[f].begin();
    strips[f].show();
  }
  allOff();

  randomSeed(analogRead(A0));

  Serial.println("Memory game ready! Short press = START, Long press = STOP.");
}

void loop() {
  bool stopRequested = false;
  Serial.println("Press button to START (short) or STOP (long).");

  waitForStartOrStop(stopRequested);

  if (stopRequested) {
    allOff();
    Serial.println("Game stopped.");
    beep(300, 300); // stop sound
    delay(500);
    return;
  }

  Serial.println("Game started!");
  beep(1000, 200); // start sound
  delay(1000);  // wait 1 second before Round 1 begins

  int lastRound = 0;

  for (uint8_t round = 1; round <= 20; round++) {
    Food sequence[20];
    generateRandomSequence(sequence, round);

    Serial.print("Round ");
    Serial.println(round);

    bool success = playRound(sequence, round);
    if (!success) {
      lastRound = round - 1;
      break;
    }

    lastRound = round;
    delay(1000);
  }

  Serial.println("Game finished!");

  if (lastRound > highScore) {
    highScore = lastRound;
    Serial.print("🎉 New High Score: ");
    Serial.println(highScore);
    beep(2000, 300); // high score sound
  } else {
    Serial.print("High Score remains: ");
    Serial.println(highScore);
  }
}
