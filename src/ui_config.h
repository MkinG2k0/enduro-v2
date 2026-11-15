/**
 * Enduro UI config — defaults match tools/ui-constructor.html.
 * Runtime fields live in g_ui (Serial / Web Serial can update).
 * GENERATED_BY: ui-constructor
 * GENERATED_AT: manual-baseline
 */
#pragma once

#include <Arduino.h>

/* ---- canvas (fixed) — GC9B72 360×360 ---- */
static constexpr int UI_CX = 180;
static constexpr int UI_CY = 180;
static constexpr int UI_SIZE = 360;
static constexpr int UI_RING_R = 177;

/* ---- fontId in g_ui (runtime / constructor / EEPROM) ----
 * 0 Font0 · 1 TomThumb · 2 Mono12 · 3 MonoBold12
 * 4 FreeSans12 · 5 FreeSansBold12
 * 6 FreeSans18 · 7 FreeSansBold18 (default)
 */

/* ---- palette RGB565 (fixed) ---- */
static constexpr uint16_t COL_BG = 0x0000;
static constexpr uint16_t COL_RING = 0x4208;
static constexpr uint16_t COL_TRACK = 0x2104;
static constexpr uint16_t COL_OK = 0x07E0;
static constexpr uint16_t COL_WARN = 0xFFE0;
static constexpr uint16_t COL_ERR = 0xF800;
static constexpr uint16_t COL_TEXT = 0xFFFF;
static constexpr uint16_t COL_DIM = 0x7BEF;
static constexpr uint16_t COL_ACCENT = 0x07FF;
/* Soft ice-blue (#5C9BFF) — high beam without harsh pure blue */
static constexpr uint16_t COL_HB = 0x5CDF;

struct UiCfg {
  int rpmMax;
  int rpmWarn;
  int rpmRed;
  int rpmDiv; /* RPM per arc division (default 1000) */
  int rOut;
  int thickness;
  float startDeg;
  float sweepDeg;
  float gapDeg;
  float drawStepDeg;
  bool rev; /* fill from far end of RPM arc */
  bool sym; /* fill from center outward (both ways) */
  bool showOuterRing;
  bool showTicks;
  bool showArc;   /* RPM gauge wedges */
  bool showRpm;   /* RPM digits */
  bool showSpeed; /* speed digits */
  bool showGear;  /* gear / N */
  bool showHb;    /* high-beam arc */
  uint8_t fontId; /* see comment above — runtime face */
  float szSpeed; /* setTextSize — fractional OK (e.g. 2.5) */
  float szRpm;
  float szGear;
  float szBoot;
  int rpmY;
  int gearY;
  float hbCenterDeg;
  float hbSweepDeg;
  int hbROut; /* outer radius — keeps concentric arc (“height”) */
  int hbThickness;
  bool bootAnim;
  bool bootShowVer;
  uint16_t bootHoldMs;
  uint8_t bootStepMs;
  bool cutOffEn;     /* shift-light flash at rpmCutOff */
  int rpmCutOff;     /* RPM threshold, e.g. 8000 */
  uint8_t cutOffMs;  /* half-period of red↔white blink */
  /* ---- speed arc (independent of RPM arc) ---- */
  bool showSpdArc;
  int spdMax;        /* km/h scale max */
  int spdWarn;
  int spdRed;
  int spdDiv;        /* km/h per section */
  int spdROut;
  int spdThick;
  float spdStartDeg;
  float spdSweepDeg;
  float spdGapDeg;
  float spdStepDeg;
  bool spdRev; /* fill from far end of speed arc */
  bool spdSym; /* fill from center outward (both ways) */
  bool spdTicks;
  bool spdMono;      /* one fill color (ignore warn/red zones) */
  uint16_t spdColor; /* RGB565 when spdMono */
};

extern UiCfg g_ui;

void uiCfgReset();
/** Load from EEPROM; false → leave g_ui as defaults. */
bool uiCfgLoad();
/** Persist current g_ui to EEPROM. */
bool uiCfgSave();
/** Invalidate EEPROM blob so next boot uses defaults. */
void uiCfgErase();

/* Compat macros — existing UI code reads these. */
#define UI_RPM_MAX (g_ui.rpmMax)
#define UI_RPM_WARN (g_ui.rpmWarn)
#define UI_RPM_RED (g_ui.rpmRed)
#define UI_RPM_DIV (g_ui.rpmDiv)
#define ARC_R_OUT (g_ui.rOut)
#define ARC_THICKNESS (g_ui.thickness)
#define ARC_R_IN (g_ui.rOut - g_ui.thickness)
#define ARC_START_DEG (g_ui.startDeg)
#define ARC_SWEEP_DEG (g_ui.sweepDeg)
#define ARC_GAP_DEG (g_ui.gapDeg)
#define ARC_DRAW_STEP_DEG (g_ui.drawStepDeg)
#define ARC_REV (g_ui.rev)
#define ARC_SYM (g_ui.sym)
#define ARC_SHOW_OUTER_RING (g_ui.showOuterRing)
#define ARC_SHOW_TICKS (g_ui.showTicks)
#define UI_SHOW_ARC (g_ui.showArc)
#define UI_SHOW_RPM (g_ui.showRpm)
#define UI_SHOW_SPEED (g_ui.showSpeed)
#define UI_SHOW_GEAR (g_ui.showGear)
#define UI_SHOW_HB (g_ui.showHb)
#define UI_FONT_ID (g_ui.fontId)
#define UI_FONT_SIZE_SPEED (g_ui.szSpeed)
#define UI_FONT_SIZE_RPM (g_ui.szRpm)
#define UI_FONT_SIZE_GEAR (g_ui.szGear)
#define UI_FONT_SIZE_BOOT (g_ui.szBoot)
#define UI_RPM_Y (g_ui.rpmY)
#define UI_GEAR_Y (g_ui.gearY)
#define UI_HB_CENTER_DEG (g_ui.hbCenterDeg)
#define UI_HB_SWEEP_DEG (g_ui.hbSweepDeg)
#define UI_HB_R_OUT (g_ui.hbROut)
#define UI_HB_THICKNESS (g_ui.hbThickness)
#define UI_HB_R_IN (g_ui.hbROut - g_ui.hbThickness)
#define UI_BOOT_ANIM (g_ui.bootAnim)
#define UI_BOOT_SHOW_VER (g_ui.bootShowVer)
#define UI_BOOT_HOLD_MS (g_ui.bootHoldMs)
#define UI_BOOT_STEP_MS (g_ui.bootStepMs)
#define UI_CUTOFF_EN (g_ui.cutOffEn)
#define UI_RPM_CUTOFF (g_ui.rpmCutOff)
#define UI_CUTOFF_MS (g_ui.cutOffMs)
#define UI_SHOW_SPD_ARC (g_ui.showSpdArc)
#define SPD_ARC_MAX (g_ui.spdMax)
#define SPD_ARC_WARN (g_ui.spdWarn)
#define SPD_ARC_RED (g_ui.spdRed)
#define SPD_ARC_DIV (g_ui.spdDiv)
#define SPD_ARC_R_OUT (g_ui.spdROut)
#define SPD_ARC_THICKNESS (g_ui.spdThick)
#define SPD_ARC_R_IN (g_ui.spdROut - g_ui.spdThick)
#define SPD_ARC_START_DEG (g_ui.spdStartDeg)
#define SPD_ARC_SWEEP_DEG (g_ui.spdSweepDeg)
#define SPD_ARC_GAP_DEG (g_ui.spdGapDeg)
#define SPD_ARC_STEP_DEG (g_ui.spdStepDeg)
#define SPD_ARC_REV (g_ui.spdRev)
#define SPD_ARC_SYM (g_ui.spdSym)
#define SPD_ARC_SHOW_TICKS (g_ui.spdTicks)
#define SPD_ARC_MONO (g_ui.spdMono)
#define SPD_ARC_COLOR (g_ui.spdColor)
