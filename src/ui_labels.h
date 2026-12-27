/**
 * Center text slots (speed, RPM digits, gear, widget) + high-beam arc.
 * Anti-aliased 16-bit sprites for smooth fonts (fontId >= 8), 1-bit sprites for bitmap fonts.
 */
#pragma once

#include <Arduino.h>

#include "lgfx_enduro.h"
#include "stats.h"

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
void uiPaintWidget(Tft &tft, uint8_t widgetMode, const StatsView &st);
void uiPaintStatusIcons(Tft &tft, bool svcDue, bool recActive, bool nightActive,
                        bool force);

/** True if the last drawn gear slot intersects the high-beam arc bounds. */
bool uiGearOverlapsHb();

void uiPaintLabels(Tft &tft, int speedKmh, int rpmShown, int gear, bool hb);
