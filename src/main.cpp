// Local override is handled inside config.h (includes config.local.h if present)
#include <Arduino.h>
#include <Mouse.h>
#include <USB.h>
#include "config.h"

// --- Timing / randomness (same pattern as esp32-bl-mousejiggler) ---

// Movement sequence: box + diagonal patterns, all 1px steps
static const int8_t kSequence[][2] = {
  // Box 1
  { 1, 0}, {-1, 0}, { 0, 1}, { 0,-1},
  // Diagonal 1
  { 1, 1}, {-1,-1},
  // Box 2
  { 1, 0}, {-1, 0}, { 0, 1}, { 0,-1},
  // Diagonal 2
  { 1,-1}, {-1, 1},
  // Box 3
  { 1, 0}, {-1, 0}, { 0, 1}, { 0,-1},
};
static constexpr unsigned int MOVES_PER_SUPER_CYCLE = 16;

// Timing constants (same as esp32 config)
static constexpr unsigned long MOVE_DELAY_MAX     = 10000UL;  // 0–10 s jitter
static constexpr unsigned long IDLE_PAUSE_MIN     = 3000UL;   // 3 s
static constexpr unsigned long IDLE_PAUSE_MAX     = 15000UL;  // 15 s
static constexpr unsigned int  IDLE_PAUSE_PCT     = 3;        // ~3 % per move

static unsigned int  moveIdx = 0;

static void seedRng() {
  // Seed Arduino's random() with a rough entropy source
  randomSeed(millis());
  // Stir in a few more reads to improve entropy
  for (int i = 0; i < 10; i++) {
    randomSeed(millis() ^ (micros() << 8));
    delay(1);
  }
}

static unsigned long rng() {
  return random(0x7FFFFFFF);
}

// --- Escape hatch: jumper GP0 to GND while plugging in = normal dev mode ---
// Without jumper: stealth mouse jiggler only.

void setup() {
  // Turn off watchdog that Earle Philhower core enables by default
  if (watchdog_hw) watchdog_hw->ctrl = 0x0;

  // Override USB descriptors at runtime (local config or defaults)
  USB.setVIDPID(USB_VID, USB_PID);
  USB.setManufacturer(USB_MANUFACTURER);
  USB.setProduct(USB_PRODUCT);

  // GP0 as mode select: pulled high, jumper to GND = dev mode
  pinMode(0, INPUT_PULLUP);
  bool devMode = (digitalRead(0) == LOW);

  if (devMode) {
    // Dev mode: let USB enumerate normally (serial + drive visible)
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);
  } else {
    // Stealth mode: mouse only (serial/MIDI disabled in platformio.ini)
    Mouse.begin();
  }

  seedRng();
}

void loop() {
  // If dev mode, just blink and do nothing
  if (digitalRead(0) == LOW) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(500);
    return;
  }

  // --- Stealth jiggle (same randomness as esp32-bl-mousejiggler) ---

  // Pick next move from the sequence
  int8_t dx = kSequence[moveIdx][0];
  int8_t dy = kSequence[moveIdx][1];
  moveIdx = (moveIdx + 1) % MOVES_PER_SUPER_CYCLE;

  // Move mouse
  Mouse.move(dx, dy);

  // Random delay between moves (0–10 s jitter)
  delay(rng() % MOVE_DELAY_MAX);

  // Maybe an idle pause (3% chance per move, 3–15 s)
  if ((rng() % 100) < IDLE_PAUSE_PCT) {
    unsigned long pauseEnd = millis() + IDLE_PAUSE_MIN + (rng() % (IDLE_PAUSE_MAX - IDLE_PAUSE_MIN + 1));
    while (millis() < pauseEnd) {
      // Send keepalive no-ops (move 0,0) to reset HID idle timer
      Mouse.move(0, 0);
      delay(2000);
    }
  }
}
