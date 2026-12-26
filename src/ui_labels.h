#pragma once

#include "lgfx_enduro.h"
#include <Arduino.h>

struct TextSlot {
  int16_t x;
  int16_t y;
  uint16_t w;
  uint16_t h;
  bool valid;
};

void uiLabelsReset();
void uiPaintSpeed(Tft &tft, int speedKmh);
void uiPaintRpmNum(Tft &tft, int rpm);
void uiPaintGear(Tft &tft, int gear);
void uiPaintHb(Tft &tft, bool hb);
bool uiGearOverlapsHb();
void uiPaintLabels(Tft &tft, int speedKmh, int rpmShown, int gear, bool hb);
