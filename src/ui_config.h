/**
 * Enduro UI config — defaults match Enduro Studio (tools/).
 * Runtime fields live in g_ui (Serial / Web Serial can update).
 * Version: v22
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
 * 4 FreeSans12 · 5 FreeSansBold12 · 6 FreeSans18 · 7 FreeSansBold18
 * 8 Roboto Bold (VLW smooth, default) · 9 Roboto Medium (VLW)
 * 10 Exo 2 Bold (VLW) · 11 Chakra Petch Bold (VLW)
 * 12 Orbitron Bold (VLW) · 13 DIN / Bahnschrift Bold (VLW)
 * 14 Russo One (VLW) · 15 Montserrat Bold (VLW)
 */
static constexpr uint8_t UI_FONT_MAX_ID = 15;

/* ---- Widget modes (bottom / custom info slot on main screen) ---- */
enum WidgetMode : uint8_t {
  WIDGET_HOURS = 0,
  WIDGET_TRIP_A = 1,
  WIDGET_TRIP_B = 2,
  WIDGET_ODO = 3,
  WIDGET_MAX_SPD = 4,
  WIDGET_RIDE_TIME = 5,
  WIDGET_SERVICE = 6,
  WIDGET_COUNT = 7,
};

/* ---- Visual UI Themes (Main + Trip + Diag) ---- */
enum ThemeId : uint8_t {
  THEME_CLASSIC = 0,
  THEME_APEX_HALO = 1,
  THEME_TACTICAL_PILL = 2,
  THEME_PIXEL_PODS = 3,
  THEME_RALLY_HORIZON = 4,
  THEME_NEON_SPLIT = 5,
  THEME_PIXEL_RETRO = 6,
  THEME_NOTHING_GLYPH = 7,
  THEME_NOTHING_MODULAR = 8,
  THEME_NOTHING_CHRONO = 9,
  THEME_NOTHING_CONTRAST = 10,
  THEME_NOTHING_DAYLIGHT = 11,
  THEME_NOTHING_MATRIX = 12,
  THEME_NOTHING_ORBIT = 13,
  THEME_NOTHING_DUAL = 14,
  THEME_COUNT = 15,
};

/* ---- v21: per-theme custom palette & card radius (themes 1..7) ---- */
struct ThemeOverride {
  uint16_t bg;
  uint16_t surface;
  uint16_t border;
  uint16_t ring;
  uint16_t track;
  uint16_t text;
  uint16_t dim;
  uint16_t accent;
  uint16_t ok;
  uint16_t warn;
  uint16_t err;
  uint16_t hb;
  uint8_t cardRadius; /* 0..24 px */
  uint8_t enabled;    /* 0 = built-in defaults, 1 = custom override */
  /* Per-element drag offsets (-120..120 px) & scale (0 or 50..160 %) */
  int8_t spdDx, spdDy;
  int8_t rpmDx, rpmDy;
  int8_t gearDx, gearDy;
  int8_t widDx, widDy;
  int8_t hbDx, hbDy;
  uint8_t spdPct, rpmPct, gearPct, widPct;
};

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
  uint8_t fontId; /* 0..11 — runtime face */
  float szSpeed;  /* setTextSize — fractional OK (e.g. 2.5) */
  float szRpm;
  float szGear;
  float szBoot;
  int rpmY;
  int gearY;
  float hbCenterDeg;
  float hbSweepDeg;
  int hbROut; /* outer radius — keeps concentric arc ("height") */
  int hbThickness;
  bool bootAnim;
  bool bootShowVer;
  uint16_t bootHoldMs;
  uint8_t bootStepMs;
  bool cutOffEn;    /* shift-light flash at rpmCutOff */
  int rpmCutOff;    /* RPM threshold, e.g. 8000 */
  uint8_t cutOffMs; /* half-period of red↔white blink */
  /* ---- speed arc (independent of RPM arc) ---- */
  bool showSpdArc;
  int spdMax; /* km/h scale max */
  int spdWarn;
  int spdRed;
  int spdDiv; /* km/h per section */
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
  /* ---- v18: hardware/calibration, XY positions, full RGB565 palette ---- */
  uint8_t rotation;       /* 0..3 (0°, 90°, 180°, 270°) */
  uint16_t wheelRadiusMm; /* 100..600 mm (default 347 -> ~2.180 m circ) */
  uint8_t spdPpr;         /* wheel pulses per revolution (1..64) */
  float rpmPpr;           /* engine pulses per revolution (0.25..8.0) */
  int spdX;
  int spdY;
  int rpmX;
  int gearX;
  uint16_t colBg;
  uint16_t colRing;
  uint16_t colTrack;
  uint16_t colOk;
  uint16_t colWarn;
  uint16_t colErr;
  uint16_t colText;
  uint16_t colDim;
  uint16_t colAccent;
  uint16_t colHb;
  /* ---- v19: backlight PWM, widget slot, service interval, boot logo, blackbox ---- */
  uint8_t brightDay;    /* 10..100 % */
  uint8_t brightNight;  /* 5..100 % */
  bool nightMode;       /* manual night mode */
  bool nightAutoHb;     /* auto dim when high beam is ON */
  bool showWidget;      /* bottom / custom telemetry widget on main screen */
  uint8_t widgetMode;   /* 0..6 (WidgetMode) */
  int widgetX;          /* 0..360 */
  int widgetY;          /* 0..360 */
  float szWidget;       /* 0.25..3.0 */
  uint16_t serviceIntHr;/* maintenance interval in engine hours (1..500) */
  bool bootLogo;        /* show custom or built-in emblem during boot */
  bool logAuto;         /* auto-start blackbox telemetry logger on ride */
  uint8_t logHz;        /* 1..5 Hz blackbox sample rate */
  /* ---- v20: visual themes & smooth animations ---- */
  uint8_t themeId;      /* 0..7 (ThemeId) */
  bool smoothAnim;      /* EMA arc smoothing + gear shift pop animations */
  /* ---- v21: full per-theme editor overrides (themes 1..7) ---- */
  ThemeOverride themeCustom[THEME_COUNT - 1];
  /* ---- v22: custom text format templates (empty = theme default) ---- */
  char fmtRpm[20];
  char fmtSpd[20];
  char fmtGear[16];
  char fmtWid[20];
  /* ---- v23: optional card header captions (GEAR / HOURS) ---- */
  bool showGearLbl;
  bool showWidLbl;
};

struct StatsView;

extern UiCfg g_ui;

void uiCfgReset();
/** Clamp loaded/runtime fields to safe bounds (no div0 / huge sprites). */
void uiCfgSanitize(UiCfg &c);
/** Expand template tokens like ${value_1}, ${rpm}, ${rpm_k}, ${spd}, ${gear}, ${hrs}, ${odo}, ${tripA}, ${tripB}, ${maxSpd}, ${svc}, ${wid}. */
void uiFormatTemplate(const char *tmpl, const char *primary, int rpm, int speed,
                      int gear, const StatsView *stats, const char *widVal,
                      char *out, size_t cap);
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

/* ---- v18: hardware/calibration, XY positions, RGB565 palette ---- */
#define UI_ROTATION (g_ui.rotation)
#define UI_WHEEL_RADIUS_MM (g_ui.wheelRadiusMm)
#define UI_SPD_PPR (g_ui.spdPpr)
#define UI_RPM_PPR (g_ui.rpmPpr)
#define UI_SPD_X (g_ui.spdX)
#define UI_SPD_Y (g_ui.spdY)
#define UI_RPM_X (g_ui.rpmX)
#define UI_GEAR_X (g_ui.gearX)

#define COL_BG (g_ui.colBg)
#define COL_RING (g_ui.colRing)
#define COL_TRACK (g_ui.colTrack)
#define COL_OK (g_ui.colOk)
#define COL_WARN (g_ui.colWarn)
#define COL_ERR (g_ui.colErr)
#define COL_TEXT (g_ui.colText)
#define COL_DIM (g_ui.colDim)
#define COL_ACCENT (g_ui.colAccent)
#define COL_HB (g_ui.colHb)

/* ---- v19: widget & boot ---- */
#define UI_SHOW_WIDGET (g_ui.showWidget)
#define UI_WIDGET_MODE (g_ui.widgetMode)
#define UI_WIDGET_X (g_ui.widgetX)
#define UI_WIDGET_Y (g_ui.widgetY)
#define UI_FONT_SIZE_WIDGET (g_ui.szWidget)
#define UI_BOOT_LOGO (g_ui.bootLogo)

/* ---- v20: themes & smooth animations ---- */
#define UI_THEME_ID (g_ui.themeId)
#define UI_SMOOTH_ANIM (g_ui.smoothAnim)
