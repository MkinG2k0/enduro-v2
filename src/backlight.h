/**
 * PWM Backlight controller on GP18 with Day / Night modes and smooth fading.
 */
#pragma once

#include <Arduino.h>

void backlightBegin();
void backlightTick(bool highBeamOn);
void backlightSetNightOverride(bool night);
bool backlightIsNightActive();
uint8_t backlightCurrentPct();
void backlightForceOff();
