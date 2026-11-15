/**
 * Production rider UI for GC9B72 360×360 (LovyanGFX).
 */
#pragma once

#include "lgfx_enduro.h"

void uiBegin(Tft &tft);
void uiReload();
void uiBootAnim(Tft &tft, uint8_t blkPin);
void uiDrawChrome();
/** Returns true if the arc still needs more frames to catch target RPM. */
bool uiUpdate(int speedKmh, int rpm, int gear, bool hb, bool force);
