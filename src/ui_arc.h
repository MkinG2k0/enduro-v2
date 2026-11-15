/**
 * RPM arc — LovyanGFX fillArc, incremental updates.
 */
#pragma once

#include "lgfx_enduro.h"
#include <Arduino.h>

#include "ui_config.h"

int arcDivRpm();
uint8_t arcKCount();
float arcStepDeg();
uint16_t arcGapSteps();
uint16_t arcSectionSteps();
float arcGapSweep();
float arcSectionSweep();
uint16_t arcWedgeCount();
uint16_t arcWedgesForRpm(int rpm);
uint16_t arcColorForRpm(int rpm);

void arcPolar(int r, float deg, int16_t &x, int16_t &y);
void arcFillSpanAt(Tft &tft, int rOut, int rIn, float degStart, float degEnd,
                   uint16_t color);
void arcFillSpan(Tft &tft, float degStart, float degEnd, uint16_t color);
void arcClearGaps(Tft &tft);
void arcDrawSectionTicks(Tft &tft);
void arcDrawGauge(Tft &tft, int rpm);
void arcDrawCutoff(Tft &tft, int rpm, bool bright);
uint16_t arcUpdateWedges(Tft &tft, uint16_t fromW, uint16_t toW,
                         uint16_t maxWedges);
