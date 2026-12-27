/**
 * Crisp vector / bitmap icons & default boot emblem for GC9B72 360×360.
 */
#pragma once

#include <Arduino.h>

#include "lgfx_enduro.h"

void uiDrawIconWrench(Tft &tft, int16_t cx, int16_t cy, uint16_t color,
                      uint16_t bg);
void uiDrawIconRec(Tft &tft, int16_t cx, int16_t cy, bool visible,
                   uint16_t color, uint16_t bg);
void uiDrawIconMoon(Tft &tft, int16_t cx, int16_t cy, bool visible,
                    uint16_t color, uint16_t bg);
void uiDrawIconHighBeam(Tft &tft, int16_t cx, int16_t cy, uint16_t color,
                        uint16_t bg);
void uiDrawDefaultBootLogo(Tft &tft, int16_t cx, int16_t cy, uint16_t colMain,
                           uint16_t colAccent, uint16_t bg);
