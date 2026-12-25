/**
 * Engine RPM via PC817 isolation (non-blocking).
 *
 * M178 pin 16 → PC817 IN1; pin 1 → GND_in.
 * PC817 OUT → PIN_RPM (INPUT_PULLUP); GND_out → board GND.
 */
#pragma once

#include <Arduino.h>

#include "pins.h"

#define RPM_PIN PIN_RPM

const float RPM_PULSES_PER_REV = 1.0f;
const float RPM_FILTER_ALPHA = 0.35f;
const float RPM_FILTER_ALPHA_DOWN = 0.65f;
const uint32_t RPM_SAMPLE_INTERVAL_MS = 100;
const uint32_t RPM_TIMEOUT_MS = 750;
const uint32_t RPM_MIN_PULSE_US = 1000;

void setupRPM();
void updateRPM();

float getRPM();
float getRawRPM();
float getRPMFrequency();
uint32_t getRPMPulseCount();
uint32_t getRPMTotalPulses();
uint32_t getRPMLastPulseAgeMs();
