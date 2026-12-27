/**
 * Auto source: bike harness → production signals; USB host → DEMO.
 *
 * Bike = any gear/N/HB line LOW (GP2…GP9, shared GND with M178) or RPM/SPD pulses.
 * USB  = TinyUSB host actually mounted (tud_mounted()), so bike +12V → LM2596 5V
 *        NEVER triggers DEMO mode on the motorcycle.
 */
#pragma once

#include <Arduino.h>

#if defined(ARDUINO_ARCH_RP2040)
extern "C" bool tud_mounted(void);
#endif

#include "gear_inputs.h"
#include "high_beam.h"

inline bool isUsbConnected() {
#if defined(ARDUINO_ARCH_RP2040)
  return tud_mounted();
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
