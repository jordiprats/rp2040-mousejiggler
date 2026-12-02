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

// Startup scramble — visible mouse movement to confirm device is working
static void doStartupScramble() {
  // Random delay 1–6 seconds before starting
  delay(1000 + (rng() % 5000));

  // Fast erratic shakes in random directions — wide enough for macOS enhancer
  for (unsigned i = 0; i < 10; i++) {
    int8_t dx = (int8_t)((rng() % 201) - 100);  // -100 to +100 px
    int8_t dy = (int8_t)((rng() % 201) - 100);
    if (dx == 0 && dy == 0) dx = 50;
    Mouse.move(dx, dy);
    delay(20 + (rng() % 40));  // 20–60 ms — fast
  }

  // Brief pause
  delay(200 + (rng() % 500));

  // Smaller corrections
  for (unsigned i = 0; i < 6; i++) {
    int8_t dx = (int8_t)((rng() % 81) - 40);
    int8_t dy = (int8_t)((rng() % 81) - 40);
    if (dx == 0 && dy == 0) dx = 20;
    Mouse.move(dx, dy);
    delay(40 + (rng() % 80));
  }

  // Settling movements
  delay(300 + (rng() % 400));
  for (unsigned i = 0; i < 4; i++) {
    Mouse.move((int8_t)((rng() % 31) - 15), (int8_t)((rng() % 31) - 15));
    delay(80 + (rng() % 120));
  }
}

void setup() {
  // Turn off watchdog that Earle Philhower core enables by default
  if (watchdog_hw) watchdog_hw->ctrl = 0x0;

  // Override USB descriptors at runtime (local config or defaults)
  USB.setVIDPID(USB_VID, USB_PID);
  USB.setManufacturer(USB_MANUFACTURER);
  USB.setProduct(USB_PRODUCT);

  // Stealth mode: mouse only (serial/MIDI disabled in platformio.ini)
  Mouse.begin();

  seedRng();

  // Startup scramble — visible confirmation
  doStartupScramble();
}

void loop() {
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
