/**
 * Gauge arcs — LovyanGFX fillArc, incremental updates.
 * RPM and speed share the same wedge engine via ArcSpec.
 */
#pragma once

#include "lgfx_enduro.h"
#include <Arduino.h>

#include "ui_config.h"

struct ArcSpec {
  int valueMax;
  int valueWarn;
  int valueRed;
  int valueDiv;
  int rOut;
  int thickness;
  float startDeg;
  float sweepDeg;
  float gapDeg;
  float drawStepDeg;
  bool showTicks;
  bool reverse;       /* fill from far end of arc */
  bool symmetric;     /* fill from center both ways */
  bool mono;          /* single fill color */
  uint16_t monoColor; /* used when mono */
};

ArcSpec arcSpecRpm();
ArcSpec arcSpecSpeed();

int arcDivOf(const ArcSpec &s);
uint8_t arcKCountOf(const ArcSpec &s);
float arcStepDegOf(const ArcSpec &s);
float arcGapSweepOf(const ArcSpec &s);
float arcSectionSweepOf(const ArcSpec &s);
uint16_t arcSectionStepsOf(const ArcSpec &s);
uint16_t arcWedgeCountOf(const ArcSpec &s);
uint16_t arcWedgesForValue(const ArcSpec &s, int value);
uint16_t arcColorForValue(const ArcSpec &s, int value);

void arcPolar(int r, float deg, int16_t &x, int16_t &y);
void arcFillSpanAt(Tft &tft, int rOut, int rIn, float degStart, float degEnd,
                   uint16_t color);

void arcClearGapsOf(Tft &tft, const ArcSpec &s);
void arcDrawSectionTicksOf(Tft &tft, const ArcSpec &s);
void arcDrawGaugeOf(Tft &tft, const ArcSpec &s, int value);
void arcDrawCutoffOf(Tft &tft, const ArcSpec &s, int value, bool bright);
uint16_t arcUpdateWedgesOf(Tft &tft, const ArcSpec &s, uint16_t fromW,
                           uint16_t toW, uint16_t maxWedges);

/* ---- RPM wrappers (boot / legacy) ---- */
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
void arcFillSpan(Tft &tft, float degStart, float degEnd, uint16_t color);
void arcClearGaps(Tft &tft);
void arcDrawSectionTicks(Tft &tft);
void arcDrawGauge(Tft &tft, int rpm);
void arcDrawCutoff(Tft &tft, int rpm, bool bright);
uint16_t arcUpdateWedges(Tft &tft, uint16_t fromW, uint16_t toW,
                         uint16_t maxWedges);
