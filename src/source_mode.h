/**
 * Auto source: bike harness → production signals; USB bench → DEMO.
 *
 * Bike = any gear/N line LOW (GP2…GP8, shared GND with M178).
 * USB  = CDC connected (RP2040 TinyUSB) or VBUS heuristic.
 */
#pragma once

#include <Arduino.h>

#include "gear_inputs.h"
#include "high_beam.h"

inline bool isUsbConnected() {
#if defined(ARDUINO_ARCH_RP2040)
  /* Powered from USB-C → treat as bench; bike line wins in applyAuto. */
  return true;
#elif defined(USBSTA)
  return (USBSTA & (1 << VBUS)) != 0;
#else
  return true;
#endif
}

inline bool isBikeConnected() {
  for (uint8_t i = 0; i < 7; i++) {
    if (digitalRead(GEAR_PINS[i]) == LOW) {
      return true;
    }
  }
  return false;
}

inline bool isBikeSignalLineActive() {
  return isBikeConnected() || (digitalRead(HIGH_BEAM_PIN) == LOW);
}
