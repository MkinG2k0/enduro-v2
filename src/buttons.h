/**
 * Two handlebar buttons on GP10 (BTN_NEXT) and GP11 (BTN_MODE).
 * Active LOW (switch → GND, internal pull-up).
 */
#pragma once

#include <Arduino.h>

enum BtnEvent : uint8_t {
  BTN_NONE = 0,
  BTN1_SHORT,
  BTN1_LONG,
  BTN2_SHORT,
  BTN2_LONG,
  BTN_BOTH_LONG,
};

void buttonsBegin();
BtnEvent buttonsPoll();
void buttonsInject(BtnEvent ev);
/** Bit0 = BTN1 (GP10), Bit1 = BTN2 (GP11). 1 = pressed. */
uint8_t buttonsReadMask();
