/**
 * Wheel speed via PC817 channel 2 (non-blocking).
 *
 * M178 pin 9 (ASSUMED) → PC817 IN2; pin 1 → GND_in.
 * PC817 OUT → PIN_SPEED (INPUT_PULLUP).
 */
#pragma once

#include <Arduino.h>

#include "pins.h"

#define SPEED_PIN PIN_SPEED

const float WHEEL_CIRCUMFERENCE_M = 2.178f;
const float SPEED_PULSES_PER_WHEEL_REV = 1.0f;

const float SPEED_FILTER_ALPHA = 0.25f;
const uint32_t SPEED_SAMPLE_INTERVAL_MS = 500;
const uint32_t SPEED_TIMEOUT_MS = 1500;
const uint32_t SPEED_MIN_PULSE_US = 500;

void setupSpeed();
void updateSpeed();

float getSpeedKmh();
float getRawSpeedKmh();
float getSpeedFrequency();
uint32_t getSpeedPulseCount();
uint32_t getSpeedTotalPulses();
uint32_t getSpeedLastPulseAgeMs();
