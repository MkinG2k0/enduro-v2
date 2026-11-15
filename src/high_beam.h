/**
 * High beam via PC817 — M178 pin 4 is ~12–14 V.
 * PC817 OUT → PIN_HIGH_BEAM (INPUT_PULLUP). ON → opto pulls LOW.
 */
#pragma once

#include <Arduino.h>

#include "pins.h"

#define HIGH_BEAM_PIN PIN_HIGH_BEAM

static constexpr uint16_t HB_DEBOUNCE_MS = 40;

inline void setupHighBeam() {
  pinMode(HIGH_BEAM_PIN, INPUT_PULLUP);
}

inline bool isHighBeamOn() {
  static bool stable = false;
  static bool lastRaw = false;
  static uint32_t changedMs = 0;

  const bool raw = digitalRead(HIGH_BEAM_PIN) == LOW;
  const uint32_t now = millis();
  if (raw != lastRaw) {
    lastRaw = raw;
    changedMs = now;
  }
  if ((now - changedMs) >= HB_DEBOUNCE_MS) {
    stable = lastRaw;
  }
  return stable;
}
