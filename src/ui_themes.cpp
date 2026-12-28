#include "ui_themes.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "screen_capture.h"
#include "smooth_fonts.h"
#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_icons.h"

/* Compile-time RGB888 → RGB565 helper */
static constexpr uint16_t C565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((uint16_t)(r >> 3) << 11) | ((uint16_t)(g >> 2) << 5) |
                    (uint16_t)(b >> 3));
}

static constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;

uint16_t uiColorLerp565(uint16_t c0, uint16_t c1, uint8_t t) {
  const uint32_t r0 = (c0 >> 11) & 31u;
  const uint32_t g0 = (c0 >> 5) & 63u;
  const uint32_t b0 = c0 & 31u;
  const uint32_t r1 = (c1 >> 11) & 31u;
  const uint32_t g1 = (c1 >> 5) & 63u;
  const uint32_t b1 = c1 & 31u;
  const uint32_t inv = 255u - t;
  const uint32_t r = (r0 * inv + r1 * t + 127u) / 255u;
  const uint32_t g = (g0 * inv + g1 * t + 127u) / 255u;
  const uint32_t b = (b0 * inv + b1 * t + 127u) / 255u;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static uint16_t sampleGrad4(uint16_t c0, uint16_t c1, uint16_t c2, uint16_t c3,
                            float t) {
  if (t <= 0.0f) {
    return c0;
  }
  if (t >= 1.0f) {
    return c3;
  }
  if (t < 0.48f) {
    return uiColorLerp565(c0, c1, (uint8_t)(t / 0.48f * 255.0f));
  }
  if (t < 0.78f) {
    return uiColorLerp565(c1, c2, (uint8_t)((t - 0.48f) / 0.30f * 255.0f));
  }
  return uiColorLerp565(c2, c3, (uint8_t)((t - 0.78f) / 0.22f * 255.0f));
}

ThemeStyle uiThemeBaseStyle(uint8_t themeId) {
  switch (themeId) {
  case THEME_APEX_HALO:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(17, 21, 28),    /* surface */
        C565(22, 34, 32),    /* surfaceAlt */
        C565(38, 48, 62),    /* border */
        C565(30, 42, 54),    /* ring */
        C565(24, 28, 36),    /* track */
        C565(255, 255, 255), /* text */
        C565(132, 144, 166), /* dim */
        C565(56, 189, 248),  /* accent */
        C565(16, 224, 152),  /* ok */
        C565(251, 191, 36),  /* warn */
        C565(255, 59, 92),   /* err */
        C565(56, 189, 248),  /* hb */
        10, false, false, true, false};
  case THEME_TACTICAL_PILL:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(18, 21, 28),    /* surface */
        C565(24, 29, 40),    /* surfaceAlt */
        C565(42, 48, 64),    /* border */
        C565(44, 50, 68),    /* ring */
        C565(26, 23, 40),    /* track */
        C565(255, 255, 255), /* text */
        C565(123, 133, 153), /* dim */
        C565(56, 189, 248),  /* accent */
        C565(168, 85, 247),  /* ok */
        C565(245, 158, 11),  /* warn */
        C565(239, 68, 68),   /* err */
        C565(168, 85, 247),  /* hb */
        12, true, false, true, false};
  case THEME_PIXEL_PODS:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(15, 34, 24),    /* surface */
        C565(19, 42, 30),    /* surfaceAlt */
        C565(32, 74, 52),    /* border */
        C565(26, 56, 40),    /* ring */
        C565(22, 48, 34),    /* track */
        C565(224, 250, 170), /* text */
        C565(110, 178, 138), /* dim */
        C565(125, 211, 252), /* accent */
        C565(134, 239, 172), /* ok */
        C565(250, 204, 21),  /* warn */
        C565(255, 92, 92),   /* err */
        C565(134, 239, 172), /* hb */
        14, false, false, true, false};
  case THEME_RALLY_HORIZON:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(22, 22, 26),    /* surface */
        C565(34, 28, 22),    /* surfaceAlt */
        C565(64, 54, 46),    /* border */
        C565(58, 58, 66),    /* ring */
        C565(29, 31, 38),    /* track */
        C565(255, 255, 255), /* text */
        C565(142, 148, 162), /* dim */
        C565(255, 107, 0),   /* accent (KTM orange) */
        C565(255, 140, 24),  /* ok */
        C565(255, 184, 0),   /* warn */
        C565(255, 42, 42),   /* err */
        C565(255, 107, 0),   /* hb */
        8, false, false, false, true};
  case THEME_NEON_SPLIT:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(18, 20, 34),    /* surface */
        C565(26, 22, 44),    /* surfaceAlt */
        C565(56, 52, 92),    /* border */
        C565(46, 54, 84),    /* ring */
        C565(21, 25, 43),    /* track */
        C565(255, 255, 255), /* text */
        C565(148, 163, 184), /* dim */
        C565(34, 211, 238),  /* accent */
        C565(192, 132, 252), /* ok */
        C565(232, 121, 249), /* warn */
        C565(244, 63, 94),   /* err */
        C565(34, 211, 238),  /* hb */
        10, false, true, true, false};
  case THEME_PIXEL_RETRO:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(13, 31, 21),    /* surface */
        C565(19, 44, 29),    /* surfaceAlt */
        C565(34, 255, 102),  /* border */
        C565(22, 58, 36),    /* ring */
        C565(19, 38, 26),    /* track */
        C565(255, 255, 255), /* text */
        C565(112, 176, 136), /* dim */
        C565(0, 229, 255),   /* accent */
        C565(34, 255, 102),  /* ok */
        C565(255, 230, 0),   /* warn */
        C565(255, 42, 59),   /* err */
        C565(34, 255, 102),  /* hb */
        0, false, false, true, false};
  case THEME_NOTHING_GLYPH:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(20, 20, 20),    /* surface */
        C565(30, 30, 30),    /* surfaceAlt */
        C565(56, 56, 56),    /* border */
        C565(42, 42, 42),    /* ring */
        C565(34, 34, 34),    /* track */
        C565(255, 255, 255), /* text */
        C565(154, 154, 154), /* dim */
        C565(215, 25, 33),   /* accent (Nothing Red) */
        C565(255, 255, 255), /* ok */
        C565(255, 255, 255), /* warn */
        C565(215, 25, 33),   /* err */
        C565(215, 25, 33),   /* hb */
        12, false, false, true, false};
  case THEME_NOTHING_MODULAR:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(26, 26, 26),    /* surface (charcoal squircle/chip) */
        C565(38, 38, 38),    /* surfaceAlt */
        C565(46, 46, 46),    /* border */
        C565(36, 36, 36),    /* ring */
        C565(38, 38, 38),    /* track */
        C565(239, 239, 237), /* text (stark off-white) */
        C565(154, 154, 154), /* dim */
        C565(215, 25, 33),   /* accent (Nothing Red gear circle) */
        C565(239, 239, 237), /* ok */
        C565(239, 239, 237), /* warn */
        C565(215, 25, 33),   /* err */
        C565(215, 25, 33),   /* hb */
        22, false, false, true, false};
  case THEME_NOTHING_CHRONO:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(24, 24, 24),    /* surface */
        C565(36, 36, 36),    /* surfaceAlt */
        C565(48, 48, 48),    /* border */
        C565(239, 239, 237), /* ring */
        C565(42, 42, 42),    /* track */
        C565(239, 239, 237), /* text */
        C565(154, 154, 154), /* dim */
        C565(215, 25, 33),   /* accent (Nothing Red needle & gear) */
        C565(239, 239, 237), /* ok (white dial ticks) */
        C565(239, 239, 237), /* warn */
        C565(215, 25, 33),   /* err (redline ticks) */
        C565(215, 25, 33),   /* hb */
        20, false, false, true, false};
  case THEME_NOTHING_CONTRAST:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(22, 22, 22),    /* surface (for Trip/Diag cards) */
        C565(34, 34, 34),    /* surfaceAlt */
        C565(48, 48, 48),    /* border */
        C565(38, 38, 38),    /* ring */
        C565(36, 36, 36),    /* track */
        C565(240, 240, 238), /* text (white speed + inverted right card) */
        C565(154, 154, 154), /* dim */
        C565(215, 25, 33),   /* accent (Nothing Red left card) */
        C565(240, 240, 238), /* ok */
        C565(240, 240, 238), /* warn */
        C565(215, 25, 33),   /* err */
        C565(215, 25, 33),   /* hb */
        14, false, false, true, false};
  case THEME_NOTHING_DAYLIGHT:
    return ThemeStyle{
        C565(242, 242, 240), /* bg (inverted matte off-white dial!) */
        C565(226, 226, 222), /* surface (light cards for Trip/Diag) */
        C565(214, 214, 210), /* surfaceAlt */
        C565(198, 198, 192), /* border */
        C565(17, 17, 17),    /* ring (jet black pods) */
        C565(208, 208, 204), /* track */
        C565(17, 17, 17),    /* text (jet black digits) */
        C565(98, 98, 94),    /* dim */
        C565(215, 25, 33),   /* accent (Nothing Red pill & needle) */
        C565(17, 17, 17),    /* ok (jet black ticks) */
        C565(17, 17, 17),    /* warn */
        C565(215, 25, 33),   /* err (Nothing Red redline) */
        C565(215, 25, 33),   /* hb */
        20, false, false, true, false};
  case THEME_NOTHING_MATRIX:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(22, 22, 22),    /* surface (charcoal matrix/widget/hb pods) */
        C565(34, 34, 34),    /* surfaceAlt */
        C565(44, 44, 44),    /* border */
        C565(36, 36, 36),    /* ring */
        C565(42, 42, 42),    /* track */
        C565(240, 240, 238), /* text (stark white speed pill + Ndot) */
        C565(154, 154, 154), /* dim */
        C565(215, 25, 33),   /* accent (Nothing Red gear circle) */
        C565(240, 240, 238), /* ok */
        C565(240, 240, 238), /* warn */
        C565(215, 25, 33),   /* err */
        C565(215, 25, 33),   /* hb */
        24, false, false, true, false};
  case THEME_NOTHING_ORBIT:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(20, 20, 20),    /* surface */
        C565(30, 30, 30),    /* surfaceAlt */
        C565(44, 44, 44),    /* border */
        C565(34, 34, 34),    /* ring (base color of unlit gear circles) */
        C565(34, 34, 34),    /* track (unlit RPM ring dots) */
        C565(240, 240, 238), /* text (stark off-white Ndot speed & RPM) */
        C565(154, 154, 154), /* dim */
        C565(215, 25, 33),   /* accent (Nothing Red gear circles) */
        C565(240, 240, 238), /* ok (white RPM ring dots) */
        C565(240, 240, 238), /* warn */
        C565(215, 25, 33),   /* err (Nothing Red redline) */
        C565(215, 25, 33),   /* hb */
        16, false, false, true, false};
  case THEME_NOTHING_DUAL:
    return ThemeStyle{
        C565(0, 0, 0),       /* bg */
        C565(20, 20, 20),    /* surface (Trip/Diag cards) */
        C565(30, 30, 30),    /* surfaceAlt */
        C565(30, 30, 30),    /* border (unlit inner Speed dot ring) */
        C565(36, 36, 36),    /* ring (base color of unlit gear circles) */
        C565(34, 34, 34),    /* track (unlit outer 2-row RPM dots) */
        C565(240, 240, 238), /* text (stark off-white Ndot speed & N ring) */
        C565(154, 154, 154), /* dim (RPM caption) */
        C565(215, 25, 33),   /* accent (Nothing Red active gear circles) */
        C565(240, 240, 238), /* ok (outer 2-row RPM dots) */
        C565(216, 216, 212), /* warn (inner Speed dot ring — customizable!) */
        C565(215, 25, 33),   /* err (RPM redline & cutoff) */
        C565(215, 25, 33),   /* hb */
        16, false, false, true, false};
  case THEME_CLASSIC:
  default:
    return ThemeStyle{
        COL_BG,   COL_BG,   COL_TRACK, COL_TRACK, COL_RING, COL_TRACK,
        COL_TEXT, COL_DIM,  COL_ACCENT, COL_OK,   COL_WARN, COL_ERR,
        COL_HB,   5,        false,     false,     false,    false};
  }
}

ThemeStyle uiThemeStyle(uint8_t themeId) {
  ThemeStyle th = uiThemeBaseStyle(themeId);
  if (themeId >= 1 && themeId < THEME_COUNT) {
    const ThemeOverride &ov = g_ui.themeCustom[themeId - 1];
    if (ov.enabled) {
      th.bg = ov.bg;
      th.surface = ov.surface;
      th.surfaceAlt = uiColorLerp565(ov.surface, ov.text, 14);
      th.border = ov.border;
      th.ring = ov.ring;
      th.track = ov.track;
      th.text = ov.text;
      th.dim = ov.dim;
      th.accent = ov.accent;
      th.ok = ov.ok;
      th.warn = ov.warn;
      th.err = ov.err;
      th.hb = ov.hb;
      th.cardRadius = ov.cardRadius;
    }
  }
  return th;
}

struct ThemeLayout {
  int16_t spdDx, spdDy;
  int16_t rpmDx, rpmDy;
  int16_t gearDx, gearDy;
  int16_t widDx, widDy;
  int16_t hbDx, hbDy;
  float spdMul, rpmMul, gearMul, widMul;
};

static ThemeLayout themeLayout(uint8_t themeId) {
  ThemeLayout l = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 1.0f};
  if (themeId >= 1 && themeId < THEME_COUNT) {
    const ThemeOverride &ov = g_ui.themeCustom[themeId - 1];
    if (ov.enabled) {
      l.spdDx = ov.spdDx;
      l.spdDy = ov.spdDy;
      l.rpmDx = ov.rpmDx;
      l.rpmDy = ov.rpmDy;
      l.gearDx = ov.gearDx;
      l.gearDy = ov.gearDy;
      l.widDx = ov.widDx;
      l.widDy = ov.widDy;
      l.hbDx = ov.hbDx;
      l.hbDy = ov.hbDy;
      if (ov.spdPct >= 50 && ov.spdPct <= 160) l.spdMul = (float)ov.spdPct / 100.0f;
      if (ov.rpmPct >= 50 && ov.rpmPct <= 160) l.rpmMul = (float)ov.rpmPct / 100.0f;
      if (ov.gearPct >= 50 && ov.gearPct <= 160) l.gearMul = (float)ov.gearPct / 100.0f;
      if (ov.widPct >= 50 && ov.widPct <= 160) l.widMul = (float)ov.widPct / 100.0f;
    }
  }
  return l;
}

static inline int16_t clampPos(int16_t p, int16_t sz) {
  if (p < 0) return 0;
  if (p + sz > UI_SIZE) return UI_SIZE - sz;
  return p;
}

void uiThemeFormatWidget(uint8_t mode, const StatsView &st,
                         const ThemeStyle &th, char *out, size_t cap,
                         char *lblOut, size_t lblCap, uint16_t &colOut) {
  colOut = th.dim;
  const char *lbl = "HOURS";
  switch (mode) {
  case WIDGET_HOURS: {
    const uint32_t t = st.engineSec / 360u;
    snprintf(out, cap, "%lu.%lu H", (unsigned long)(t / 10u),
             (unsigned long)(t % 10u));
    colOut = st.svcDue ? th.warn : th.text;
    lbl = "MOTO HRS";
    break;
  }
  case WIDGET_TRIP_A: {
    const uint32_t hm = st.tripAMeters / 100u;
    snprintf(out, cap, "A %lu.%lu", (unsigned long)(hm / 10u),
             (unsigned long)(hm % 10u));
    colOut = th.accent;
    lbl = "TRIP A";
    break;
  }
  case WIDGET_TRIP_B: {
    const uint32_t hm = st.tripBMeters / 100u;
    snprintf(out, cap, "B %lu.%lu", (unsigned long)(hm / 10u),
             (unsigned long)(hm % 10u));
    colOut = th.accent;
    lbl = "TRIP B";
    break;
  }
  case WIDGET_ODO: {
    snprintf(out, cap, "%lu km", (unsigned long)(st.odoMeters / 1000u));
    colOut = th.text;
    lbl = "ODO";
    break;
  }
  case WIDGET_MAX_SPD: {
    snprintf(out, cap, "MAX %u", (unsigned)st.maxSpeedKmh);
    colOut = th.warn;
    lbl = "MAX SPD";
    break;
  }
  case WIDGET_RIDE_TIME: {
    const uint32_t mins = st.rideSec / 60u;
    snprintf(out, cap, "%02lu:%02lu", (unsigned long)(mins / 60u),
             (unsigned long)(mins % 60u));
    colOut = th.text;
    lbl = "RIDE TIME";
    break;
  }
  case WIDGET_SERVICE:
  default: {
    lbl = "SERVICE";
    if (st.svcDue) {
      snprintf(out, cap, "SVC DUE!");
      colOut = th.err;
    } else {
      const uint32_t remT = (uint32_t)st.svcRemSec / 360u;
      snprintf(out, cap, "SVC %lu.%lh", (unsigned long)(remT / 10u),
               (unsigned long)(remT % 10u));
      colOut = (remT <= 20u) ? th.warn : th.ok;
    }
    break;
  }
  }
  if (lblOut != nullptr && lblCap > 0) {
    strncpy(lblOut, lbl, lblCap - 1);
    lblOut[lblCap - 1] = 0;
  }
}

/* ==================== Reusable 16-bit Sprite Pool ==================== */
struct ThemeSpr {
  LGFX_Sprite spr;
  uint16_t w;
  uint16_t h;
  const uint8_t *font;
  bool ready;
};

static ThemeSpr g_spdSpr = {};
static ThemeSpr g_gearSpr = {};
static ThemeSpr g_smallSpr = {};
static ThemeSpr g_widSpr = {};

static void freeThemeSpr(ThemeSpr &ts) {
  if (ts.font != nullptr) {
    ts.spr.unloadFont();
    ts.font = nullptr;
  }
  if (ts.ready) {
    ts.spr.deleteSprite();
    ts.ready = false;
  }
  ts.spr.deletePalette();
  ts.w = 0;
  ts.h = 0;
}

static bool ensureThemeSpr(Tft &tft, ThemeSpr &ts, uint16_t w, uint16_t h,
                           const uint8_t *vlw) {
  if (ts.ready && ts.w == w && ts.h == h && ts.font == vlw) {
    return true;
  }
  tft.waitDMA();
  freeThemeSpr(ts);
  ts.spr.deletePalette();
  ts.spr.setColorDepth(16);
  if (!ts.spr.createSprite(w, h)) {
    return false;
  }
  if (vlw != nullptr) {
    ts.spr.loadFont(vlw);
    ts.font = vlw;
  }
  ts.w = w;
  ts.h = h;
  ts.ready = true;
  return true;
}

static const SmoothFontPair *themeSmoothFonts() {
  const SmoothFontPair *sp = getSmoothFontPair(g_ui.fontId);
  if (sp != nullptr) {
    return sp;
  }
  return getSmoothFontPair(SMOOTH_FONT_BASE_ID);
}

/* ==================== Animation & Incremental State ==================== */
static float g_animRpm = 0.0f;
static float g_animSpd = 0.0f;
static bool g_animInit = false;

static int g_lastRpmW = -1;
static int g_lastSpdW = -1;
static int g_lastSpdNum = -1;
static int g_lastRpmNum = -1;
static int g_lastGear = -99;
static uint8_t g_gearAnimTick = 0;
static bool g_lastHb = false;
static bool g_lastCut = false;
static uint8_t g_lastCutPhase = 255;
static bool g_lastRec = false;
static bool g_lastNight = false;
static uint8_t g_lastRecPulse = 255;
static char g_lastWid[24] = {0};
static uint16_t g_lastWidCol = 0;

void uiThemesReset() {
  freeThemeSpr(g_spdSpr);
  freeThemeSpr(g_gearSpr);
  freeThemeSpr(g_smallSpr);
  freeThemeSpr(g_widSpr);
  g_animInit = false;
  g_lastRpmW = -1;
  g_lastSpdW = -1;
  g_lastSpdNum = -1;
  g_lastRpmNum = -1;
  g_lastGear = -99;
  g_gearAnimTick = 0;
  g_lastHb = false;
  g_lastCut = false;
  g_lastCutPhase = 255;
  g_lastRec = false;
  g_lastNight = false;
  g_lastRecPulse = 255;
  g_lastWid[0] = 0;
  g_lastWidCol = 0;
}

/* ==================== Shared Polar & DMA Scanline Gradient Arc ==================== */
static void polarPt(float r, float mathDeg, int16_t &x, int16_t &y) {
  const float rad = mathDeg * kDegToRad;
  x = (int16_t)(UI_CX + (int16_t)lroundf(cosf(rad) * r));
  y = (int16_t)(UI_CY - (int16_t)lroundf(sinf(rad) * r));
}

struct GradArcCfg {
  int rOut;
  int rIn;
  float startDeg;
  float sweepDeg;
  bool ccw; /* false: startDeg -> startDeg - sweepDeg; true: startDeg -> startDeg + sweepDeg */
  uint16_t steps;
  uint16_t trackCol;
  uint16_t c0;
  uint16_t c1;
  uint16_t c2;
  uint16_t c3;
  bool roundCaps;
  bool whiteTipDot;
};

/* Ping-pong 16-bit DMA scanline buffers (2 x 360 x 2 B = 1440 B) */
static lgfx::swap565_t g_arcLineBuf[2][UI_SIZE];

/* Cached 256-entry gradient LUT (avoids recomputing 256 float lerps per frame). */
static lgfx::swap565_t g_gradLut[256];
static uint16_t g_lutC0 = 0;
static uint16_t g_lutC1 = 0;
static uint16_t g_lutC2 = 0;
static uint16_t g_lutC3 = 0;
static bool g_lutCut = false;
static uint8_t g_lutCutPhase = 255;
static bool g_lutValid = false;

static inline lgfx::swap565_t toSwap565(uint16_t c) {
  return lgfx::swap565_t((uint16_t)((c >> 8) | (c << 8)));
}

/* First-octant atan(i/256) mapped to 0..8192 (where 65536 = 360 deg). */
static const uint16_t kAtanOctant[257] = {
    0,    41,   81,   122,  163,  204,  244,  285,  326,  367,  407,  448,
    489,  529,  570,  610,  651,  692,  732,  773,  813,  854,  894,  935,
    975,  1015, 1056, 1096, 1136, 1177, 1217, 1257, 1297, 1337, 1377, 1417,
    1457, 1497, 1537, 1577, 1617, 1656, 1696, 1736, 1775, 1815, 1854, 1894,
    1933, 1973, 2012, 2051, 2090, 2129, 2168, 2207, 2246, 2285, 2324, 2363,
    2401, 2440, 2478, 2517, 2555, 2594, 2632, 2670, 2708, 2746, 2784, 2822,
    2860, 2897, 2935, 2973, 3010, 3047, 3085, 3122, 3159, 3196, 3233, 3270,
    3307, 3344, 3380, 3417, 3453, 3490, 3526, 3562, 3599, 3635, 3670, 3706,
    3742, 3778, 3813, 3849, 3884, 3920, 3955, 3990, 4025, 4060, 4095, 4129,
    4164, 4199, 4233, 4267, 4302, 4336, 4370, 4404, 4438, 4471, 4505, 4539,
    4572, 4605, 4639, 4672, 4705, 4738, 4771, 4803, 4836, 4869, 4901, 4933,
    4966, 4998, 5030, 5062, 5094, 5125, 5157, 5188, 5220, 5251, 5282, 5313,
    5344, 5375, 5406, 5437, 5467, 5498, 5528, 5559, 5589, 5619, 5649, 5679,
    5708, 5738, 5768, 5797, 5826, 5856, 5885, 5914, 5943, 5972, 6000, 6029,
    6058, 6086, 6114, 6142, 6171, 6199, 6227, 6254, 6282, 6310, 6337, 6365,
    6392, 6419, 6446, 6473, 6500, 6527, 6554, 6580, 6607, 6633, 6660, 6686,
    6712, 6738, 6764, 6790, 6815, 6841, 6867, 6892, 6917, 6943, 6968, 6993,
    7018, 7043, 7068, 7092, 7117, 7141, 7166, 7190, 7214, 7238, 7262, 7286,
    7310, 7334, 7358, 7381, 7405, 7428, 7451, 7475, 7498, 7521, 7544, 7566,
    7589, 7612, 7635, 7657, 7679, 7702, 7724, 7746, 7768, 7790, 7812, 7834,
    7856, 7877, 7899, 7920, 7942, 7963, 7984, 8005, 8026, 8047, 8068, 8089,
    8110, 8131, 8151, 8172, 8192};

static inline uint16_t fastAtan2U16(int32_t dyScreen, int32_t dx) {
  const int32_t y = -dyScreen;
  if (dx == 0 && y == 0) {
    return 0;
  }
  const int32_t ax = (dx >= 0) ? dx : -dx;
  const int32_t ay = (y >= 0) ? y : -y;
  uint16_t a;
  if (ax >= ay) {
    a = kAtanOctant[(ay << 8) / ax];
  } else {
    a = (uint16_t)(16384u - kAtanOctant[(ax << 8) / ay]);
  }
  if (dx >= 0) {
    return (y >= 0) ? a : (uint16_t)(65536u - a);
  }
  return (y >= 0) ? (uint16_t)(32768u - a) : (uint16_t)(32768u + a);
}

static inline float normDeg360F(float deg) {
  float d = fmodf(deg, 360.0f);
  if (d < 0.0f) {
    d += 360.0f;
  }
  if (d >= 360.0f) {
    d = 0.0f;
  }
  return d;
}

static inline uint16_t degToU16(float deg) {
  return (uint16_t)((uint32_t)lroundf(normDeg360F(deg) * (65536.0f / 360.0f)) &
                    0xFFFFu);
}

static inline int32_t arcFloorDiv(int32_t a, int32_t b) {
  return (a >= 0) ? (a / b) : -(((-a) + b - 1) / b);
}

static inline int32_t arcCeilDiv(int32_t a, int32_t b) {
  return (a >= 0) ? ((a + b - 1) / b) : -((-a) / b);
}

static int32_t arcIsqrt32(int32_t n) {
  if (n <= 0) {
    return 0;
  }
  uint32_t x = (uint32_t)n;
  uint32_t res = 0;
  uint32_t bit = 1u << 30;
  while (bit > x) {
    bit >>= 2;
  }
  while (bit != 0) {
    if (x >= res + bit) {
      x -= res + bit;
      res = (res >> 1) + bit;
    } else {
      res >>= 1;
    }
    bit >>= 2;
  }
  return (int32_t)res;
}

static bool arcSpanHasAngle(float degStart, float degEnd, float target) {
  float d = fmodf(target - degEnd, 360.0f);
  if (d < 0.0f) {
    d += 360.0f;
  }
  return d <= (degStart - degEnd);
}

struct GradArcCtx {
  int32_t rOut;
  int32_t rIn;
  int32_t rOut2;
  int32_t rIn2;
  uint16_t startA16;
  uint16_t sweepA16;
  uint16_t fillA16;
  bool ccw;
  bool roundCaps;
  bool whiteTipDot;
  bool active;
  bool checkStartCap;
  bool checkEndCap;
  bool checkTipCap;
  int32_t sCapX16;
  int32_t sCapY16;
  int32_t eCapX16;
  int32_t eCapY16;
  int32_t tCapX16;
  int32_t tCapY16;
  int32_t capR16;
  int32_t capR2_256;
  int32_t dotR2_256;
  lgfx::swap565_t trackSw;
  lgfx::swap565_t tipSw;
  lgfx::swap565_t startSw;
  lgfx::swap565_t whiteSw;
  lgfx::swap565_t bgSw;
  const lgfx::swap565_t *gradSw;
  uint8_t bufIdx;
};

static inline lgfx::swap565_t evalArcPixel(const GradArcCtx &ctx, int32_t dy,
                                           int32_t dx, bool rowNearS,
                                           bool rowNearE, bool rowNearT,
                                           int32_t eyS2, int32_t eyE2,
                                           int32_t eyT2, bool &inTrackOut) {
  const int32_t r2 = dx * dx + dy * dy;
  if (r2 >= ctx.rOut2 || r2 < ctx.rIn2) {
    inTrackOut = false;
    return ctx.bgSw;
  }
  const uint16_t ang16 = fastAtan2U16(dy, dx);
  const uint16_t u = ctx.ccw ? (uint16_t)(ang16 - ctx.startA16)
                             : (uint16_t)(ctx.startA16 - ang16);
  const bool inBody = (u <= ctx.sweepA16);
  bool inStartCap = false;
  bool inEndCap = false;
  if (rowNearS) {
    const int32_t ex = (dx << 4) - ctx.sCapX16;
    if (ex >= -ctx.capR16 && ex <= ctx.capR16 &&
        (ex * ex + eyS2) <= ctx.capR2_256) {
      inStartCap = true;
    }
  }
  if (rowNearE) {
    const int32_t ex = (dx << 4) - ctx.eCapX16;
    if (ex >= -ctx.capR16 && ex <= ctx.capR16 &&
        (ex * ex + eyE2) <= ctx.capR2_256) {
      inEndCap = true;
    }
  }

  /* Unified track mask: active fill & tip cap can NEVER exceed the track rim. */
  if (!inBody && !inStartCap && !inEndCap) {
    inTrackOut = false;
    return ctx.bgSw;
  }

  inTrackOut = true;
  if (!ctx.active) {
    return ctx.trackSw;
  }
  bool inDot = false;
  bool inTip = false;
  if (rowNearT) {
    const int32_t ex = (dx << 4) - ctx.tCapX16;
    if (ex >= -ctx.capR16 && ex <= ctx.capR16) {
      const int32_t td2 = ex * ex + eyT2;
      if (ctx.whiteTipDot && td2 <= ctx.dotR2_256) {
        inDot = true;
      } else if (ctx.roundCaps && td2 <= ctx.capR2_256) {
        inTip = true;
      }
    }
  }
  if (inDot) {
    return ctx.whiteSw;
  }
  if (inBody && u <= ctx.fillA16) {
    const uint32_t lutIdx =
        (ctx.sweepA16 > 0) ? (((uint32_t)u * 255u) / (uint32_t)ctx.sweepA16)
                           : 255u;
    return ctx.gradSw[lutIdx];
  }
  if (inTip) {
    return ctx.tipSw;
  }
  if (inStartCap) {
    return ctx.startSw;
  }
  return ctx.trackSw;
}

static inline void flushArcRun(Tft &tft, int32_t py, int32_t dy,
                               int32_t runStart, int32_t runLen,
                               GradArcCtx &ctx, bool rowNearS, bool rowNearE,
                               bool rowNearT, int32_t eyS2, int32_t eyE2,
                               int32_t eyT2) {
  if (runLen <= 0) {
    return;
  }
  lgfx::swap565_t *buf = g_arcLineBuf[ctx.bufIdx];
  /* Never emit <4px (esp. 1x1/2x1) windows on GC9B72; evaluate exact neighbor
   * pixels so padding never overwrites track pixels or leaves stray dots. */
  static constexpr int32_t kMinDmaRun = 4;
  if (runLen < kMinDmaRun) {
    bool dummy = false;
    while (runLen < kMinDmaRun && (runStart + runLen) < UI_SIZE) {
      const int32_t nx = runStart + runLen;
      buf[runLen++] = evalArcPixel(ctx, dy, nx - UI_CX, rowNearS, rowNearE,
                                   rowNearT, eyS2, eyE2, eyT2, dummy);
    }
    if (runLen < kMinDmaRun) {
      const int32_t shift = kMinDmaRun - runLen;
      for (int32_t i = runLen - 1; i >= 0; i--) {
        buf[i + shift] = buf[i];
      }
      runStart -= shift;
      for (int32_t i = 0; i < shift; i++) {
        buf[i] = evalArcPixel(ctx, dy, (runStart + i) - UI_CX, rowNearS,
                              rowNearE, rowNearT, eyS2, eyE2, eyT2, dummy);
      }
      runLen = kMinDmaRun;
    }
  }
  /* Zero-copy 16-bit DMA scanline transfer; next row builds in alternate slot. */
  tft.pushImageDMA(runStart, py, runLen, 1, buf);
  ctx.bufIdx ^= 1u;
}

static void renderGradSpan(Tft &tft, GradArcCtx &ctx, int32_t py, int32_t dy,
                           int32_t dx0, int32_t dx1) {
  int32_t x0 = UI_CX + dx0;
  int32_t x1 = UI_CX + dx1;
  if (x0 < 0) {
    x0 = 0;
  }
  if (x1 >= UI_SIZE) {
    x1 = UI_SIZE - 1;
  }
  if (x0 > x1) {
    return;
  }

  const int32_t dy16 = dy << 4;
  const int32_t eyS = dy16 - ctx.sCapY16;
  const int32_t eyE = dy16 - ctx.eCapY16;
  const int32_t eyT = dy16 - ctx.tCapY16;
  const bool rowNearS =
      ctx.checkStartCap && (eyS >= -ctx.capR16 && eyS <= ctx.capR16);
  const bool rowNearE =
      ctx.checkEndCap && (eyE >= -ctx.capR16 && eyE <= ctx.capR16);
  const bool rowNearT =
      ctx.checkTipCap && (eyT >= -ctx.capR16 && eyT <= ctx.capR16);
  const int32_t eyS2 = rowNearS ? (eyS * eyS) : 0;
  const int32_t eyE2 = rowNearE ? (eyE * eyE) : 0;
  const int32_t eyT2 = rowNearT ? (eyT * eyT) : 0;

  lgfx::swap565_t *buf = g_arcLineBuf[ctx.bufIdx];
  int32_t runStart = x0;
  int32_t runLen = 0;

  for (int32_t x = x0; x <= x1; x++) {
    bool inTrack = false;
    const lgfx::swap565_t pix =
        evalArcPixel(ctx, dy, x - UI_CX, rowNearS, rowNearE, rowNearT, eyS2,
                     eyE2, eyT2, inTrack);
    if (!inTrack) {
      if (runLen > 0) {
        flushArcRun(tft, py, dy, runStart, runLen, ctx, rowNearS, rowNearE,
                    rowNearT, eyS2, eyE2, eyT2);
        buf = g_arcLineBuf[ctx.bufIdx];
        runLen = 0;
      }
      continue;
    }

    if (runLen == 0) {
      runStart = x;
    }
    buf[runLen++] = pix;
  }

  if (runLen > 0) {
    flushArcRun(tft, py, dy, runStart, runLen, ctx, rowNearS, rowNearE,
                rowNearT, eyS2, eyE2, eyT2);
  }
}

static void renderGradConvexSector(Tft &tft, GradArcCtx &ctx, float degStart,
                                   float degEnd) {
  static constexpr float kRayScale = 16384.0f;
  const float r0 = normDeg360F(degStart) * kDegToRad;
  const float r1 = normDeg360F(degEnd) * kDegToRad;
  const int32_t ux0 = (int32_t)lroundf(cosf(r0) * kRayScale);
  const int32_t uy0 = (int32_t)lroundf(-sinf(r0) * kRayScale);
  const int32_t ux1 = (int32_t)lroundf(cosf(r1) * kRayScale);
  const int32_t uy1 = (int32_t)lroundf(-sinf(r1) * kRayScale);

  const float s0 = -sinf(r0);
  const float s1 = -sinf(r1);
  const float fOut = (float)ctx.rOut;
  const float fIn = (float)ctx.rIn;

  float fyMin = s0 * fOut;
  float fyMax = fyMin;
  const float ys[3] = {s0 * fIn, s1 * fOut, s1 * fIn};
  for (uint8_t i = 0; i < 3; i++) {
    if (ys[i] < fyMin) {
      fyMin = ys[i];
    }
    if (ys[i] > fyMax) {
      fyMax = ys[i];
    }
  }
  if (arcSpanHasAngle(degStart, degEnd, 90.0f) && -fOut < fyMin) {
    fyMin = -fOut;
  }
  if (arcSpanHasAngle(degStart, degEnd, 270.0f) && fOut > fyMax) {
    fyMax = fOut;
  }

  int32_t yMin = (int32_t)floorf(fyMin) - 1;
  int32_t yMax = (int32_t)ceilf(fyMax) + 1;
  if (yMin < -ctx.rOut) {
    yMin = -ctx.rOut;
  }
  if (yMax > ctx.rOut) {
    yMax = ctx.rOut;
  }
  if (UI_CY + yMin < 0) {
    yMin = -UI_CY;
  }
  if (UI_CY + yMax >= UI_SIZE) {
    yMax = (UI_SIZE - 1) - UI_CY;
  }

  for (int32_t dy = yMin; dy <= yMax; dy++) {
    const int32_t y2 = dy * dy;
    const int32_t co = ctx.rOut2 - y2;
    if (co <= 0) {
      continue;
    }
    const int32_t xOut = arcIsqrt32(co - 1);
    int32_t xLo = -xOut;
    int32_t xHi = xOut;

    const int32_t rhs0 = ux0 * dy;
    if (uy0 > 0) {
      const int32_t lim = arcFloorDiv(rhs0, uy0);
      if (lim < xHi) {
        xHi = lim;
      }
    } else if (uy0 < 0) {
      const int32_t lim = arcCeilDiv(-rhs0, -uy0);
      if (lim > xLo) {
        xLo = lim;
      }
    } else if (rhs0 < 0) {
      continue;
    }

    const int32_t rhs1 = ux1 * dy;
    if (uy1 > 0) {
      const int32_t lim = arcFloorDiv(rhs1, uy1) + 1;
      if (lim > xLo) {
        xLo = lim;
      }
    } else if (uy1 < 0) {
      const int32_t lim = arcCeilDiv(-rhs1, -uy1) - 1;
      if (lim < xHi) {
        xHi = lim;
      }
    } else if (rhs1 >= 0) {
      continue;
    }

    if (xLo > xHi) {
      continue;
    }

    /* Pad horizontal bounds by 4 px inside [-xOut, xOut] so angled sector cuts
     * never produce tiny 1..3 px corner runs along the inner/outer rim. */
    xLo = (xLo - 4 < -xOut) ? -xOut : (xLo - 4);
    xHi = (xHi + 4 > xOut) ? xOut : (xHi + 4);

    const int32_t py = UI_CY + dy;
    const int32_t ci = ctx.rIn2 - y2;
    if (ci <= 0) {
      renderGradSpan(tft, ctx, py, dy, xLo, xHi);
    } else {
      const int32_t xIn = arcIsqrt32(ci - 1) + 1;
      const int32_t l1 = (-xIn < xHi) ? -xIn : xHi;
      if (xLo <= l1) {
        renderGradSpan(tft, ctx, py, dy, xLo, l1);
      }
      const int32_t r0 = (xIn > xLo) ? xIn : xLo;
      if (r0 <= xHi) {
        renderGradSpan(tft, ctx, py, dy, r0, xHi);
      }
    }
  }
}

static void drawGradArcRange(Tft &tft, const GradArcCfg &g, int prevFilled,
                             uint16_t filled, bool cut, uint8_t cutPhase,
                             bool forceAll) {
  if (g.steps == 0 || g.rOut <= g.rIn || g.rOut <= 0 || g.sweepDeg <= 0.0f) {
    return;
  }
  if (filled > g.steps) {
    filled = g.steps;
  }
  if (!forceAll && prevFilled >= 0 && (uint16_t)prevFilled == filled) {
    return;
  }

  const float rMid = 0.5f * (float)(g.rOut + g.rIn);
  /* Exact cap radius inscribed in [rIn - 0.5, rOut + 0.5]: zero rim overshoot. */
  const float capR = 0.5f * (float)(g.rOut - g.rIn) + 0.45f;
  const float rawDotR = (float)max(3, (g.rOut - g.rIn) / 3) + 0.35f;
  const float dotR = fminf(rawDotR, fmaxf(1.5f, capR - 0.75f));
  const float ratio = fminf(0.95f, (capR + 1.5f) / fmaxf(1.0f, rMid));
  const float capPadDeg =
      g.roundCaps ? (asinf(ratio) * (180.0f / 3.14159265f) + 1.5f) : 1.0f;

  const float fillDeg = g.sweepDeg * ((float)filled / (float)g.steps);
  float uMin;
  float uMax;
  if (forceAll || prevFilled < 0) {
    uMin = g.roundCaps ? -capPadDeg : -0.5f;
    uMax = g.roundCaps ? (g.sweepDeg + capPadDeg) : (g.sweepDeg + 0.5f);
  } else {
    const uint16_t oldF = (uint16_t)prevFilled;
    const float oldDeg = g.sweepDeg * ((float)oldF / (float)g.steps);
    uMin = fminf(oldDeg, fillDeg) - capPadDeg;
    uMax = fmaxf(oldDeg, fillDeg) + capPadDeg;
    if (g.roundCaps && (oldF == 0 || filled == 0)) {
      uMin = -capPadDeg;
    }
    const float loLim = g.roundCaps ? -capPadDeg : -0.5f;
    const float hiLim =
        g.roundCaps ? (g.sweepDeg + capPadDeg) : (g.sweepDeg + 0.5f);
    if (uMin < loLim) {
      uMin = loLim;
    }
    if (uMax > hiLim) {
      uMax = hiLim;
    }
  }

  GradArcCtx ctx = {};
  ctx.rOut = g.rOut;
  ctx.rIn = (g.rIn > 0) ? g.rIn : 0;
  ctx.rOut2 = ctx.rOut * (ctx.rOut + 1);
  ctx.rIn2 = (ctx.rIn > 0) ? (ctx.rIn * (ctx.rIn - 1)) : 0;
  ctx.startA16 = degToU16(g.startDeg);
  const uint32_t swU32 = (uint32_t)lroundf(g.sweepDeg * (65536.0f / 360.0f));
  ctx.sweepA16 = (swU32 >= 65535u) ? 65535u : (uint16_t)swU32;
  ctx.fillA16 =
      (filled >= g.steps)
          ? ctx.sweepA16
          : (uint16_t)(((uint32_t)ctx.sweepA16 * (uint32_t)filled) / g.steps);
  ctx.ccw = g.ccw;
  ctx.roundCaps = g.roundCaps;
  ctx.whiteTipDot = g.whiteTipDot;
  ctx.active = (filled > 0);
  ctx.checkStartCap = g.roundCaps && (uMin <= capPadDeg);
  ctx.checkEndCap = g.roundCaps && (uMax >= g.sweepDeg - capPadDeg);
  ctx.checkTipCap = ctx.active && (g.roundCaps || g.whiteTipDot) &&
                    (fillDeg >= uMin - capPadDeg) &&
                    (fillDeg <= uMax + capPadDeg);

  const float endDeg = g.ccw ? (g.startDeg + g.sweepDeg)
                             : (g.startDeg - g.sweepDeg);
  const float tipDeg = g.ccw ? (g.startDeg + fillDeg) : (g.startDeg - fillDeg);
  const float sRad = g.startDeg * kDegToRad;
  const float eRad = endDeg * kDegToRad;
  const float tRad = tipDeg * kDegToRad;
  ctx.sCapX16 = (int32_t)lroundf(cosf(sRad) * rMid * 16.0f);
  ctx.sCapY16 = (int32_t)lroundf(-sinf(sRad) * rMid * 16.0f);
  ctx.eCapX16 = (int32_t)lroundf(cosf(eRad) * rMid * 16.0f);
  ctx.eCapY16 = (int32_t)lroundf(-sinf(eRad) * rMid * 16.0f);
  ctx.tCapX16 = (int32_t)lroundf(cosf(tRad) * rMid * 16.0f);
  ctx.tCapY16 = (int32_t)lroundf(-sinf(tRad) * rMid * 16.0f);
  ctx.capR16 = (int32_t)ceilf(capR * 16.0f);
  ctx.capR2_256 = (int32_t)lroundf(capR * capR * 256.0f);
  ctx.dotR2_256 = (int32_t)lroundf(dotR * dotR * 256.0f);

  ctx.trackSw = toSwap565(g.trackCol);
  ctx.whiteSw = toSwap565(C565(255, 255, 255));
  ctx.bgSw = toSwap565(uiThemeStyle(g_ui.themeId).bg);
  if (!g_lutValid || g_lutCut != cut || (cut && g_lutCutPhase != cutPhase) ||
      (!cut && (g_lutC0 != g.c0 || g_lutC1 != g.c1 || g_lutC2 != g.c2 ||
                g_lutC3 != g.c3))) {
    if (cut) {
      const uint8_t bright = (cutPhase == 0) ? 255 : (cutPhase == 1 ? 140 : 0);
      const lgfx::swap565_t cutSw =
          toSwap565(uiColorLerp565(g.c3, C565(255, 255, 255), bright));
      for (int i = 0; i < 256; i++) {
        g_gradLut[i] = cutSw;
      }
    } else {
      for (int i = 0; i < 256; i++) {
        g_gradLut[i] =
            toSwap565(sampleGrad4(g.c0, g.c1, g.c2, g.c3, (float)i / 255.0f));
      }
    }
    g_lutC0 = g.c0;
    g_lutC1 = g.c1;
    g_lutC2 = g.c2;
    g_lutC3 = g.c3;
    g_lutCut = cut;
    g_lutCutPhase = cutPhase;
    g_lutValid = true;
  }
  ctx.gradSw = g_gradLut;
  ctx.startSw = g_gradLut[0];
  const uint32_t tipIdx =
      (filled >= g.steps) ? 255u : (((uint32_t)filled * 255u) / g.steps);
  ctx.tipSw = g_gradLut[tipIdx];
  ctx.bufIdx = 0;

  /* Convert dirty [uMin, uMax] to CW sector [secStart, secEnd]. */
  float secStart;
  float secEnd;
  if (!g.ccw) {
    secStart = g.startDeg - uMin;
    secEnd = g.startDeg - uMax;
  } else {
    secStart = g.startDeg + uMax;
    secEnd = g.startDeg + uMin;
  }

  float secSweep = secStart - secEnd;
  if (secSweep <= 0.0f) {
    return;
  }
  if (secSweep > 359.5f) {
    secSweep = 359.5f;
    secEnd = secStart - secSweep;
  }

  if (secSweep <= 115.0f) {
    renderGradConvexSector(tft, ctx, secStart, secEnd);
  } else if (secSweep <= 230.0f) {
    const float mid = secStart - secSweep * 0.5f;
    renderGradConvexSector(tft, ctx, secStart, mid);
    renderGradConvexSector(tft, ctx, mid, secEnd);
  } else {
    const float a1 = secStart - secSweep / 3.0f;
    const float a2 = secStart - (secSweep * 2.0f) / 3.0f;
    renderGradConvexSector(tft, ctx, secStart, a1);
    renderGradConvexSector(tft, ctx, a1, a2);
    renderGradConvexSector(tft, ctx, a2, secEnd);
  }
  tft.waitDMA();
}

static void drawGradArcDelta(Tft &tft, const GradArcCfg &g, int prevFilled,
                             uint16_t filled, bool cut, uint8_t cutPhase,
                             bool forceAll) {
  drawGradArcRange(tft, g, prevFilled, filled, cut, cutPhase, forceAll);
}

/* Atomic 92x4 rounded speed micro-bar (1 DMA transfer, zero flicker). */
static void drawHaloSpeedBar(Tft &tft, int16_t bx, int16_t by, int barFill,
                             uint16_t fillCol, uint16_t trackCol,
                             uint16_t bgCol) {
  static constexpr int kW = 92;
  static constexpr int kH = 4;
  static lgfx::swap565_t barBuf[kW * kH];
  const lgfx::swap565_t fSw = toSwap565(fillCol);
  const lgfx::swap565_t tSw = toSwap565(trackCol);
  const lgfx::swap565_t bSw = toSwap565(bgCol);
  const int clamped = (barFill < 0) ? 0 : ((barFill > kW) ? kW : barFill);
  for (int y = 0; y < kH; y++) {
    const bool edgeRow = (y == 0 || y == kH - 1);
    lgfx::swap565_t *row = barBuf + y * kW;
    for (int x = 0; x < kW; x++) {
      if (edgeRow && (x == 0 || x == kW - 1)) {
        row[x] = bSw;
      } else {
        row[x] = (x < clamped) ? fSw : tSw;
      }
    }
  }
  tft.pushImageDMA(clampPos(bx, kW), clampPos(by, kH), kW, kH, barBuf);
  tft.waitDMA();
}

/* ==================== Shared Atomic Sprite Text Helper ==================== */
static void paintSprText(Tft &tft, ThemeSpr &ts, int16_t x, int16_t y,
                         uint16_t w, uint16_t h, const uint8_t *vlw,
                         float scale, const char *txt, uint16_t fg565,
                         uint16_t bg565, lgfx::datum_t datum = lgfx::middle_center,
                         int16_t padX = 0) {
  if (!ensureThemeSpr(tft, ts, w, h, vlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t bg888 = tft.color16to24(bg565);
  const uint32_t fg888 = tft.color16to24(fg565);
  ts.spr.fillSprite(bg888);
  ts.spr.setTextSize(scale);
  ts.spr.setTextColor(fg888, bg888);
  ts.spr.setTextDatum(datum);
  int32_t tx = w / 2;
  if (datum == lgfx::middle_left) {
    tx = padX;
  } else if (datum == lgfx::middle_right) {
    tx = (int32_t)w - padX;
  }
  ts.spr.drawString(txt, tx, h / 2);
  ts.spr.pushSprite(&tft, x, y);
}

static void drawTinyLabel(Tft &tft, int16_t cx, int16_t cy, const char *txt,
                          uint16_t fg, uint16_t bg,
                          lgfx::datum_t datum = lgfx::middle_center) {
  tft.setFont(&fonts::Font0);
  tft.setTextSize(1.0f);
  tft.setTextColor(fg, bg);
  tft.setTextDatum(datum);
  tft.drawString(txt, cx, cy);
}

static void formatGearStr(int gear, char out[2]) {
  if (gear < 0 || gear > 6) {
    out[0] = '-';
  } else if (gear == 0) {
    out[0] = 'N';
  } else {
    out[0] = (char)('0' + gear);
  }
  out[1] = 0;
}

static void buildRpmLabel(const char *defaultFmt, int rpmShown,
                          const ClusterSnapshot &snap, char *out, size_t cap) {
  char base[12];
  snprintf(base, sizeof(base), "%d", rpmShown);
  if (g_ui.fmtRpm[0] != 0) {
    uiFormatTemplate(g_ui.fmtRpm, base, rpmShown, snap.speed, snap.gear,
                     &snap.stats, g_lastWid, out, cap);
  } else {
    snprintf(out, cap, defaultFmt, rpmShown);
  }
}

static void buildSpdLabel(int spdInt, const ClusterSnapshot &snap, char *out,
                          size_t cap) {
  char base[8];
  snprintf(base, sizeof(base), "%d", spdInt);
  if (g_ui.fmtSpd[0] != 0) {
    uiFormatTemplate(g_ui.fmtSpd, base, snap.rpm, spdInt, snap.gear,
                     &snap.stats, g_lastWid, out, cap);
  } else {
    strncpy(out, base, cap - 1);
    out[cap - 1] = 0;
  }
}

static void buildGearLabel(int gear, const ClusterSnapshot &snap, char *out,
                           size_t cap) {
  char base[2];
  formatGearStr(gear, base);
  if (g_ui.fmtGear[0] != 0) {
    uiFormatTemplate(g_ui.fmtGear, base, snap.rpm, snap.speed, gear,
                     &snap.stats, g_lastWid, out, cap);
  } else {
    strncpy(out, base, cap - 1);
    out[cap - 1] = 0;
  }
}

static void buildWidLabel(const char *baseWid, const ClusterSnapshot &snap,
                          char *out, size_t cap) {
  if (g_ui.fmtWid[0] != 0) {
    uiFormatTemplate(g_ui.fmtWid, baseWid, snap.rpm, snap.speed, snap.gear,
                     &snap.stats, baseWid, out, cap);
  } else {
    strncpy(out, baseWid, cap - 1);
    out[cap - 1] = 0;
  }
}

/* ==================== Shared Bezel Decor (Main + Trip + Diag) ==================== */
void uiThemeDrawBezelDecor(Tft &tft, uint8_t themeId) {
  if (!g_ui.showOuterRing) {
    return;
  }
  const ThemeStyle th = uiThemeStyle(themeId);
  if (themeId == THEME_TACTICAL_PILL) {
    for (int i = 0; i < 60; i++) {
      const float deg = 90.0f - (float)i * 6.0f;
      const bool maj = (i % 5) == 0;
      int16_t x0, y0, x1, y1;
      polarPt(176.0f, deg, x0, y0);
      polarPt(maj ? 168.0f : 171.0f, deg, x1, y1);
      const bool leftSide = (deg < -90.0f || deg > 90.0f);
      const uint16_t base = leftSide ? th.ok : th.accent;
      const uint16_t col = maj ? base : uiColorLerp565(th.bg, base, 96);
      if (maj) {
        tft.drawWideLine(x0, y0, x1, y1, 1.8f, col);
      } else {
        tft.drawLine(x0, y0, x1, y1, col);
      }
    }
  } else if (themeId == THEME_NEON_SPLIT) {
    static constexpr float kBars[4] = {198.0f, -18.0f, -42.0f, -138.0f};
    for (uint8_t i = 0; i < 4; i++) {
      int16_t x0, y0, x1, y1;
      polarPt(144.0f, kBars[i], x0, y0);
      polarPt(160.0f, kBars[i], x1, y1);
      tft.drawWideLine(x0, y0, x1, y1, 3.6f, th.text);
    }
  } else if (themeId == THEME_NOTHING_GLYPH) {
    for (int i = 0; i < 60; i++) {
      const float deg = 90.0f - (float)i * 6.0f;
      int16_t dx, dy;
      polarPt(173.0f, deg, dx, dy);
      const bool maj = (i % 5) == 0;
      tft.fillCircle(dx, dy, maj ? 2 : 1,
                     maj ? uiColorLerp565(th.ring, th.text, 70) : th.ring);
    }
  } else if (themeId == THEME_PIXEL_RETRO) {
    /* Crisp square pixel markers along top & bottom chords */
    const uint16_t col = uiColorLerp565(th.bg, th.ok, 88);
    for (int x = 112; x <= 248; x += 8) {
      tft.fillRect(x, 18, 4, 4, col);
      tft.fillRect(x, 338, 4, 4, col);
    }
  }
}

/* ==================== THEME 1: APEX HALO ==================== */
static void drawHaloChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_APEX_HALO);
  const ThemeLayout tl = themeLayout(THEME_APEX_HALO);
  tft.fillScreen(th.bg);
  if (g_ui.showOuterRing) {
    tft.drawCircle(UI_CX, UI_CY, UI_RING_R, th.ring);
  }
  /* Subtle 12 inner ticks */
  if (g_ui.showArc) {
    for (int i = 0; i <= 12; i++) {
      const float deg = 220.0f - ((float)i / 12.0f) * 260.0f;
      const bool maj = (i % 2) == 0;
      int16_t x0, y0, x1, y1;
      polarPt(138.0f, deg, x0, y0);
      polarPt(maj ? 131.0f : 134.0f, deg, x1, y1);
      const uint16_t col =
          (i >= 10) ? uiColorLerp565(th.bg, th.err, 85) : th.border;
      if (maj) {
        tft.drawWideLine(x0, y0, x1, y1, 1.8f, col);
      } else {
        tft.drawLine(x0, y0, x1, y1, col);
      }
    }
  }
  if (g_ui.showRpm && g_ui.fmtRpm[0] == 0) {
    drawTinyLabel(tft, clampPos(UI_CX + tl.rpmDx - 12, 24) + 12,
                  clampPos(105 + tl.rpmDy - 5, 10) + 5, "RPM", th.dim, th.bg);
  }
  /* Speed micro-bar track */
  if (g_ui.showSpeed) {
    tft.fillRoundRect(clampPos(UI_CX - 46 + tl.spdDx, 92),
                      clampPos(224 + tl.spdDy, 4), 92, 4, 2, th.track);
  }
}

static void drawHaloGearPod(Tft &tft, const ClusterSnapshot &snap, bool cut,
                            uint8_t animTick) {
  const int gear = snap.gear;
  const ThemeStyle th = uiThemeStyle(THEME_APEX_HALO);
  const ThemeLayout tl = themeLayout(THEME_APEX_HALO);
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool isN = (gear == 0);
  const uint16_t baseRing = isN ? th.accent : (cut ? th.err : th.ok);
  const uint16_t bgCol = uiColorLerp565(th.bg, baseRing, 46);
  const uint16_t ringCol =
      (animTick > 0)
          ? uiColorLerp565(baseRing, th.text, (uint8_t)(animTick * 28u))
          : baseRing;
  const uint16_t txtCol = isN ? th.accent : th.text;

  const uint16_t sz = (uint16_t)constrain((int)lroundf(62.0f * tl.gearMul), 36, 98);
  const int c = (int)(sz / 2);
  if (!ensureThemeSpr(tft, g_gearSpr, sz, sz, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(th.bg);
  const uint32_t kFill = tft.color16to24(bgCol);
  const uint32_t kRing = tft.color16to24(ringCol);
  const uint32_t kTxt = tft.color16to24(txtCol);

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  const int baseR = max(12, c - 4);
  const int r = min(c - 1, baseR + ((animTick > 4) ? 2 : (animTick > 0 ? 1 : 0)));
  spr.fillCircle(c, c, r, kRing);
  spr.fillCircle(c, c, max(4, r - (animTick > 0 ? 3 : 2)), kFill);

  char gbuf[20];
  buildGearLabel(gear, snap, gbuf, sizeof(gbuf));
  spr.setTextSize(0.56f * tl.gearMul);
  spr.setTextColor(kTxt, kFill);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, c, c + 1);
  spr.pushSprite(&tft, clampPos(UI_CX - c + tl.gearDx, sz),
                 clampPos(274 - c + tl.gearDy, sz));
}

static bool updateHalo(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                       float spdAnim, bool cut, uint8_t cutPhase,
                       uint8_t recPulse, bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_APEX_HALO);
  const SmoothFontPair *sp = themeSmoothFonts();

  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);
  if (g_ui.showArc) {
    const GradArcCfg rpmArc = {162, 146, 220.0f, 260.0f, false, 64,
                               th.track, th.ok, th.accent,
                               th.warn, th.err, true, true};
    const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
    const uint16_t rpmW = (uint16_t)lroundf(rpmFrac * (float)rpmArc.steps);
    drawGradArcDelta(tft, rpmArc, g_lastRpmW, rpmW, cut, cutPhase,
                     force || cutChanged);
    g_lastRpmW = (int)rpmW;
  }

  /* Speed hero digits + horizontal speed bar */
  if (g_ui.showSpeed) {
    const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
    const float spdFrac = constrain(spdAnim / (float)max(20, g_ui.spdMax), 0.0f, 1.0f);
    const int barFill = (int)lroundf(spdFrac * 92.0f);
    if (force || spdInt != g_lastSpdNum) {
      const ThemeLayout tl = themeLayout(THEME_APEX_HALO);
      char sbuf[28];
      buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
      const uint16_t sw = (uint16_t)constrain((int)lroundf(164.0f * max(1.0f, tl.spdMul)), 164, 224);
      const uint16_t sh = (uint16_t)constrain((int)lroundf(84.0f * max(1.0f, tl.spdMul)), 84, 118);
      paintSprText(tft, g_spdSpr, clampPos(UI_CX - (int16_t)(sw / 2) + tl.spdDx, sw),
                   clampPos(172 - (int16_t)(sh / 2) + tl.spdDy, sh), sw, sh, sp->largeVlw,
                   1.35f * tl.spdMul, sbuf, th.text, th.bg);
      g_lastSpdNum = spdInt;
    }
    if (force || barFill != g_lastSpdW) {
      const ThemeLayout tl = themeLayout(THEME_APEX_HALO);
      drawHaloSpeedBar(tft, UI_CX - 46 + tl.spdDx, 224 + tl.spdDy, barFill,
                       th.accent, th.track, th.bg);
      g_lastSpdW = barFill;
    }
  }

  /* Top RPM numeric readout */
  if (g_ui.showRpm) {
    const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
    if (force || rpmShown != g_lastRpmNum || cut != g_lastCut) {
      const ThemeLayout tl = themeLayout(THEME_APEX_HALO);
      char rbuf[28];
      buildRpmLabel("%d", rpmShown, snap, rbuf, sizeof(rbuf));
      const uint16_t rw = (g_ui.fmtRpm[0] != 0) ? 168 : 108;
      paintSprText(tft, g_smallSpr, clampPos(UI_CX - (int16_t)(rw / 2) + tl.rpmDx, rw),
                   clampPos(75 + tl.rpmDy, 24), rw, 24, sp->smallVlw,
                   0.85f * tl.rpmMul, rbuf, cut ? th.err : th.dim, th.bg);
      g_lastRpmNum = rpmShown;
    }
  }

  /* REC breathing dot */
  if (g_ui.showRpm && g_ui.fmtRpm[0] == 0 &&
      (force || snap.recActive != g_lastRec ||
       (snap.recActive && recPulse != g_lastRecPulse))) {
    const ThemeLayout tl = themeLayout(THEME_APEX_HALO);
    const uint16_t recCol =
        snap.recActive
            ? uiColorLerp565(uiColorLerp565(th.bg, th.err, 90), th.err,
                             (uint8_t)(recPulse * 85u))
            : th.bg;
    tft.fillCircle(clampPos(UI_CX + 56 + tl.rpmDx - 4, 8) + 4,
                   clampPos(87 + tl.rpmDy - 4, 8) + 4, 4, recCol);
  }

  /* Gear pod with pop animation */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cut != g_lastCut)) {
    drawHaloGearPod(tft, snap, cut, g_gearAnimTick);
  }

  /* Bottom High Beam arc + icon */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const ThemeLayout tl = themeLayout(THEME_APEX_HALO);
    const int16_t hbx = clampPos(UI_CX + 66 + tl.hbDx - 14, 28) + 14;
    const int16_t hby = clampPos(274 + tl.hbDy - 9, 18) + 9;
    arcFillSpanAt(tft, 170, 165, -72.0f, -108.0f,
                  snap.hb ? th.hb : th.track);
    if (snap.hb) {
      uiDrawIconHighBeam(tft, hbx, hby, th.hb, th.bg);
    } else {
      tft.fillRect(hbx - 14, hby - 9, 28, 18, th.bg);
    }
  }

  /* Bottom widget */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    uint16_t wcol = th.dim;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        nullptr, 0, wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const ThemeLayout tl = themeLayout(THEME_APEX_HALO);
      paintSprText(tft, g_widSpr, clampPos(UI_CX - 72 + tl.widDx, 144),
                   clampPos(310 + tl.widDy, 24), 144, 24, sp->smallVlw,
                   0.72f * tl.widMul, wbuf, wcol, th.bg);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }
  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 2: TACTICAL PILL ==================== */
static void drawTacticalChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_TACTICAL_PILL);
  const ThemeLayout tl = themeLayout(THEME_TACTICAL_PILL);
  tft.fillScreen(th.bg);
  uiThemeDrawBezelDecor(tft, THEME_TACTICAL_PILL);

  const uint8_t rTop = th.cardRadius;
  const uint8_t rCtr = (th.cardRadius + 4 > 24) ? 24 : (uint8_t)(th.cardRadius + 4);

  /* Top capsule */
  tft.fillRoundRect(104, 62, 152, 42, rTop, th.surface);
  tft.drawRoundRect(104, 62, 152, 42, rTop, th.border);
  if (g_ui.showGear) {
    drawTinyLabel(tft, clampPos(128 + tl.gearDx - 14, 28) + 14,
                  clampPos(83 + tl.gearDy - 5, 10) + 5, "GEAR", th.dim,
                  th.surface);
  }

  /* Center dark speed capsule */
  tft.fillRoundRect(62, 128, 236, 102, rCtr, th.surface);
  tft.drawRoundRect(62, 128, 236, 102, rCtr, th.border);

  /* KM/H static white micro badge */
  tft.fillRoundRect(74, 144, 34, 18, 5, th.text);
  drawTinyLabel(tft, 91, 153, "KMH", th.bg, th.text);

  /* Bottom divider + micro labels */
  tft.drawFastVLine(UI_CX, 248, 34, th.border);
  if (g_ui.showRpm && g_ui.fmtRpm[0] == 0) {
    drawTinyLabel(tft, clampPos(166 + tl.rpmDx - 24, 24) + 24,
                  clampPos(278 + tl.rpmDy - 5, 10) + 5, "RPM", th.dim, th.bg,
                  lgfx::middle_right);
  }

  /* Bottom ENDURO pill */
  tft.fillRoundRect(142, 300, 76, 22, 11, th.surface);
  drawTinyLabel(tft, UI_CX, 311, "ENDURO", th.dim, th.surface);
}

static void drawTacticalGearPod(Tft &tft, int gear, bool cut,
                                uint8_t animTick) {
  const ThemeStyle th = uiThemeStyle(THEME_TACTICAL_PILL);
  const ThemeLayout tl = themeLayout(THEME_TACTICAL_PILL);
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool isN = (gear == 0);
  const uint16_t fill =
      isN ? uiColorLerp565(th.surface, th.accent, 46) : th.surfaceAlt;
  const uint16_t baseBdr = isN ? th.accent : (cut ? th.err : th.border);
  const uint16_t bdr =
      (animTick > 0)
          ? uiColorLerp565(baseBdr, th.text, (uint8_t)(animTick * 28u))
          : baseBdr;
  const uint16_t txt = isN ? th.accent : th.text;

  if (!ensureThemeSpr(tft, g_gearSpr, 56, 54, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(th.bg);
  const uint32_t kFill = tft.color16to24(fill);
  const uint32_t kBdr = tft.color16to24(bdr);
  const uint32_t kTxt = tft.color16to24(txt);

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  spr.fillRoundRect(0, 0, 56, 54, th.cardRadius, kFill);
  spr.drawRoundRect(0, 0, 56, 54, th.cardRadius, kBdr);
  if (animTick > 0 && th.cardRadius > 0) {
    spr.drawRoundRect(1, 1, 54, 52, th.cardRadius - 1, kBdr);
  }
  char gbuf[20];
  if (g_ui.fmtGear[0] != 0) {
    char base[2];
    formatGearStr(gear, base);
    uiFormatTemplate(g_ui.fmtGear, base, g_lastRpmNum > 0 ? g_lastRpmNum : 0,
                     g_lastSpdNum > 0 ? g_lastSpdNum : 0, gear, nullptr,
                     g_lastWid, gbuf, sizeof(gbuf));
  } else {
    formatGearStr(gear, gbuf);
  }
  spr.setTextSize(0.58f * tl.gearMul);
  spr.setTextColor(kTxt, kFill);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, 28, 28);
  spr.pushSprite(&tft, clampPos(152 + tl.gearDx, 56),
                 clampPos(54 + tl.gearDy, 54));
}

static bool updateTactical(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                           float spdAnim, bool cut, uint8_t cutPhase,
                           uint8_t recPulse, bool force) {
  (void)recPulse;
  const ThemeStyle th = uiThemeStyle(THEME_TACTICAL_PILL);
  const SmoothFontPair *sp = themeSmoothFonts();

  /* Left side RPM arc (228° -> 132° CW) */
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);
  if (g_ui.showArc) {
    const GradArcCfg rpmArc = {158, 146, 228.0f, 96.0f, false, 36,
                               th.track, th.ok, uiColorLerp565(th.ok, th.accent, 90),
                               th.warn, th.err, true, false};
    const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
    const uint16_t rpmW = (uint16_t)lroundf(rpmFrac * (float)rpmArc.steps);
    drawGradArcDelta(tft, rpmArc, g_lastRpmW, rpmW, cut, cutPhase,
                     force || cutChanged);
    g_lastRpmW = (int)rpmW;
  }

  /* Right side Speed arc (-48° -> +48° CCW) */
  if (g_ui.showSpdArc) {
    const GradArcCfg spdArc = {158, 146, -48.0f, 96.0f, true, 36,
                               th.track, uiColorLerp565(th.ok, th.accent, 110),
                               th.accent, th.accent,
                               uiColorLerp565(th.accent, th.text, 90), true, false};
    const float spdFrac = constrain(spdAnim / (float)max(20, g_ui.spdMax), 0.0f, 1.0f);
    const uint16_t spdW = (uint16_t)lroundf(spdFrac * (float)spdArc.steps);
    drawGradArcDelta(tft, spdArc, g_lastSpdW, spdW, false, 0, force);
    g_lastSpdW = (int)spdW;
  }

  /* Redline border flash on center capsule */
  if (cutChanged) {
    const uint16_t bCol =
        cut ? uiColorLerp565(th.err, th.text,
                             (uint8_t)(cutPhase == 0 ? 180 : 0))
            : th.border;
    tft.drawRoundRect(62, 128, 236, 102, 18, bCol);
    tft.drawRoundRect(63, 129, 234, 100, 17, cut ? bCol : th.surface);
  }

  /* Speed inside dark capsule */
  if (g_ui.showSpeed) {
    const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
    if (force || spdInt != g_lastSpdNum) {
      const ThemeLayout tl = themeLayout(THEME_TACTICAL_PILL);
      char sbuf[28];
      buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
      paintSprText(tft, g_spdSpr, clampPos(114 + tl.spdDx, 168),
                   clampPos(140 + tl.spdDy, 78), 168, 78, sp->largeVlw,
                   1.18f * tl.spdMul, sbuf, th.text, th.surface);
      g_lastSpdNum = spdInt;
    }
  }

  /* Left micro badges (REC / NITE) */
  if (force || snap.recActive != g_lastRec) {
    const uint16_t bg = snap.recActive ? th.err : C565(29, 34, 46);
    const uint16_t fg = snap.recActive ? th.text : C565(79, 88, 107);
    tft.fillRoundRect(74, 168, 34, 18, 5, bg);
    drawTinyLabel(tft, 91, 177, "REC", fg, bg);
  }
  if (force || snap.nightActive != g_lastNight) {
    const uint16_t bg = snap.nightActive ? C565(99, 102, 241) : C565(29, 34, 46);
    const uint16_t fg = snap.nightActive ? th.text : C565(79, 88, 107);
    tft.fillRoundRect(74, 192, 34, 18, 5, bg);
    drawTinyLabel(tft, 91, 201, "NITE", fg, bg);
  }

  /* Top Gear pod + HB icon */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cut != g_lastCut)) {
    drawTacticalGearPod(tft, snap.gear, cut, g_gearAnimTick);
  }
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const ThemeLayout tl = themeLayout(THEME_TACTICAL_PILL);
    uiDrawIconHighBeam(tft, clampPos(232 + tl.hbDx - 13, 26) + 13,
                       clampPos(83 + tl.hbDy - 8, 16) + 8,
                       snap.hb ? th.hb : uiColorLerp565(th.surface, th.dim, 88),
                       th.surface);
  }

  /* Bottom RPM (left) + Widget (right) */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d", rpmShown, snap, rbuf, sizeof(rbuf));
    const ThemeLayout tl = themeLayout(THEME_TACTICAL_PILL);
    paintSprText(tft, g_smallSpr, clampPos(58 + tl.rpmDx, 110),
                 clampPos(246 + tl.rpmDy, 24), 110, 24, sp->smallVlw,
                 0.85f * tl.rpmMul, rbuf,
                 cut ? th.err : th.ok, th.bg, lgfx::middle_right, 2);
    g_lastRpmNum = rpmShown;
  }
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    char wlbl[12];
    uint16_t wcol = th.accent;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        wlbl, sizeof(wlbl), wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const ThemeLayout tl = themeLayout(THEME_TACTICAL_PILL);
      const int16_t wx = clampPos(190 + tl.widDx, 108);
      const int16_t wy = clampPos(246 + tl.widDy, 24);
      paintSprText(tft, g_widSpr, wx, wy, 108, 24, sp->smallVlw,
                   0.80f * tl.widMul, wbuf, wcol, th.bg, lgfx::middle_left, 2);
      const int16_t ly = clampPos(272 + tl.widDy, 12);
      tft.fillRect(wx, ly, 92, 12, th.bg);
      drawTinyLabel(tft, wx + 2, ly + 6, wlbl, th.dim, th.bg,
                    lgfx::middle_left);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }
  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 3: PIXEL PODS ==================== */
static void drawPodsChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_PODS);
  const ThemeLayout tl = themeLayout(THEME_PIXEL_PODS);
  tft.fillScreen(th.bg);
  if (g_ui.showOuterRing) {
    tft.drawCircle(UI_CX, UI_CY, UI_RING_R, th.ring);
  }
  /* Left-center main Speed pill capsule */
  if (g_ui.showSpeed) {
    const int16_t sx = clampPos(36 + tl.spdDx, 174);
    const int16_t sy = clampPos(128 + tl.spdDy, 96);
    tft.fillRoundRect(sx, sy, 174, 96, 46, th.surface);
    if (g_ui.fmtSpd[0] == 0) {
      drawTinyLabel(tft, sx + 87, sy + 82, "KM/H", th.ok, th.surface);
    }
  }
  /* Bottom widget pill */
  if (g_ui.showWidget) {
    tft.fillRoundRect(clampPos(96 + tl.widDx, 116),
                      clampPos(256 + tl.widDy, 38), 116, 38, 19, th.surface);
  }
}

static void drawPodsGearRing(Tft &tft, int gear, bool cut, uint8_t animTick) {
  const SmoothFontPair *sp = themeSmoothFonts();
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_PODS);
  const ThemeLayout tl = themeLayout(THEME_PIXEL_PODS);
  const bool isN = (gear == 0);
  const uint16_t podBg =
      isN ? uiColorLerp565(th.bg, th.accent, 40)
          : (cut ? uiColorLerp565(th.bg, th.err, 50) : th.surface);
  const uint16_t trackCol =
      isN ? uiColorLerp565(th.bg, th.accent, 76)
          : (cut ? uiColorLerp565(th.bg, th.err, 76) : th.track);
  const uint16_t baseCol = isN ? th.accent : (cut ? th.err : th.ok);
  const uint16_t actCol =
      (animTick > 0)
          ? uiColorLerp565(baseCol, th.text, (uint8_t)(animTick * 26u))
          : baseCol;
  const uint16_t txtCol = isN ? th.accent : th.text;

  /* Atomic 94×94 sprite (~17 KB) draws the entire Pixel Watch circular gear pod */
  if (!ensureThemeSpr(tft, g_gearSpr, 94, 94, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const int c = 47;
  const uint32_t kBlk = tft.color16to24(th.bg);
  const uint32_t kBg = tft.color16to24(podBg);
  const uint32_t kTrk = tft.color16to24(trackCol);
  const uint32_t kAct = tft.color16to24(actCol);
  const uint32_t kTxt = tft.color16to24(txtCol);
  const uint32_t kWht = tft.color16to24(th.text);

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  spr.fillCircle(c, c, 45, kBg);

  /* LovyanGFX fillArc uses screen degrees (0=right, 90=bottom CW):
   * math 220° = screen 140°, math -40° = screen 40° (sweep 260° CW -> 140°..400°) */
  spr.fillArc(c, c, 44, 38, 140.0f, 400.0f, kTrk);
  const float gFrac = isN ? 1.0f : constrain((float)gear / 6.0f, 0.0f, 1.0f);
  const float endScr = 140.0f + 260.0f * gFrac;
  spr.fillArc(c, c, 44, 38, 140.0f, endScr, kAct);

  /* Tip bead */
  const float tipRad = endScr * kDegToRad;
  const int bx = c + (int)lroundf(cosf(tipRad) * 41.0f);
  const int by = c + (int)lroundf(sinf(tipRad) * 41.0f);
  spr.fillCircle(bx, by, 4, kWht);

  char gbuf[2];
  formatGearStr(gear, gbuf);
  spr.setTextSize(0.62f * tl.gearMul);
  spr.setTextColor(kTxt, kBg);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, c, c - 4);

  spr.unloadFont();
  spr.setFont(&fonts::Font0);
  spr.setTextSize(1.0f);
  spr.setTextColor(tft.color16to24(th.dim), kBg);
  spr.drawString("GEAR", c, c + 24);
  spr.loadFont(sp->largeVlw);

  spr.pushSprite(&tft, clampPos(266 - c + tl.gearDx, 94),
                 clampPos(176 - c + tl.gearDy, 94));
}

static bool updatePods(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                       float spdAnim, bool cut, uint8_t cutPhase,
                       uint8_t recPulse, bool force) {
  (void)recPulse;
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_PODS);
  const SmoothFontPair *sp = themeSmoothFonts();

  /* Top outer RPM arc (162° -> 18° CW, 144° sweep) with white bead */
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);
  if (g_ui.showArc) {
    const GradArcCfg rpmArc = {164, 156, 162.0f, 144.0f, false, 48,
                               th.track, th.ok, th.ok, th.warn, th.err, true, true};
    const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
    const uint16_t rpmW = (uint16_t)lroundf(rpmFrac * (float)rpmArc.steps);
    drawGradArcDelta(tft, rpmArc, g_lastRpmW, rpmW, cut, cutPhase,
                     force || cutChanged);
    g_lastRpmW = (int)rpmW;
  }

  /* Bottom outer Speed arc (-135° -> -45° CCW, 90° sweep) */
  if (g_ui.showSpdArc) {
    const GradArcCfg spdArc = {164, 158, -135.0f, 90.0f, true, 32,
                               th.track, uiColorLerp565(th.ok, th.accent, 60),
                               th.ok, th.ok,
                               uiColorLerp565(th.ok, th.text, 90), true, true};
    const float spdFrac = constrain(spdAnim / (float)max(20, g_ui.spdMax), 0.0f, 1.0f);
    const uint16_t spdW = (uint16_t)lroundf(spdFrac * (float)spdArc.steps);
    drawGradArcDelta(tft, spdArc, g_lastSpdW, spdW, false, 0, force);
    g_lastSpdW = (int)spdW;
  }

  /* Main Speed capsule tint + speed digits */
  const ThemeLayout tlPods = themeLayout(THEME_PIXEL_PODS);
  const uint16_t spdBg = cut ? uiColorLerp565(th.bg, th.err, 50) : th.surface;
  if (g_ui.showSpeed) {
    const int16_t sx = clampPos(36 + tlPods.spdDx, 174);
    const int16_t sy = clampPos(128 + tlPods.spdDy, 96);
    if (cut != g_lastCut) {
      tft.fillRoundRect(sx, sy, 174, 96, 46, spdBg);
      if (g_ui.fmtSpd[0] == 0) {
        drawTinyLabel(tft, sx + 87, sy + 82, "KM/H", cut ? th.err : th.ok, spdBg);
      }
    }
    if (cutChanged) {
      const uint16_t bCol =
          cut ? uiColorLerp565(th.err, th.text,
                               (uint8_t)(cutPhase == 0 ? 160 : 0))
              : th.bg;
      tft.drawRoundRect(sx, sy, 174, 96, 46, cut ? bCol : spdBg);
    }
    const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
    if (force || spdInt != g_lastSpdNum || cut != g_lastCut) {
      char sbuf[28];
      buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
      paintSprText(tft, g_spdSpr, clampPos(sx + 22, 130), clampPos(sy + 12, 62),
                   130, 62, sp->largeVlw, 1.02f * tlPods.spdMul, sbuf,
                   cut ? uiColorLerp565(th.err, th.text, 140) : th.text, spdBg);
      g_lastSpdNum = spdInt;
    }
  }

  /* Top RPM readout */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d RPM", rpmShown, snap, rbuf, sizeof(rbuf));
    const ThemeLayout tl = themeLayout(THEME_PIXEL_PODS);
    paintSprText(tft, g_smallSpr, clampPos(UI_CX - 76 + tl.rpmDx, 152),
                 clampPos(58 + tl.rpmDy, 24), 152, 24, sp->smallVlw,
                 0.78f * tl.rpmMul, rbuf, cut ? th.err : th.ok, th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Right Circular Gear Pod */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cut != g_lastCut)) {
    drawPodsGearRing(tft, snap.gear, cut, g_gearAnimTick);
  }

  /* Bottom Widget Pill */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        nullptr, 0, wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const ThemeLayout tl = themeLayout(THEME_PIXEL_PODS);
      paintSprText(tft, g_widSpr, clampPos(106 + tl.widDx, 96),
                   clampPos(263 + tl.widDy, 24), 96, 24, sp->smallVlw,
                   0.72f * tl.widMul, wbuf, wcol, th.surface);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }

  /* Bottom HB circular pod */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const ThemeLayout tl = themeLayout(THEME_PIXEL_PODS);
    const int16_t hbx = clampPos(238 + tl.hbDx - 19, 38) + 19;
    const int16_t hby = clampPos(275 + tl.hbDy - 19, 38) + 19;
    const uint16_t hbBg =
        snap.hb ? uiColorLerp565(th.surface, th.hb, 58) : th.surface;
    tft.fillCircle(hbx, hby, 19, hbBg);
    uiDrawIconHighBeam(tft, hbx, hby,
                       snap.hb ? th.hb : uiColorLerp565(th.surface, th.dim, 90),
                       hbBg);
  }
  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 4: RALLY HORIZON ==================== */
static void drawRallyChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_RALLY_HORIZON);
  const ThemeLayout tl = themeLayout(THEME_RALLY_HORIZON);
  tft.fillScreen(th.bg);
  if (g_ui.showOuterRing) {
    tft.drawCircle(UI_CX, UI_CY, UI_RING_R, th.ring);
  }

  /* Scale numbers 2, 4, 6, 8, 10 */
  if (g_ui.showArc) {
    for (int k = 2; k <= 10; k += 2) {
      const float deg = 180.0f - ((float)k / 12.0f) * 180.0f;
      int16_t tx, ty;
      polarPt(118.0f, deg, tx, ty);
      char kbuf[4];
      snprintf(kbuf, sizeof(kbuf), "%d", k);
      drawTinyLabel(tft, tx, ty, kbuf, (k >= 10) ? th.err : th.dim, th.bg);
    }
  }
  if (g_ui.showSpeed && g_ui.fmtSpd[0] == 0) {
    drawTinyLabel(tft, clampPos(198 + tl.spdDx - 28, 28) + 28,
                  clampPos(232 + tl.spdDy - 5, 10) + 5, "KM/H", th.dim, th.bg,
                  lgfx::middle_right);
  }

  /* Crisp horizon line */
  tft.drawFastHLine(54, 254, 252, th.border);
  if (g_ui.showRpm && g_ui.fmtRpm[0] == 0) {
    drawTinyLabel(tft, clampPos(274 + tl.rpmDx - 24, 24) + 24,
                  clampPos(302 + tl.rpmDy - 5, 10) + 5, "RPM", th.dim, th.bg,
                  lgfx::middle_right);
  }
}

static void drawRallySegment(Tft &tft, int i, bool lit, bool cut,
                             uint8_t cutPhase) {
  static constexpr int kSegs = 24;
  static constexpr float kGap = 2.2f;
  static constexpr float kSegSw = (180.0f - (kSegs - 1) * kGap) / (float)kSegs;
  const float a0 = 180.0f - (float)i * (kSegSw + kGap);
  const float a1 = a0 - kSegSw;
  const float t = (float)(i + 1) / (float)kSegs;

  const ThemeStyle th = uiThemeStyle(THEME_RALLY_HORIZON);
  uint16_t col = th.track;
  if (lit) {
    if (cut) {
      col = (cutPhase == 0) ? th.text : th.err;
    } else if (t > 0.83f) {
      col = th.err;
    } else if (t > 0.65f) {
      col = uiColorLerp565(th.accent, th.err, 80);
    } else {
      col = uiColorLerp565(th.warn, th.accent,
                           (uint8_t)(t / 0.65f * 255.0f));
    }
  }
  const int extra = (i * 5) / kSegs;
  arcFillSpanAt(tft, 160 + extra, 136, a0, a1, col);
}

static void drawRallyGearBadge(Tft &tft, int gear, bool cut, uint8_t animTick) {
  const ThemeStyle th = uiThemeStyle(THEME_RALLY_HORIZON);
  const ThemeLayout tl = themeLayout(THEME_RALLY_HORIZON);
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool isN = (gear == 0);
  const uint16_t baseCol =
      isN ? uiColorLerp565(th.hb, th.accent, 60) : (cut ? th.err : th.accent);
  const uint16_t fillCol =
      (animTick > 0)
          ? uiColorLerp565(baseCol, th.text, (uint8_t)(animTick * 22u))
          : baseCol;

  if (!ensureThemeSpr(tft, g_gearSpr, 60, 88, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(th.bg);
  const uint32_t kFill = tft.color16to24(fillCol);
  const uint32_t kInk = tft.color16to24(th.bg);
  const uint8_t r = (th.cardRadius + 4 > 20) ? 20 : (uint8_t)(th.cardRadius + 4);

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  spr.fillRoundRect(0, 0, 60, 88, r, kFill);

  char gbuf[2];
  formatGearStr(gear, gbuf);
  spr.setTextSize(0.82f * tl.gearMul);
  spr.setTextColor(kInk, kFill);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, 30, 38);

  spr.unloadFont();
  spr.setFont(&fonts::Font0);
  spr.setTextSize(1.0f);
  spr.setTextColor(kInk, kFill);
  spr.drawString(isN ? "NEUT" : "GEAR", 30, 74);
  spr.loadFont(sp->largeVlw);

  spr.pushSprite(&tft, clampPos(232 + tl.gearDx, 60),
                 clampPos(140 + tl.gearDy, 88));
}

static bool updateRally(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                        float spdAnim, bool cut, uint8_t cutPhase,
                        uint8_t recPulse, bool force) {
  (void)recPulse;
  const ThemeStyle th = uiThemeStyle(THEME_RALLY_HORIZON);
  const SmoothFontPair *sp = themeSmoothFonts();

  static constexpr int kSegs = 24;
  const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
  const int litCnt = (int)lroundf(rpmFrac * (float)kSegs);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);

  if (g_ui.showArc) {
    if (force || g_lastRpmW < 0 || cutChanged) {
      for (int i = 0; i < kSegs; i++) {
        drawRallySegment(tft, i, i < litCnt, cut, cutPhase);
      }
    } else if (litCnt != g_lastRpmW) {
      const int lo = min(litCnt, g_lastRpmW);
      const int hi = max(litCnt, g_lastRpmW);
      for (int i = lo; i < hi; i++) {
        drawRallySegment(tft, i, i < litCnt, cut, cutPhase);
      }
    }
    g_lastRpmW = litCnt;
  }

  /* Top shift-light halo bar */
  const int haloState = cut ? (cutPhase == 0 ? 3 : 2) : (rpmFrac > 0.82f ? 1 : 0);
  if (g_ui.showArc && (force || haloState != g_lastSpdW)) {
    const uint16_t hCol =
        (haloState == 3)
            ? th.text
            : (haloState == 2 ? th.err : (haloState == 1 ? th.accent : th.bg));
    arcFillSpanAt(tft, 174, 170, 120.0f, 60.0f, hCol);
    g_lastSpdW = haloState;
  }

  /* Left giant speed */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    const ThemeLayout tl = themeLayout(THEME_RALLY_HORIZON);
    paintSprText(tft, g_spdSpr, clampPos(48 + tl.spdDx, 168),
                 clampPos(144 + tl.spdDy, 80), 168, 80, sp->largeVlw,
                 1.30f * tl.spdMul, sbuf, th.text, th.bg, lgfx::middle_right, 4);
    g_lastSpdNum = spdInt;
  }

  /* Right vertical gear badge */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cut != g_lastCut)) {
    drawRallyGearBadge(tft, snap.gear, cut, g_gearAnimTick);
  }

  /* Bottom right RPM */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d", rpmShown, snap, rbuf, sizeof(rbuf));
    const ThemeLayout tl = themeLayout(THEME_RALLY_HORIZON);
    paintSprText(tft, g_smallSpr, clampPos(176 + tl.rpmDx, 100),
                 clampPos(270 + tl.rpmDy, 24), 100, 24, sp->smallVlw,
                 0.82f * tl.rpmMul, rbuf, cut ? th.err : th.ok, th.bg,
                 lgfx::middle_right, 2);
    g_lastRpmNum = rpmShown;
  }

  /* Bottom left Widget */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    char wlbl[12];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        wlbl, sizeof(wlbl), wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const ThemeLayout tl = themeLayout(THEME_RALLY_HORIZON);
      const int16_t wx = clampPos(80 + tl.widDx, 98);
      const int16_t wy = clampPos(270 + tl.widDy, 24);
      paintSprText(tft, g_widSpr, wx, wy, 98, 24, sp->smallVlw,
                   0.80f * tl.widMul, wbuf, wcol, th.bg, lgfx::middle_left, 2);
      const int16_t ly = clampPos(296 + tl.widDy, 12);
      tft.fillRect(wx, ly, 86, 12, th.bg);
      drawTinyLabel(tft, wx + 2, ly + 6, wlbl, th.dim, th.bg, lgfx::middle_left);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }

  /* Bottom center HB pill */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const ThemeLayout tl = themeLayout(THEME_RALLY_HORIZON);
    const int16_t px = clampPos(UI_CX - 22 + tl.hbDx, 44);
    const int16_t py = clampPos(306 + tl.hbDy, 24);
    const uint16_t pillBg =
        snap.hb ? uiColorLerp565(th.surface, th.hb, 62) : th.surface;
    tft.fillRoundRect(px, py, 44, 24, 12, pillBg);
    uiDrawIconHighBeam(tft, px + 22, py + 12,
                       snap.hb ? th.hb : uiColorLerp565(th.surface, th.dim, 90),
                       pillBg);
  }
  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 5: NEON SPLIT ==================== */
static void drawNeonChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_NEON_SPLIT);
  const ThemeLayout tl = themeLayout(THEME_NEON_SPLIT);
  tft.fillScreen(th.bg);
  uiThemeDrawBezelDecor(tft, THEME_NEON_SPLIT);
  if (g_ui.showRpm && g_ui.fmtRpm[0] == 0) {
    drawTinyLabel(tft, clampPos(UI_CX + tl.rpmDx - 12, 24) + 12,
                  clampPos(108 + tl.rpmDy - 5, 10) + 5, "RPM", th.dim, th.bg);
  }
  if (g_ui.showSpeed && g_ui.fmtSpd[0] == 0) {
    drawTinyLabel(tft, clampPos(262 + tl.spdDx, 28),
                  clampPos(194 + tl.spdDy - 5, 10) + 5, "KM/H", th.accent,
                  th.bg, lgfx::middle_left);
  }
}

static void drawNeonGearRing(Tft &tft, int gear, bool cut, uint8_t animTick) {
  const ThemeStyle th = uiThemeStyle(THEME_NEON_SPLIT);
  const ThemeLayout tl = themeLayout(THEME_NEON_SPLIT);
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool isN = (gear == 0);
  const uint16_t baseCol = isN ? th.accent : (cut ? th.err : th.ok);
  const uint16_t ringCol =
      (animTick > 0)
          ? uiColorLerp565(baseCol, th.text, (uint8_t)(animTick * 28u))
          : baseCol;

  const uint16_t haloCol = uiColorLerp565(th.bg, baseCol, 70);

  const uint16_t sz = (uint16_t)constrain((int)lroundf(58.0f * tl.gearMul), 36, 94);
  const int c = (int)(sz / 2);
  if (!ensureThemeSpr(tft, g_gearSpr, sz, sz, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(th.bg);
  const uint32_t kHalo = tft.color16to24(haloCol);
  const uint32_t kRing = tft.color16to24(ringCol);
  const uint32_t kWht = tft.color16to24(th.text);

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  const int rHalo = max(12, c - 2);
  const int rRing = max(9, rHalo - 3);
  const int rIn = max(6, rRing - (animTick > 0 ? 4 : 3));
  spr.fillCircle(c, c, rHalo, kHalo);
  spr.fillCircle(c, c, rRing, kRing);
  spr.fillCircle(c, c, rIn, kBlk);

  char gbuf[2];
  formatGearStr(gear, gbuf);
  spr.setTextSize(0.54f * tl.gearMul);
  spr.setTextColor(kWht, kBlk);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, c, c + 1);
  spr.pushSprite(&tft, clampPos(132 - c + tl.gearDx, sz),
                 clampPos(256 - c + tl.gearDy, sz));
}

static bool updateNeon(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                       float spdAnim, bool cut, uint8_t cutPhase,
                       uint8_t recPulse, bool force) {
  (void)recPulse;
  const ThemeStyle th = uiThemeStyle(THEME_NEON_SPLIT);
  const SmoothFontPair *sp = themeSmoothFonts();

  /* Top broad 196° RPM arc (188° -> -8° CW) */
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);
  if (g_ui.showArc) {
    const GradArcCfg rpmArc = {161, 143, 188.0f, 196.0f, false, 56,
                               th.track, th.accent,
                               uiColorLerp565(th.accent, th.ok, 128),
                               th.warn, th.err, true, false};
    const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
    const uint16_t rpmW = (uint16_t)lroundf(rpmFrac * (float)rpmArc.steps);
    drawGradArcDelta(tft, rpmArc, g_lastRpmW, rpmW, cut, cutPhase,
                     force || cutChanged);
    g_lastRpmW = (int)rpmW;
  }

  /* Bottom 76° Speed arc (-128° -> -52° CCW) */
  if (g_ui.showSpdArc) {
    const GradArcCfg spdArc = {160, 144, -128.0f, 76.0f, true, 28,
                               th.track, uiColorLerp565(th.bg, th.accent, 140),
                               th.accent, th.accent,
                               uiColorLerp565(th.accent, th.text, 90), true, false};
    const float spdFrac = constrain(spdAnim / (float)max(20, g_ui.spdMax), 0.0f, 1.0f);
    const uint16_t spdW = (uint16_t)lroundf(spdFrac * (float)spdArc.steps);
    drawGradArcDelta(tft, spdArc, g_lastSpdW, spdW, false, 0, force);
    g_lastSpdW = (int)spdW;
  }

  /* Top RPM numeric */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d", rpmShown, snap, rbuf, sizeof(rbuf));
    const ThemeLayout tl = themeLayout(THEME_NEON_SPLIT);
    const uint16_t rw = (g_ui.fmtRpm[0] != 0) ? 168 : 108;
    paintSprText(tft, g_smallSpr, clampPos(UI_CX - (int16_t)(rw / 2) + tl.rpmDx, rw),
                 clampPos(78 + tl.rpmDy, 24), rw, 24, sp->smallVlw,
                 0.85f * tl.rpmMul, rbuf,
                 cut ? th.err : uiColorLerp565(th.ok, th.text, 90), th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Center Speed */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    const ThemeLayout tl = themeLayout(THEME_NEON_SPLIT);
    paintSprText(tft, g_spdSpr, clampPos(UI_CX - 86 + tl.spdDx, 162),
                 clampPos(174 - 40 + tl.spdDy, 80), 162, 80, sp->largeVlw,
                 1.25f * tl.spdMul, sbuf, th.text, th.bg);
    g_lastSpdNum = spdInt;
  }

  /* Bottom Gear neon ring */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cut != g_lastCut)) {
    drawNeonGearRing(tft, snap.gear, cut, g_gearAnimTick);
  }

  /* Bottom right Widget + HB status */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        nullptr, 0, wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const ThemeLayout tl = themeLayout(THEME_NEON_SPLIT);
      paintSprText(tft, g_widSpr, clampPos(170 + tl.widDx, 114),
                   clampPos(236 + tl.widDy, 24), 114, 24, sp->smallVlw,
                   0.78f * tl.widMul, wbuf, wcol, th.bg, lgfx::middle_left, 2);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }
  if (g_ui.showHb && (force || snap.hb != g_lastHb || snap.recActive != g_lastRec)) {
    const ThemeLayout tl = themeLayout(THEME_NEON_SPLIT);
    const int16_t hx = clampPos(172 + tl.hbDx, 108);
    const int16_t hy = clampPos(261 + tl.hbDy, 14);
    tft.fillRect(hx, hy, 108, 14, th.bg);
    const char *stTxt =
        snap.hb ? "HIGH BEAM ON" : (snap.recActive ? "REC TELEMETRY" : "ENDURO READY");
    const uint16_t stCol =
        snap.hb ? th.hb : (snap.recActive ? th.err : th.dim);
    drawTinyLabel(tft, hx, hy + 7, stTxt, stCol, th.bg, lgfx::middle_left);
  }
  return g_gearAnimTick > 0 || cut;
}

/* ==================== Shared 5x7 Pixel & Ndot Matrix Font ==================== */
struct BmpGlyph5x7 {
  char ch;
  uint8_t rows[7]; /* 5-bit rows, MSB = left pixel (bit 4) */
};

static const BmpGlyph5x7 kBmpFont5x7[] = {
    {'0', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F}},
    {'3', {0x0E, 0x11, 0x01, 0x06, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x0E, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x11, 0x0E}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
    {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}},
    {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}},
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
};

static const uint8_t *findBmpGlyph(char ch) {
  if (ch >= 'a' && ch <= 'z') {
    ch = (char)(ch - 'a' + 'A');
  }
  for (size_t i = 0; i < sizeof(kBmpFont5x7) / sizeof(kBmpFont5x7[0]); i++) {
    if (kBmpFont5x7[i].ch == ch) {
      return kBmpFont5x7[i].rows;
    }
  }
  return kBmpFont5x7[sizeof(kBmpFont5x7) / sizeof(kBmpFont5x7[0]) - 1].rows;
}

template <typename Canvas>
static void drawPixelBmpStr(Canvas &cv, int16_t x, int16_t y, const char *txt,
                            int16_t scale, uint32_t col,
                            bool shadow = false, uint32_t shadowCol = 0) {
  int16_t cx = x;
  for (const char *p = txt; *p; p++) {
    if (*p == ' ') {
      cx += scale * 3;
      continue;
    }
    const uint8_t *rows = findBmpGlyph(*p);
    const int16_t adv = (*p == '.' || *p == ':' || *p == '!') ? (scale * 4)
                                                               : (scale * 6);
    if (shadow) {
      const int16_t sh = max<int16_t>(2, scale / 3);
      for (int r = 0; r < 7; r++) {
        const uint8_t bits = rows[r];
        for (int c = 0; c < 5; c++) {
          if (bits & (0x10u >> c)) {
            cv.fillRect(cx + c * scale + sh, y + r * scale + sh, scale, scale,
                        shadowCol);
          }
        }
      }
    }
    for (int r = 0; r < 7; r++) {
      const uint8_t bits = rows[r];
      for (int c = 0; c < 5; c++) {
        if (bits & (0x10u >> c)) {
          cv.fillRect(cx + c * scale, y + r * scale, scale, scale, col);
        }
      }
    }
    cx += adv;
  }
}

static int16_t measurePixelBmpW(const char *txt, int16_t scale) {
  int16_t w = 0;
  for (const char *p = txt; *p; p++) {
    if (*p == ' ') {
      w += scale * 3;
    } else if (*p == '.' || *p == ':' || *p == '!') {
      w += scale * 4;
    } else {
      w += scale * 6;
    }
  }
  return (w > scale) ? (w - scale) : w;
}

template <typename Canvas>
static void drawNdotBmpStr(Canvas &cv, int16_t x, int16_t y, const char *txt,
                           int16_t pitch, int16_t dotR, uint32_t col) {
  int16_t cx = x;
  for (const char *p = txt; *p; p++) {
    if (*p == ' ') {
      cx += pitch * 3;
      continue;
    }
    const uint8_t *rows = findBmpGlyph(*p);
    const int16_t adv = (*p == '.' || *p == ':' || *p == '!') ? (pitch * 4)
                                                               : (pitch * 6);
    for (int r = 0; r < 7; r++) {
      const uint8_t bits = rows[r];
      for (int c = 0; c < 5; c++) {
        if (bits & (0x10u >> c)) {
          cv.fillCircle(cx + c * pitch + dotR, y + r * pitch + dotR, dotR, col);
        }
      }
    }
    cx += adv;
  }
}

static int16_t measureNdotBmpW(const char *txt, int16_t pitch, int16_t dotR) {
  int16_t w = 0;
  for (const char *p = txt; *p; p++) {
    if (*p == ' ') {
      w += pitch * 3;
    } else if (*p == '.' || *p == ':' || *p == '!') {
      w += pitch * 4;
    } else {
      w += pitch * 6;
    }
  }
  return (w > 0) ? (w - pitch * 2 + dotR * 2) : 0;
}

template <typename Canvas>
static void fillSteppedBox(Canvas &cv, int16_t x, int16_t y, int16_t w,
                           int16_t h, int16_t step, uint32_t col) {
  cv.fillRect(x + step, y, w - step * 2, h, col);
  cv.fillRect(x, y + step, w, h - step * 2, col);
}

/* ==================== THEME 6: PIXEL 8-BIT (NO ARCS) ==================== */
static void drawPixelRetroChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_RETRO);
  const ThemeLayout tl = themeLayout(THEME_PIXEL_RETRO);
  tft.fillScreen(th.bg);
  uiThemeDrawBezelDecor(tft, THEME_PIXEL_RETRO);

  /* KM/H crisp 8-bit label under speed */
  if (g_ui.showSpeed && g_ui.fmtSpd[0] == 0) {
    const int16_t kmhSc = (int16_t)constrain((int)lroundf(3.0f * tl.spdMul), 2, 5);
    const int16_t kmhW = measurePixelBmpW("KM/H", kmhSc);
    const int16_t kmhH = 7 * kmhSc;
    const int16_t baseSh = 7 * (int16_t)constrain((int)lroundf(12.0f * tl.spdMul), 5, 16);
    const int16_t sy = (int16_t)(172 - baseSh / 2) + tl.spdDy;
    const int16_t kx = clampPos((int16_t)(166 - kmhW / 2) + tl.spdDx, kmhW);
    const int16_t ky = clampPos(sy + baseSh + max<int16_t>(4, (int16_t)lroundf(8.0f * tl.spdMul)), kmhH);
    drawPixelBmpStr(tft, kx, ky, "KM/H", kmhSc, tft.color16to24(th.ok));
  }

  /* Horizontal square-pixel divider */
  for (int x = 58; x <= 298; x += 8) {
    tft.fillRect(x, 254, 4, 4, th.ok);
  }
}

static void drawPixelRpmSegment(Tft &tft, int idx, int warnIdx, int redIdx,
                                bool lit, bool cut, uint8_t cutPhase) {
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_RETRO);
  static constexpr int kSegW = 15;
  static constexpr int kSegH = 30;
  static constexpr int kGap = 4;
  static constexpr int kX0 = 49;
  static constexpr int kY0 = 82;
  uint16_t col = th.track;
  if (lit) {
    if (idx >= redIdx) {
      col = (cut && g_ui.cutOffEn && cutPhase == 0) ? th.text : th.err;
    } else if (idx >= warnIdx) {
      col = th.warn;
    } else {
      col = th.ok;
    }
  }
  tft.fillRect(kX0 + idx * (kSegW + kGap), kY0, kSegW, kSegH, col);
}

static void drawPixelGearBox(Tft &tft, int gear, bool cut, uint8_t cutPhase,
                             uint8_t animTick) {
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_RETRO);
  const ThemeLayout tl = themeLayout(THEME_PIXEL_RETRO);
  const bool isN = (gear == 0);
  uint16_t baseCol = isN ? th.accent : (cut ? th.err : th.ok);
  if (cut && cutPhase == 0) {
    baseCol = th.text;
  } else if (animTick > 0) {
    baseCol = uiColorLerp565(baseCol, th.text, (uint8_t)(animTick * 24u));
  }
  const uint16_t bw = (uint16_t)constrain((int)lroundf(96.0f * tl.gearMul), 48, 136);
  const uint16_t bh = (uint16_t)constrain((int)lroundf(116.0f * tl.gearMul), 58, 160);
  if (!ensureThemeSpr(tft, g_gearSpr, bw, bh, nullptr)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(th.bg);
  const uint32_t kFill = tft.color16to24(baseCol);

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  const int16_t step = (int16_t)constrain((int)lroundf(6.0f * tl.gearMul), 3, 10);
  fillSteppedBox(spr, 0, 0, (int16_t)bw, (int16_t)bh, step, kFill);

  char gbuf[2];
  formatGearStr(gear, gbuf);
  const int16_t gSc = (int16_t)constrain((int)lroundf(10.0f * tl.gearMul), 5, 14);
  const int16_t gw = measurePixelBmpW(gbuf, gSc);
  drawPixelBmpStr(spr, ((int16_t)bw - gw) / 2, (int16_t)(bh * 12 / 100), gbuf,
                  gSc, kBlk);

  const char *glbl = isN ? "NEUT" : "GEAR";
  const int16_t lSc = (int16_t)constrain((int)lroundf(2.0f * tl.gearMul), 1, 3);
  const int16_t lw = measurePixelBmpW(glbl, lSc);
  drawPixelBmpStr(spr, ((int16_t)bw - lw) / 2,
                  (int16_t)bh - 7 * lSc - (int16_t)(bh * 8 / 100), glbl, lSc,
                  kBlk);

  spr.pushSprite(&tft, clampPos(264 - (int16_t)(bw / 2) + tl.gearDx, bw),
                 clampPos(184 - (int16_t)(bh / 2) + tl.gearDy, bh));
}

static void drawPixelHeadlightBadge(Tft &tft, bool hbOn) {
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_RETRO);
  const uint16_t bgCol =
      hbOn ? uiColorLerp565(th.surface, th.hb, 58) : th.surface;
  const uint16_t fgCol = hbOn ? th.hb : uiColorLerp565(th.surface, th.dim, 88);
  const ThemeLayout tl = themeLayout(THEME_PIXEL_RETRO);
  const int16_t bx = clampPos(216 + tl.hbDx, 62);
  const int16_t by = clampPos(270 + tl.hbDy, 42);
  tft.fillRect(bx, by, 62, 42, th.bg);
  fillSteppedBox(tft, bx, by, 62, 42, 4, tft.color16to24(bgCol));
  tft.fillCircle(bx + 31, by + 21, 9, fgCol);
}

static bool updatePixelRetro(Tft &tft, const ClusterSnapshot &snap,
                             float rpmAnim, float spdAnim, bool cut,
                             uint8_t cutPhase, uint8_t recPulse, bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_RETRO);

  /* Top 14-segment horizontal square-pixel RPM bar (NO ARCS) */
  static constexpr int kSegs = 14;
  const float rpmMaxF = (float)max(100, g_ui.rpmMax);
  const float rpmFrac = constrain(rpmAnim / rpmMaxF, 0.0f, 1.0f);
  const int warnIdx =
      (int)lroundf(constrain((float)g_ui.rpmWarn / rpmMaxF, 0.48f, 0.72f) *
                   (float)kSegs);
  const int redIdx =
      max(warnIdx + 2,
          (int)lroundf(constrain((float)g_ui.rpmRed / rpmMaxF, 0.65f, 0.86f) *
                       (float)kSegs));
  const int litCnt = (int)lroundf(rpmFrac * (float)kSegs);
  const bool cutChanged =
      (cut != g_lastCut) || (cut && g_ui.cutOffEn && cutPhase != g_lastCutPhase);

  if (g_ui.showArc) {
    if (force || g_lastRpmW < 0 || cutChanged) {
      for (int i = 0; i < kSegs; i++) {
        drawPixelRpmSegment(tft, i, warnIdx, redIdx, i < litCnt, cut, cutPhase);
      }
    } else if (litCnt != g_lastRpmW) {
      const int lo = min(litCnt, g_lastRpmW);
      const int hi = max(litCnt, g_lastRpmW);
      for (int i = lo; i < hi; i++) {
        drawPixelRpmSegment(tft, i, warnIdx, redIdx, i < litCnt, cut, cutPhase);
      }
    }
    g_lastRpmW = litCnt;
  }

  /* Top numeric RPM + stepped-pixel REC dot */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut ||
                       snap.recActive != g_lastRec ||
                       (snap.recActive && recPulse != g_lastRecPulse))) {
    const ThemeLayout tl = themeLayout(THEME_PIXEL_RETRO);
    const int16_t numSc = (int16_t)constrain((int)lroundf(4.0f * tl.rpmMul), 2, 6);
    const int16_t lblSc = (int16_t)constrain((int)lroundf(3.0f * tl.rpmMul), 2, 5);
    const int16_t dotSz = (int16_t)constrain((int)lroundf(12.0f * tl.rpmMul), 6, 18);
    const uint16_t rw = (uint16_t)constrain((int)lroundf(220.0f * tl.rpmMul), 140, 290);
    const uint16_t rh = (uint16_t)max<int>(32, 7 * numSc + 6);
    if (ensureThemeSpr(tft, g_smallSpr, rw, rh, nullptr)) {
      tft.waitDMA();
      const uint32_t kBlk = tft.color16to24(th.bg);
      const uint32_t kNum = tft.color16to24(cut ? th.err : th.text);
      const uint32_t kLbl = tft.color16to24(th.dim);
      LGFX_Sprite &spr = g_smallSpr.spr;
      spr.fillSprite(kBlk);

      if (g_ui.fmtRpm[0] != 0) {
        char rbuf[28];
        buildRpmLabel("%d", rpmShown, snap, rbuf, sizeof(rbuf));
        int16_t sc = numSc;
        while (sc > 2 && measurePixelBmpW(rbuf, sc) > (int16_t)rw - 6) {
          sc--;
        }
        const int16_t tw = measurePixelBmpW(rbuf, sc);
        drawPixelBmpStr(spr, max<int16_t>(0, ((int16_t)rw - tw) / 2),
                        max<int16_t>(0, ((int16_t)rh - 7 * sc) / 2), rbuf, sc,
                        kNum);
      } else {
        char rbuf[12];
        snprintf(rbuf, sizeof(rbuf), "%d", rpmShown);
        const int16_t numW = measurePixelBmpW(rbuf, numSc);
        const int16_t lblW = measurePixelBmpW("RPM", lblSc);
        const int16_t totalW = numW + 10 + lblW + 10 + dotSz;
        const int16_t x0 = max<int16_t>(0, ((int16_t)rw - totalW) / 2);
        const int16_t y0 = max<int16_t>(0, ((int16_t)rh - 7 * numSc) / 2);

        drawPixelBmpStr(spr, x0, y0, rbuf, numSc, kNum);
        drawPixelBmpStr(spr, x0 + numW + 10, y0 + max<int16_t>(0, 7 * (numSc - lblSc)),
                        "RPM", lblSc, kLbl);

        const uint16_t recCol =
            snap.recActive
                ? ((recPulse < 2) ? th.err : uiColorLerp565(th.bg, th.err, 120))
                : th.track;
        fillSteppedBox(spr, x0 + numW + 10 + lblW + 10,
                       ((int16_t)rh - dotSz) / 2, dotSz, dotSz,
                       max<int16_t>(2, dotSz / 4), tft.color16to24(recCol));
      }
      spr.pushSprite(&tft, clampPos(UI_CX - (int16_t)(rw / 2) + tl.rpmDx, rw),
                     clampPos(56 - (int16_t)(rh / 2) + tl.rpmDy, rh));
    }
    g_lastRpmNum = rpmShown;
  }

  /* Center-left giant 8-bit Speed (constant sprite height prevents 99<->100 ghosting) */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    const ThemeLayout tl = themeLayout(THEME_PIXEL_RETRO);
    const int16_t maxSc = (int16_t)constrain((int)lroundf(12.0f * tl.spdMul), 5, 16);
    const uint16_t swBox = (uint16_t)constrain((int)lroundf(168.0f * tl.spdMul), 92, 224);
    const uint16_t shBox = (uint16_t)constrain(7 * maxSc + 10, 48, 124);
    int16_t sc = (spdInt >= 100)
                     ? (int16_t)constrain((int)lroundf(9.0f * tl.spdMul), 5, 16)
                     : maxSc;
    if (spdInt >= 100) {
      const int16_t fitSc = max<int16_t>(4, (int16_t)((swBox - 8) / 17));
      if (sc > fitSc) {
        sc = fitSc;
      }
    }
    if (ensureThemeSpr(tft, g_spdSpr, swBox, shBox, nullptr)) {
      tft.waitDMA();
      const uint32_t kBlk = tft.color16to24(th.bg);
      const uint32_t kWht = tft.color16to24(th.text);
      const uint32_t kShd =
          tft.color16to24(uiColorLerp565(th.bg, th.ok, 62));
      LGFX_Sprite &spr = g_spdSpr.spr;
      spr.fillSprite(kBlk);

      char sbuf[28];
      buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
      while (sc > 3 && measurePixelBmpW(sbuf, sc) > (int16_t)swBox - 6) {
        sc--;
      }
      const int16_t sw = measurePixelBmpW(sbuf, sc);
      const int16_t sh = 7 * sc;
      const int16_t sx = max<int16_t>(2, ((int16_t)swBox - sw) / 2);
      const int16_t sy = max<int16_t>(2, ((int16_t)shBox - sh) / 2);
      drawPixelBmpStr(spr, sx, sy, sbuf, sc, kWht, true, kShd);
      spr.pushSprite(&tft, clampPos(122 - (int16_t)(swBox / 2) + tl.spdDx, swBox),
                     clampPos(172 - (int16_t)(shBox / 2) + tl.spdDy, shBox));
    }
    g_lastSpdNum = spdInt;
  }

  /* Center-right giant stepped-corner Gear block */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cutChanged)) {
    drawPixelGearBox(tft, snap.gear, cut, cutPhase, g_gearAnimTick);
  }

  /* Bottom-left 8-bit Widget */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        nullptr, 0, wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const ThemeLayout tl = themeLayout(THEME_PIXEL_RETRO);
      const int16_t maxWSc = (int16_t)constrain((int)lroundf(3.0f * tl.widMul), 1, 5);
      const int16_t baseSc = (strlen(wbuf) <= 7) ? 3 : 2;
      int16_t sc = (int16_t)constrain((int)lroundf((float)baseSc * tl.widMul), 1, 5);
      const uint16_t wwBox = (uint16_t)constrain((int)lroundf(144.0f * tl.widMul), 84, 210);
      const uint16_t whBox = (uint16_t)constrain(7 * maxWSc + 10, 24, 48);
      while (sc > 1 && measurePixelBmpW(wbuf, sc) > (int16_t)wwBox - 6) {
        sc--;
      }
      if (ensureThemeSpr(tft, g_widSpr, wwBox, whBox, nullptr)) {
        tft.waitDMA();
        const uint32_t kBlk = tft.color16to24(th.bg);
        const uint32_t kCol = tft.color16to24(wcol);
        LGFX_Sprite &spr = g_widSpr.spr;
        spr.fillSprite(kBlk);
        const int16_t ww = measurePixelBmpW(wbuf, sc);
        const int16_t wh = 7 * sc;
        const int16_t wx = max<int16_t>(2, ((int16_t)wwBox - ww) / 2);
        drawPixelBmpStr(spr, wx, ((int16_t)whBox - wh) / 2, wbuf, sc, kCol);
        spr.pushSprite(&tft, clampPos(136 - (int16_t)(wwBox / 2) + tl.widDx, wwBox),
                       clampPos(291 - (int16_t)(whBox / 2) + tl.widDy, whBox));
      }
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }

  /* Bottom-right sharp pixel High-Beam badge */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    drawPixelHeadlightBadge(tft, snap.hb);
  }

  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 7: NOTHING GLYPH XL ==================== */
/* Draws one circle-conforming Nothing OS lower card using clip-aware integer-first SDF
 * with smooth-max corner fillets where the card meets the outer circular bezel. */
static void drawNothingCurvedCard(Tft &tft, int x0, int y0, int x1, int y1,
                                  float cornerR, float outerClipR,
                                  uint16_t fillCol, uint16_t borderCol,
                                  uint16_t bgCol) {
  const int w = x1 - x0 + 1;
  if (w <= 0 || w > UI_SIZE) {
    return;
  }
  int32_t clipX = 0, clipY = 0, clipW = UI_SIZE, clipH = UI_SIZE;
  tft.getClipRect(&clipX, &clipY, &clipW, &clipH);
  const int yStart = max(y0, (int)clipY);
  const int yEnd = min(y1, (int)(clipY + clipH - 1));
  if (yStart > yEnd) {
    return;
  }

  const lgfx::swap565_t fSw = toSwap565(fillCol);
  const lgfx::swap565_t bSw = toSwap565(borderCol);
  const lgfx::swap565_t bgSw = toSwap565(bgCol);
  const float cr = constrain(cornerR, 2.0f, 22.0f);
  const float kSmooth = max(4.0f, cr * 1.45f);
  const float invK = 1.0f / kSmooth;
  const int cx2 = x0 + x1;
  const int cy2 = y0 + y1;
  const int r2 = (int)lroundf(cr * 2.0f);
  const int hx2 = (x1 - x0) - r2;
  const int hy2 = (y1 - y0) - r2;
  const float rIn = outerClipR - kSmooth - 2.0f;
  const int rInSq = (rIn > 0.0f) ? (int)(rIn * rIn) : 0;
  const int rOutSq = (int)((outerClipR + 1.0f) * (outerClipR + 1.0f));
  uint8_t bufIdx = 0;

  for (int y = yStart; y <= yEnd; y++) {
    lgfx::swap565_t *row = g_arcLineBuf[bufIdx];
    const int dy = y - UI_CY;
    const int dySq = dy * dy;
    const int qy2 = abs(y * 2 - cy2) - hy2;
    const int qy2Sq = (qy2 > 0) ? (qy2 * qy2) : 0;
    for (int i = 0; i < w; i++) {
      const int x = x0 + i;
      const int dx = x - UI_CX;
      const int distSq = dx * dx + dySq;
      if (distSq > rOutSq) {
        row[i] = bgSw;
        continue;
      }
      const int qx2 = abs(x * 2 - cx2) - hx2;
      float dBox;
      if (qx2 <= 0 || qy2 <= 0) {
        const int dBox2 = ((qx2 > qy2) ? qx2 : qy2) - r2;
        if (dBox2 > 0) {
          row[i] = bgSw;
          continue;
        }
        if (distSq < rInSq) {
          row[i] = (dBox2 <= -4) ? fSw : bSw;
          continue;
        }
        dBox = 0.5f * (float)dBox2;
      } else {
        dBox = 0.5f * sqrtf((float)(qx2 * qx2 + qy2Sq)) - cr;
        if (dBox > 0.3f) {
          row[i] = bgSw;
          continue;
        }
        if (distSq < rInSq) {
          row[i] = (dBox <= -1.6f) ? fSw : bSw;
          continue;
        }
      }
      const float dCirc = sqrtf((float)distSq) - outerClipR;
      const float diff = fabsf(dCirc - dBox);
      float d = (dCirc > dBox) ? dCirc : dBox;
      if (diff < kSmooth) {
        const float h = (kSmooth - diff) * invK;
        d += h * h * kSmooth * 0.25f;
      }
      row[i] = (d <= -1.6f) ? fSw : (d <= 0.3f) ? bSw : bgSw;
    }
    tft.pushImageDMA(x0, y, w, 1, row);
    bufIdx ^= 1u;
  }
  tft.waitDMA();
}

static void drawNothingChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_GLYPH);
  tft.fillScreen(th.bg);
  uiThemeDrawBezelDecor(tft, THEME_NOTHING_GLYPH);

  /* Full-width dotted hairline separator */
  for (int x = 36; x <= 324; x += 8) {
    tft.fillCircle(x, 224, 1, th.border);
  }

  /* Two mirror-symmetric circle-conforming Nothing OS bottom cards (no outer kink) */
  const float cardR = (float)th.cardRadius;
  drawNothingCurvedCard(tft, 14, 234, 174, 354, cardR, 168.0f, th.surface,
                        th.border, th.bg);
  drawNothingCurvedCard(tft, 186, 234, 346, 354, cardR, 168.0f, th.surface,
                        th.border, th.bg);

  /* Static GEAR label inside left card (optional via showGearLbl) */
  if (g_ui.showGear && g_ui.showGearLbl) {
    tft.loadFont(getUiSmoothSmallFont());
    tft.setTextSize(0.62f);
    tft.setTextColor((uint16_t)th.dim, (uint16_t)th.surface);
    tft.setTextDatum(lgfx::middle_left);
    tft.drawString("GEAR", 56, 252);
    tft.unloadFont();
  }
}

static void drawNothingGlyphCol(Tft &tft, int colIdx, int totalCols, int redCol,
                                bool lit, bool cut, uint8_t cutPhase) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_GLYPH);
  const float deg =
      190.0f - ((float)colIdx / (float)(totalCols - 1)) * 200.0f;
  uint16_t col = th.track;
  if (lit) {
    if (colIdx >= redCol) {
      col = (cut && g_ui.cutOffEn && cutPhase == 0) ? th.text : th.err;
    } else {
      col = th.ok;
    }
  }
  static constexpr float kRows[3] = {145.0f, 156.0f, 167.0f};
  for (uint8_t r = 0; r < 3; r++) {
    int16_t px, py;
    polarPt(kRows[r], deg, px, py);
    tft.fillCircle(px, py, 4, col);
  }
}

static void drawNothingGearNdot(Tft &tft, int gear, bool cut, uint8_t cutPhase,
                                uint8_t animTick) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_GLYPH);
  const ThemeLayout tl = themeLayout(THEME_NOTHING_GLYPH);

  uint16_t glyphCol = th.text;
  if (cut && cutPhase != 0) {
    glyphCol = th.err;
  } else if (animTick > 0) {
    glyphCol = uiColorLerp565(th.text, th.accent, (uint8_t)(animTick * 24u));
  }

  const int16_t gPitch = (int16_t)constrain((int)lroundf(7.0f * tl.gearMul), 4, 11);
  const int16_t gDotR = (int16_t)constrain((int)lroundf(3.0f * tl.gearMul), 2, 5);
  const uint16_t gwBox = (uint16_t)constrain(5 * gPitch + gDotR * 2 + 6, 32, 72);
  const uint16_t ghBox = (uint16_t)constrain(6 * gPitch + gDotR * 2 + 6, 36, 80);
  if (!ensureThemeSpr(tft, g_gearSpr, gwBox, ghBox, nullptr)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kSurf = tft.color16to24(th.surface);
  const uint32_t kCol = tft.color16to24(glyphCol);
  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kSurf);

  char gbuf[2];
  formatGearStr(gear, gbuf);
  const int16_t gw = measureNdotBmpW(gbuf, gPitch, gDotR);
  const int16_t gh = 6 * gPitch + gDotR * 2;
  drawNdotBmpStr(spr, ((int16_t)gwBox - gw) / 2, ((int16_t)ghBox - gh) / 2,
                 gbuf, gPitch, gDotR, kCol);
  const int16_t gearCy = g_ui.showGearLbl ? 296 : 286;
  spr.pushSprite(&tft, clampPos(124 - (int16_t)(gwBox / 2) + tl.gearDx, gwBox),
                 clampPos(gearCy - (int16_t)(ghBox / 2) + tl.gearDy, ghBox));
}

static bool updateNothing(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                          float spdAnim, bool cut, uint8_t cutPhase,
                          uint8_t recPulse, bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_GLYPH);
  const SmoothFontPair *sp = themeSmoothFonts();

  /* Top 3-row Glyph LED dot-matrix RPM arch */
  static constexpr int kCols = 36;
  const float rpmMaxF = (float)max(100, g_ui.rpmMax);
  const float rpmFrac = constrain(rpmAnim / rpmMaxF, 0.0f, 1.0f);
  const float redFrac = constrain((float)g_ui.rpmRed / rpmMaxF, 0.65f, 0.88f);
  const int redCol = (int)lroundf(redFrac * (float)kCols);
  const int litCnt = (int)lroundf(rpmFrac * (float)kCols);
  const bool cutChanged =
      (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);

  if (g_ui.showArc) {
    if (force || g_lastRpmW < 0 || cutChanged) {
      for (int i = 0; i < kCols; i++) {
        drawNothingGlyphCol(tft, i, kCols, redCol, i < litCnt, cut, cutPhase);
      }
    } else if (litCnt != g_lastRpmW) {
      const int lo = min(litCnt, g_lastRpmW);
      const int hi = max(litCnt, g_lastRpmW);
      for (int i = lo; i < hi; i++) {
        drawNothingGlyphCol(tft, i, kCols, redCol, i < litCnt, cut, cutPhase);
      }
    }
    g_lastRpmW = litCnt;
  }

  /* Upper RPM numeric in Nothing Ndot dot-matrix glyphs (supports custom text template) */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    const ThemeLayout tl = themeLayout(THEME_NOTHING_GLYPH);
    const int16_t maxRPitch = (int16_t)constrain((int)lroundf(4.0f * tl.rpmMul), 2, 7);
    const int16_t maxRDotR = (int16_t)constrain((int)lroundf(1.0f * tl.rpmMul), 1, 3);
    const uint16_t rw = (uint16_t)constrain((int)lroundf(216.0f * tl.rpmMul), 132, 276);
    const uint16_t rh = (uint16_t)constrain(6 * maxRPitch + maxRDotR * 2 + 6, 20, 52);
    char rbuf[28];
    buildRpmLabel("%d RPM", rpmShown, snap, rbuf, sizeof(rbuf));
    int16_t rPitch = maxRPitch;
    int16_t rDotR = maxRDotR;
    while (rPitch > 2 && measureNdotBmpW(rbuf, rPitch, rDotR) > (int16_t)rw - 6) {
      rPitch--;
      rDotR = max<int16_t>(1, (int16_t)((rPitch * 35) / 100));
    }
    if (ensureThemeSpr(tft, g_smallSpr, rw, rh, nullptr)) {
      tft.waitDMA();
      const uint32_t kBlk = tft.color16to24(th.bg);
      const uint32_t kTxt =
          tft.color16to24(cut ? th.err : uiColorLerp565(th.dim, th.text, 150));
      LGFX_Sprite &spr = g_smallSpr.spr;
      spr.fillSprite(kBlk);
      const int16_t tw = measureNdotBmpW(rbuf, rPitch, rDotR);
      const int16_t thPx = 6 * rPitch + rDotR * 2;
      const int16_t rx = max<int16_t>(2, ((int16_t)rw - tw) / 2);
      const int16_t ry = max<int16_t>(2, ((int16_t)rh - thPx) / 2);
      drawNdotBmpStr(spr, rx, ry, rbuf, rPitch, rDotR, kTxt);
      spr.pushSprite(&tft, clampPos(UI_CX - (int16_t)(rw / 2) + tl.rpmDx, rw),
                     clampPos(102 - (int16_t)(rh / 2) + tl.rpmDy, rh));
    }
    g_lastRpmNum = rpmShown;
  }

  /* Center MASSIVE Ndot circular-dot-matrix Speed (wide 236px box fits 3 digits at full size) */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    const ThemeLayout tl = themeLayout(THEME_NOTHING_GLYPH);
    const int16_t maxPitch = (int16_t)constrain((int)lroundf(13.0f * tl.spdMul), 6, 17);
    const int16_t maxDotR = (int16_t)constrain((int)lroundf(5.0f * tl.spdMul), 2, 7);
    const uint16_t swBox = (uint16_t)constrain((int)lroundf(236.0f * tl.spdMul), 116, 268);
    const uint16_t shBox = (uint16_t)constrain(6 * maxPitch + maxDotR * 2 + 8, 52, 122);
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    int16_t pitch = maxPitch;
    int16_t dotR = maxDotR;
    while (pitch > 4 && measureNdotBmpW(sbuf, pitch, dotR) > (int16_t)swBox - 6) {
      pitch--;
      dotR = max<int16_t>(2, (int16_t)((pitch * 4) / 10));
    }
    if (ensureThemeSpr(tft, g_spdSpr, swBox, shBox, nullptr)) {
      tft.waitDMA();
      const uint32_t kBlk = tft.color16to24(th.bg);
      const uint32_t kWht = tft.color16to24(th.text);
      LGFX_Sprite &spr = g_spdSpr.spr;
      spr.fillSprite(kBlk);

      const int16_t sw = measureNdotBmpW(sbuf, pitch, dotR);
      const int16_t sh = 6 * pitch + dotR * 2;
      const int16_t sx = max<int16_t>(2, ((int16_t)swBox - sw) / 2);
      const int16_t sy = max<int16_t>(2, ((int16_t)shBox - sh) / 2);
      drawNdotBmpStr(spr, sx, sy, sbuf, pitch, dotR, kWht);
      spr.pushSprite(&tft, clampPos(UI_CX - (int16_t)(swBox / 2) + tl.spdDx, swBox),
                     clampPos(167 - (int16_t)(shBox / 2) + tl.spdDy, shBox));
    }
    g_lastSpdNum = spdInt;
  }

  /* Bottom-left Gear card Ndot digit + red dot */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cutChanged)) {
    drawNothingGearNdot(tft, snap.gear, cut, cutPhase, g_gearAnimTick);
  }

  /* Bottom-right Telemetry card: Widget + REC + HB */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    char wlbl[12];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        wlbl, sizeof(wlbl), wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    const uint16_t valCol = (wcol == th.err) ? th.err : th.text;
    if (force || valCol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const ThemeLayout tl = themeLayout(THEME_NOTHING_GLYPH);
      if (g_ui.showWidLbl) {
        const char *shortLbl =
            (strcmp(wlbl, "MOTO HRS") == 0) ? "HOURS" : wlbl;
        const int16_t lx = clampPos(198 + tl.widDx, 80);
        const int16_t ly = clampPos(243 + tl.widDy, 18);
        tft.fillRect(lx, ly, 80, 18, th.surface);
        tft.loadFont(getUiSmoothSmallFont());
        tft.setTextSize(0.62f);
        tft.setTextColor((uint16_t)th.dim, (uint16_t)th.surface);
        tft.setTextDatum(lgfx::middle_left);
        tft.drawString(shortLbl, lx, ly + 9);
        tft.unloadFont();
      }

      const int16_t widTop = g_ui.showWidLbl ? 272 : (g_ui.showHb ? 260 : 274);
      paintSprText(tft, g_widSpr, clampPos(198 + tl.widDx, 102),
                   clampPos(widTop + tl.widDy, 26), 102, 26, sp->smallVlw,
                   0.94f * tl.widMul, wbuf, valCol, th.surface,
                   lgfx::middle_left, 0);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = valCol;
    }
  }

  /* HB circle indicator aligned on the x=198 content axis inside right card */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const ThemeLayout tl = themeLayout(THEME_NOTHING_GLYPH);
    const int16_t hbx = clampPos(206 + tl.hbDx - 12, 24) + 12;
    const int16_t hby = clampPos(319 + tl.hbDy - 12, 24) + 12;
    tft.fillRect(hbx - 12, hby - 12, 24, 24, th.surface);
    uiDrawIconHighBeam(tft, hbx, hby,
                       snap.hb ? th.hb : uiColorLerp565(th.surface, th.dim, 80),
                       th.surface);
  }

  return g_gearAnimTick > 0 || cut;
}

/* ==================== SHARED HELPERS FOR NOTHING OS 3.0 PACK (#8..#12) ==================== */
static void drawThickRadialBar(Tft &tft, float r0, float r1, float deg,
                               float halfW, uint16_t col) {
  const float rad = deg * kDegToRad;
  const float cs = cosf(rad);
  const float sn = sinf(rad);
  const float px = -sn * halfW;
  const float py = -cs * halfW;
  const float x0 = (float)UI_CX + cs * r0;
  const float y0 = (float)UI_CY - sn * r0;
  const float x1 = (float)UI_CX + cs * r1;
  const float y1 = (float)UI_CY - sn * r1;
  const int16_t ax = (int16_t)lroundf(x0 - px);
  const int16_t ay = (int16_t)lroundf(y0 - py);
  const int16_t bx = (int16_t)lroundf(x0 + px);
  const int16_t by = (int16_t)lroundf(y0 + py);
  const int16_t cx = (int16_t)lroundf(x1 + px);
  const int16_t cy = (int16_t)lroundf(y1 + py);
  const int16_t dx = (int16_t)lroundf(x1 - px);
  const int16_t dy = (int16_t)lroundf(y1 - py);
  tft.fillTriangle(ax, ay, bx, by, cx, cy, col);
  tft.fillTriangle(ax, ay, cx, cy, dx, dy, col);
}

static void drawNdotSprCentered(Tft &tft, ThemeSpr &slot, int16_t cx, int16_t cy,
                                uint16_t w, uint16_t h, const char *txt,
                                int16_t pitch, int16_t dotR, uint16_t fg,
                                uint16_t bg, int16_t pillR = 0,
                                bool isCircle = false) {
  if (!ensureThemeSpr(tft, slot, w, h, nullptr)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBg = tft.color16to24(bg);
  const uint32_t kFg = tft.color16to24(fg);
  LGFX_Sprite &spr = slot.spr;
  if (isCircle) {
    spr.fillSprite(tft.color16to24(uiThemeStyle(g_ui.themeId).bg));
    const int16_t rad = (int16_t)(min(w, h) / 2) - 1;
    spr.fillCircle((int16_t)(w / 2), (int16_t)(h / 2), rad, kBg);
  } else if (pillR > 0) {
    spr.fillSprite(tft.color16to24(uiThemeStyle(g_ui.themeId).bg));
    spr.fillRoundRect(0, 0, w, h, pillR, kBg);
  } else {
    spr.fillSprite(kBg);
  }
  const int16_t tw = measureNdotBmpW(txt, pitch, dotR);
  const int16_t thPx = 6 * pitch + dotR * 2;
  const int16_t tx = max<int16_t>(2, ((int16_t)w - tw) / 2);
  const int16_t ty = max<int16_t>(2, ((int16_t)h - thPx) / 2);
  drawNdotBmpStr(spr, tx, ty, txt, pitch, dotR, kFg);
  spr.pushSprite(&tft, clampPos(cx - (int16_t)(w / 2), w),
                 clampPos(cy - (int16_t)(h / 2), h));
}

/* ==================== THEME 8: NOTHING MODULAR (WIDGET GRID, NO ARCS) ==================== */
static void drawNothingModularChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_MODULAR);
  tft.fillScreen(th.bg);
}

static void drawNothingModularRpmCol(Tft &tft, int col, int totalCols, int redCol,
                                     bool lit, bool cut, uint8_t cutPhase) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_MODULAR);
  uint16_t col565 = th.track;
  if (lit) {
    if (col >= redCol) {
      col565 = (cut && g_ui.cutOffEn && cutPhase == 0) ? th.text : th.err;
    } else {
      col565 = th.ok;
    }
  }
  const int16_t x = (int16_t)(86 + col * 9);
  tft.fillCircle(x, 92, 3, col565);
  tft.fillCircle(x, 102, 3, col565);
}

static bool updateNothingModular(Tft &tft, const ClusterSnapshot &snap,
                                 float rpmAnim, float spdAnim, bool cut,
                                 uint8_t cutPhase, uint8_t /*recPulse*/,
                                 bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_MODULAR);
  const ThemeLayout tl = themeLayout(THEME_NOTHING_MODULAR);

  /* Top 2-row horizontal dot-matrix RPM bar (22 cols) */
  static constexpr int kCols = 22;
  const float rpmMaxF = (float)max(100, g_ui.rpmMax);
  const float rpmFrac = constrain(rpmAnim / rpmMaxF, 0.0f, 1.0f);
  const float redFrac = constrain((float)g_ui.rpmRed / rpmMaxF, 0.62f, 0.86f);
  const int redCol = (int)lroundf(redFrac * (float)kCols);
  const int litCnt = (int)lroundf(rpmFrac * (float)kCols);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);

  if (g_ui.showArc) {
    if (force || g_lastRpmW < 0 || cutChanged) {
      for (int i = 0; i < kCols; i++) {
        drawNothingModularRpmCol(tft, i, kCols, redCol, i < litCnt, cut, cutPhase);
      }
    } else if (litCnt != g_lastRpmW) {
      const int lo = min(litCnt, g_lastRpmW);
      const int hi = max(litCnt, g_lastRpmW);
      for (int i = lo; i < hi; i++) {
        drawNothingModularRpmCol(tft, i, kCols, redCol, i < litCnt, cut, cutPhase);
      }
    }
    g_lastRpmW = litCnt;
  }

  /* Top Ndot RPM readout */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d RPM", rpmShown, snap, rbuf, sizeof(rbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(3.0f * tl.rpmMul), 2, 6);
    int16_t p = maxP;
    int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.rpmMul), 1, 2);
    const uint16_t rw = (uint16_t)constrain((int)lroundf(188.0f * tl.rpmMul), 120, 250);
    const uint16_t rh = (uint16_t)constrain(6 * maxP + r * 2 + 6, 20, 44);
    while (p > 2 && measureNdotBmpW(rbuf, p, r) > (int16_t)rw - 6) {
      p--;
    }
    drawNdotSprCentered(tft, g_smallSpr, (int16_t)(UI_CX + tl.rpmDx),
                        (int16_t)(66 + tl.rpmDy), rw, rh, rbuf, p, r,
                        cut ? th.err : th.text, th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Middle-left deep charcoal squircle with crisp white Ndot Speed */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    const uint16_t bw = (uint16_t)constrain((int)lroundf(138.0f * tl.spdMul), 84, 196);
    const uint16_t bh = (uint16_t)constrain((int)lroundf(106.0f * tl.spdMul), 64, 148);
    int16_t p = (int16_t)constrain((int)lroundf(10.0f * tl.spdMul), 5, 14);
    int16_t r = (int16_t)constrain((int)lroundf(4.0f * tl.spdMul), 2, 6);
    while (p > 4 && measureNdotBmpW(sbuf, p, r) > (int16_t)bw - 18) {
      p--;
      r = max<int16_t>(2, (int16_t)((p * 38) / 100));
    }
    const int16_t rad = (int16_t)constrain((int)th.cardRadius, 0, (int)min(bw, bh) / 2);
    drawNdotSprCentered(tft, g_spdSpr, (int16_t)(115 + tl.spdDx),
                        (int16_t)(174 + tl.spdDy), bw, bh, sbuf, p, r,
                        th.text, th.surface, rad);
    g_lastSpdNum = spdInt;
  }

  /* Middle-right bold solid Nothing Red circle with huge white Ndot Gear */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cutChanged)) {
    const bool isN = (snap.gear == 0);
    uint16_t fillCol = isN ? th.text : th.accent;
    uint16_t fgCol = isN ? th.bg : th.text;
    if (cut && g_ui.cutOffEn && cutPhase == 0) {
      fillCol = th.text;
      fgCol = th.err;
    } else if (g_gearAnimTick > 0 && !isN) {
      fillCol = uiColorLerp565(th.accent, th.text, (uint8_t)(g_gearAnimTick * 20u));
    }
    const uint16_t sz = (uint16_t)constrain((int)lroundf(106.0f * tl.gearMul), 64, 140);
    int16_t p = (int16_t)constrain((int)lroundf(8.0f * tl.gearMul), 4, 12);
    int16_t r = (int16_t)constrain((int)lroundf(3.0f * tl.gearMul), 2, 5);
    char gbuf[24];
    buildGearLabel(snap.gear, snap, gbuf, sizeof(gbuf));
    while (p > 2 && measureNdotBmpW(gbuf, p, r) > (int16_t)sz - 18) {
      p--;
      r = max<int16_t>(1, (int16_t)((p * 38) / 100));
    }
    drawNdotSprCentered(tft, g_gearSpr, (int16_t)(259 + tl.gearDx),
                        (int16_t)(174 + tl.gearDy), sz, sz, gbuf, p, r,
                        fgCol, fillCol, 0, true);
  }

  /* Bottom-left stark off-white inverted stadium pill with black Ndot widget */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        nullptr, 0, wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const uint16_t ww = (uint16_t)constrain((int)lroundf(134.0f * tl.widMul), 84, 196);
      const uint16_t wh = (uint16_t)constrain((int)lroundf(52.0f * tl.widMul), 32, 72);
      int16_t p = (int16_t)constrain((int)lroundf(3.0f * tl.widMul), 2, 5);
      int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.widMul), 1, 2);
      while (p > 2 && measureNdotBmpW(wbuf, p, r) > (int16_t)ww - 18) {
        p--;
      }
      const uint16_t pillFg = (wcol == th.err) ? th.err : th.bg;
      drawNdotSprCentered(tft, g_widSpr, (int16_t)(150 + tl.widDx),
                          (int16_t)(272 + tl.widDy), ww, wh, wbuf, p, r,
                          pillFg, th.text, (int16_t)(wh / 2));
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }

  /* Bottom-right solid charcoal circle with crisp red HB dot */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const int16_t hbx = clampPos(252 + tl.hbDx - 26, 52) + 26;
    const int16_t hby = clampPos(272 + tl.hbDy - 26, 52) + 26;
    tft.fillCircle(hbx, hby, 25, th.surface);
    tft.fillCircle(hbx, hby, 9,
                   snap.hb ? th.hb : uiColorLerp565(th.surface, th.dim, 60));
  }

  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEMES 9 & 11: NOTHING CHRONO (DARK) & DAYLIGHT (WHITE) ==================== */
static void drawNothingChronoTick(Tft &tft, int idx, const ThemeStyle &th,
                                  int redStartIdx, int redEndIdx) {
  const float deg = 90.0f - (float)idx * 6.0f;
  const bool major = (idx % 5) == 0;
  const bool inRed = (idx >= redStartIdx && idx <= redEndIdx);
  const uint16_t col = inRed ? th.err : th.ok;
  drawThickRadialBar(tft, major ? 151.0f : 158.0f, 169.0f, deg,
                     major ? 1.6f : 1.0f, col);
}

static void drawNothingChronoChrome(Tft &tft, uint8_t themeId) {
  const ThemeStyle th = uiThemeStyle(themeId);
  tft.fillScreen(th.bg);
  if (g_ui.showArc) {
    /* 60 Swiss radial perimeter ticks; redline sits at indices 11..21 (2:00..4:30) */
    for (int i = 0; i < 60; i++) {
      drawNothingChronoTick(tft, i, th, 11, 21);
    }
  }
}

static bool updateNothingChrono(Tft &tft, uint8_t themeId, bool daylight,
                                const ClusterSnapshot &snap, float rpmAnim,
                                float spdAnim, bool cut, uint8_t cutPhase,
                                bool force) {
  const ThemeStyle th = uiThemeStyle(themeId);
  const ThemeLayout tl = themeLayout(themeId);
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);

  /* Perimeter sharp Nothing Red RPM pointer sweeping 220° -> -40° (260° active sweep) */
  if (g_ui.showArc) {
    const float rpmMaxF = (float)max(100, g_ui.rpmMax);
    const float rpmFrac = constrain(rpmAnim / rpmMaxF, 0.0f, 1.0f);
    const int step = (int)lroundf(rpmFrac * 130.0f); /* 2° precision */
    if (force || g_lastRpmW < 0 || step != g_lastRpmW || cutChanged) {
      if (!force && g_lastRpmW >= 0 && g_lastRpmW != step) {
        const float oldDeg = 220.0f - (float)g_lastRpmW * 2.0f;
        drawThickRadialBar(tft, 126.0f, 170.0f, oldDeg, 3.2f, th.bg);
        /* Restore ticks under erased needle */
        int centerIdx = (int)lroundf((90.0f - oldDeg) / 6.0f);
        for (int k = -2; k <= 2; k++) {
          int ti = (centerIdx + k) % 60;
          if (ti < 0) ti += 60;
          drawNothingChronoTick(tft, ti, th, 11, 21);
        }
      }
      const float newDeg = 220.0f - (float)step * 2.0f;
      const uint16_t nCol =
          (cut && g_ui.cutOffEn && cutPhase == 0) ? th.text : th.accent;
      drawThickRadialBar(tft, 128.0f, 169.0f, newDeg, 2.1f, nCol);
      g_lastRpmW = step;
    }
  }

  /* Upper center Ndot RPM readout */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d RPM", rpmShown, snap, rbuf, sizeof(rbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(3.0f * tl.rpmMul), 2, 6);
    int16_t p = maxP;
    int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.rpmMul), 1, 2);
    const uint16_t rw = (uint16_t)constrain((int)lroundf(184.0f * tl.rpmMul), 120, 240);
    const uint16_t rh = (uint16_t)constrain(6 * maxP + r * 2 + 6, 20, 44);
    while (p > 2 && measureNdotBmpW(rbuf, p, r) > (int16_t)rw - 6) {
      p--;
    }
    drawNdotSprCentered(tft, g_smallSpr, (int16_t)(UI_CX + tl.rpmDx),
                        (int16_t)(108 + tl.rpmDy), rw, rh, rbuf, p, r,
                        cut ? th.err : th.text, th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Dead-center massive Ndot Speed */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(12.0f * tl.spdMul), 5, 16);
    const int16_t maxR = (int16_t)constrain((int)lroundf(5.0f * tl.spdMul), 2, 7);
    const uint16_t swBox = (uint16_t)constrain((int)lroundf(220.0f * tl.spdMul), 112, 256);
    const uint16_t shBox = (uint16_t)constrain(6 * maxP + maxR * 2 + 8, 52, 118);
    int16_t p = maxP;
    int16_t r = maxR;
    while (p > 4 && measureNdotBmpW(sbuf, p, r) > (int16_t)swBox - 6) {
      p--;
      r = max<int16_t>(2, (int16_t)((p * 4) / 10));
    }
    drawNdotSprCentered(tft, g_spdSpr, (int16_t)(UI_CX + tl.spdDx),
                        (int16_t)(176 + tl.spdDy), swBox, shBox, sbuf, p, r,
                        th.text, th.bg);
    g_lastSpdNum = spdInt;
  }

  /* Lower row: Gear circle (left) + Widget pill (center) + HB circle (right) */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cutChanged)) {
    const bool isN = (snap.gear == 0);
    uint16_t fillCol = daylight ? (isN ? th.accent : th.ring)
                                : (isN ? th.text : th.accent);
    uint16_t fgCol = daylight ? th.bg : (isN ? th.bg : th.text);
    if (cut && g_ui.cutOffEn && cutPhase == 0) {
      fillCol = th.err;
      fgCol = daylight ? th.bg : th.text;
    }
    const uint16_t sz = (uint16_t)constrain((int)lroundf(48.0f * tl.gearMul), 34, 72);
    int16_t p = (int16_t)constrain((int)lroundf(4.0f * tl.gearMul), 2, 6);
    int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.gearMul), 1, 3);
    char gbuf[24];
    buildGearLabel(snap.gear, snap, gbuf, sizeof(gbuf));
    while (p > 2 && measureNdotBmpW(gbuf, p, r) > (int16_t)sz - 10) {
      p--;
      r = 1;
    }
    drawNdotSprCentered(tft, g_gearSpr, (int16_t)(102 + tl.gearDx),
                        (int16_t)(262 + tl.gearDy), sz, sz, gbuf, p, r,
                        fgCol, fillCol, 0, true);
  }

  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        nullptr, 0, wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const uint16_t ww = (uint16_t)constrain((int)lroundf(104.0f * tl.widMul), 72, 152);
      const uint16_t wh = (uint16_t)constrain((int)lroundf(44.0f * tl.widMul), 30, 62);
      const uint16_t pillBg = daylight ? th.accent : th.text;
      const uint16_t pillFg = daylight ? th.bg : th.bg;
      if (daylight) {
        int16_t p = (int16_t)constrain((int)lroundf(3.0f * tl.widMul), 2, 4);
        int16_t r = 1;
        while (p > 2 && measureNdotBmpW(wbuf, p, r) > (int16_t)ww - 14) {
          p--;
        }
        drawNdotSprCentered(tft, g_widSpr, (int16_t)(180 + tl.widDx),
                            (int16_t)(262 + tl.widDy), ww, wh, wbuf, p, r,
                            pillFg, pillBg, (int16_t)(wh / 2));
      } else {
        if (ensureThemeSpr(tft, g_widSpr, ww, wh, sp->smallVlw)) {
          tft.waitDMA();
          LGFX_Sprite &spr = g_widSpr.spr;
          spr.fillSprite(tft.color16to24(th.bg));
          spr.fillRoundRect(0, 0, ww, wh, (int16_t)(wh / 2), tft.color16to24(pillBg));
          spr.setTextSize(0.84f * tl.widMul);
          spr.setTextColor(tft.color16to24(pillFg), tft.color16to24(pillBg));
          spr.setTextDatum(lgfx::middle_center);
          spr.drawString(wbuf, (int32_t)(ww / 2), (int32_t)(wh / 2));
          spr.pushSprite(&tft, clampPos(180 - (int16_t)(ww / 2) + tl.widDx, ww),
                         clampPos(262 - (int16_t)(wh / 2) + tl.widDy, wh));
        }
      }
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }

  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const int16_t hbx = clampPos(258 + tl.hbDx - 22, 44) + 22;
    const int16_t hby = clampPos(262 + tl.hbDy - 22, 44) + 22;
    if (daylight) {
      tft.fillCircle(hbx, hby, 21, th.ring);
      tft.fillCircle(hbx, hby, 8,
                     snap.hb ? th.hb : uiColorLerp565(th.ring, th.dim, 70));
    } else {
      tft.fillCircle(hbx, hby, 14, th.surface);
      tft.fillCircle(hbx, hby, 8,
                     snap.hb ? th.hb : uiColorLerp565(th.surface, th.dim, 60));
    }
  }

  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 10: NOTHING CONTRAST (TRI-TONE SOLID WEDGES) ==================== */
static void drawNothingContrastChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_CONTRAST);
  tft.fillScreen(th.bg);

  /* Subtle horizontal dotted divider */
  for (int x = 112; x <= 248; x += 8) {
    tft.fillCircle(x, 224, 1, th.border);
  }

  /* Two bold borderless solid tangent curved cards: Left = Nothing Red, Right = Stark White */
  const float cardR = (float)th.cardRadius;
  drawNothingCurvedCard(tft, 14, 234, 174, 354, cardR, 168.0f, th.accent,
                        th.accent, th.bg);
  drawNothingCurvedCard(tft, 186, 234, 346, 354, cardR, 168.0f, th.text,
                        th.text, th.bg);
}

static void drawNothingContrastRpmCol(Tft &tft, int colIdx, int totalCols,
                                      int redCol, bool lit, bool cut,
                                      uint8_t cutPhase) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_CONTRAST);
  const float deg = 190.0f - ((float)colIdx / (float)(totalCols - 1)) * 200.0f;
  uint16_t col = th.track;
  if (lit) {
    if (colIdx >= redCol) {
      col = (cut && g_ui.cutOffEn && cutPhase == 0) ? th.text : th.err;
    } else {
      col = th.ok;
    }
  }
  static constexpr float kRows[2] = {152.0f, 165.0f};
  for (uint8_t r = 0; r < 2; r++) {
    int16_t px, py;
    polarPt(kRows[r], deg, px, py);
    tft.fillCircle(px, py, 5, col);
  }
}

static bool updateNothingContrast(Tft &tft, const ClusterSnapshot &snap,
                                  float rpmAnim, float spdAnim, bool cut,
                                  uint8_t cutPhase, uint8_t /*recPulse*/,
                                  bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_CONTRAST);
  const ThemeLayout tl = themeLayout(THEME_NOTHING_CONTRAST);
  const SmoothFontPair *sp = themeSmoothFonts();

  /* Top 2-row circular LED dot-matrix RPM arch (32 bold cols) */
  static constexpr int kCols = 32;
  const float rpmMaxF = (float)max(100, g_ui.rpmMax);
  const float rpmFrac = constrain(rpmAnim / rpmMaxF, 0.0f, 1.0f);
  const float redFrac = constrain((float)g_ui.rpmRed / rpmMaxF, 0.62f, 0.86f);
  const int redCol = (int)lroundf(redFrac * (float)kCols);
  const int litCnt = (int)lroundf(rpmFrac * (float)kCols);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);

  if (g_ui.showArc) {
    if (force || g_lastRpmW < 0 || cutChanged) {
      for (int i = 0; i < kCols; i++) {
        drawNothingContrastRpmCol(tft, i, kCols, redCol, i < litCnt, cut, cutPhase);
      }
    } else if (litCnt != g_lastRpmW) {
      const int lo = min(litCnt, g_lastRpmW);
      const int hi = max(litCnt, g_lastRpmW);
      for (int i = lo; i < hi; i++) {
        drawNothingContrastRpmCol(tft, i, kCols, redCol, i < litCnt, cut, cutPhase);
      }
    }
    g_lastRpmW = litCnt;
  }

  /* Upper Ndot RPM readout */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d RPM", rpmShown, snap, rbuf, sizeof(rbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(4.0f * tl.rpmMul), 2, 7);
    int16_t p = maxP;
    int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.rpmMul), 1, 3);
    const uint16_t rw = (uint16_t)constrain((int)lroundf(216.0f * tl.rpmMul), 132, 276);
    const uint16_t rh = (uint16_t)constrain(6 * maxP + r * 2 + 6, 20, 52);
    while (p > 2 && measureNdotBmpW(rbuf, p, r) > (int16_t)rw - 6) {
      p--;
      r = max<int16_t>(1, (int16_t)((p * 35) / 100));
    }
    drawNdotSprCentered(tft, g_smallSpr, (int16_t)(UI_CX + tl.rpmDx),
                        (int16_t)(102 + tl.rpmDy), rw, rh, rbuf, p, r,
                        cut ? th.err : uiColorLerp565(th.dim, th.text, 160), th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Center giant wide Ndot Speed (236px fits 3 digits at 100% size) */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(13.0f * tl.spdMul), 6, 17);
    const int16_t maxR = (int16_t)constrain((int)lroundf(5.0f * tl.spdMul), 2, 7);
    const uint16_t swBox = (uint16_t)constrain((int)lroundf(236.0f * tl.spdMul), 116, 268);
    const uint16_t shBox = (uint16_t)constrain(6 * maxP + maxR * 2 + 8, 52, 122);
    int16_t p = maxP;
    int16_t r = maxR;
    while (p > 4 && measureNdotBmpW(sbuf, p, r) > (int16_t)swBox - 6) {
      p--;
      r = max<int16_t>(2, (int16_t)((p * 4) / 10));
    }
    drawNdotSprCentered(tft, g_spdSpr, (int16_t)(UI_CX + tl.spdDx),
                        (int16_t)(167 + tl.spdDy), swBox, shBox, sbuf, p, r,
                        th.text, th.bg);
    g_lastSpdNum = spdInt;
  }

  /* Left SOLID RED card: crisp white Ndot Gear */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cutChanged)) {
    int16_t gPitch = (int16_t)constrain((int)lroundf(8.0f * tl.gearMul), 4, 11);
    int16_t gDotR = (int16_t)constrain((int)lroundf(3.0f * tl.gearMul), 2, 5);
    char gbuf[24];
    buildGearLabel(snap.gear, snap, gbuf, sizeof(gbuf));
    const uint16_t gwBox = (uint16_t)constrain((int)lroundf(84.0f * tl.gearMul), 48, 112);
    const uint16_t ghBox = (uint16_t)constrain(6 * gPitch + gDotR * 2 + 6, 36, 84);
    while (gPitch > 2 && measureNdotBmpW(gbuf, gPitch, gDotR) > (int16_t)gwBox - 6) {
      gPitch--;
      gDotR = max<int16_t>(1, (int16_t)((gPitch * 38) / 100));
    }
    const uint16_t fg = (cut && cutPhase == 0) ? th.bg : th.text;
    drawNdotSprCentered(tft, g_gearSpr, (int16_t)(124 + tl.gearDx),
                        (int16_t)(286 + tl.gearDy), gwBox, ghBox, gbuf, gPitch,
                        gDotR, fg, th.accent);
  }

  /* Right SOLID WHITE card: bold pure-black Widget value + red HB dot */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    uint16_t wcol = th.bg;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        nullptr, 0, wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    const uint16_t valCol = (wcol == th.err) ? th.err : th.bg;
    if (force || valCol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      paintSprText(tft, g_widSpr, clampPos(198 + tl.widDx, 108),
                   clampPos(254 + tl.widDy, 28), 108, 28, sp->smallVlw,
                   0.98f * tl.widMul, wbuf, valCol, th.text,
                   lgfx::middle_left, 0);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = valCol;
    }
  }

  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const int16_t hbx = clampPos(210 + tl.hbDx - 12, 24) + 12;
    const int16_t hby = clampPos(308 + tl.hbDy - 12, 24) + 12;
    tft.fillRect(hbx - 12, hby - 12, 24, 24, th.text);
    tft.fillCircle(hbx, hby, 9,
                   snap.hb ? th.hb : uiColorLerp565(th.text, th.dim, 75));
  }

  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 12: NOTHING MATRIX (3x20 MATRIX + WHITE SPEED PILL) ==================== */
static void drawNothingMatrixChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_MATRIX);
  tft.fillScreen(th.bg);
  /* Top dark charcoal capsule framing the 3x20 dot-matrix RPM grid */
  if (g_ui.showArc) {
    tft.fillRoundRect(68, 78, 224, 38, 19, th.surface);
  }
}

static void drawNothingMatrixRpmCol(Tft &tft, int col, int redCol, bool lit,
                                    bool cut, uint8_t cutPhase) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_MATRIX);
  uint16_t col565 = th.track;
  if (lit) {
    if (col >= redCol) {
      col565 = (cut && g_ui.cutOffEn && cutPhase == 0) ? th.text : th.err;
    } else {
      col565 = th.ok;
    }
  }
  const int16_t x = (int16_t)(95 + col * 9);
  tft.fillCircle(x, 88, 3, col565);
  tft.fillCircle(x, 97, 3, col565);
  tft.fillCircle(x, 106, 3, col565);
}

static bool updateNothingMatrix(Tft &tft, const ClusterSnapshot &snap,
                                float rpmAnim, float spdAnim, bool cut,
                                uint8_t cutPhase, uint8_t /*recPulse*/,
                                bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_MATRIX);
  const ThemeLayout tl = themeLayout(THEME_NOTHING_MATRIX);

  /* Top 3x20 rectangular circular-dot-matrix RPM grid */
  static constexpr int kCols = 20;
  const float rpmMaxF = (float)max(100, g_ui.rpmMax);
  const float rpmFrac = constrain(rpmAnim / rpmMaxF, 0.0f, 1.0f);
  const float redFrac = constrain((float)g_ui.rpmRed / rpmMaxF, 0.62f, 0.86f);
  const int redCol = (int)lroundf(redFrac * (float)kCols);
  const int litCnt = (int)lroundf(rpmFrac * (float)kCols);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);

  if (g_ui.showArc) {
    if (force || g_lastRpmW < 0 || cutChanged) {
      for (int i = 0; i < kCols; i++) {
        drawNothingMatrixRpmCol(tft, i, redCol, i < litCnt, cut, cutPhase);
      }
    } else if (litCnt != g_lastRpmW) {
      const int lo = min(litCnt, g_lastRpmW);
      const int hi = max(litCnt, g_lastRpmW);
      for (int i = lo; i < hi; i++) {
        drawNothingMatrixRpmCol(tft, i, redCol, i < litCnt, cut, cutPhase);
      }
    }
    g_lastRpmW = litCnt;
  }

  /* Top Ndot RPM value above the matrix pill */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d", rpmShown, snap, rbuf, sizeof(rbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(3.0f * tl.rpmMul), 2, 6);
    int16_t p = maxP;
    int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.rpmMul), 1, 2);
    const uint16_t rw = (uint16_t)constrain((int)lroundf(176.0f * tl.rpmMul), 112, 236);
    const uint16_t rh = (uint16_t)constrain(6 * maxP + r * 2 + 6, 20, 44);
    while (p > 2 && measureNdotBmpW(rbuf, p, r) > (int16_t)rw - 6) {
      p--;
    }
    drawNdotSprCentered(tft, g_smallSpr, (int16_t)(UI_CX + tl.rpmDx),
                        (int16_t)(56 + tl.rpmDy), rw, rh, rbuf, p, r,
                        cut ? th.err : th.text, th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Middle-left STARK WHITE stadium pill with pure-black Ndot Speed */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    const uint16_t bw = (uint16_t)constrain((int)lroundf(182.0f * tl.spdMul), 104, 224);
    const uint16_t bh = (uint16_t)constrain((int)lroundf(96.0f * tl.spdMul), 60, 134);
    int16_t p = (int16_t)constrain((int)lroundf(9.0f * tl.spdMul), 5, 13);
    int16_t r = (int16_t)constrain((int)lroundf(3.0f * tl.spdMul), 2, 5);
    while (p > 4 && measureNdotBmpW(sbuf, p, r) > (int16_t)bw - 24) {
      p--;
      r = max<int16_t>(2, (int16_t)((p * 36) / 100));
    }
    const int16_t rad = (int16_t)min<int>((int)bh / 2, max<int>(12, (int)th.cardRadius * 2));
    drawNdotSprCentered(tft, g_spdSpr, (int16_t)(126 + tl.spdDx),
                        (int16_t)(180 + tl.spdDy), bw, bh, sbuf, p, r,
                        th.bg, th.text, rad);
    g_lastSpdNum = spdInt;
  }

  /* Middle-right bold solid Nothing Red circle with huge white Ndot Gear */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cutChanged)) {
    const bool isN = (snap.gear == 0);
    uint16_t fillCol = isN ? th.text : th.accent;
    uint16_t fgCol = isN ? th.bg : th.text;
    if (cut && g_ui.cutOffEn && cutPhase == 0) {
      fillCol = th.text;
      fgCol = th.err;
    }
    const uint16_t sz = (uint16_t)constrain((int)lroundf(98.0f * tl.gearMul), 62, 132);
    int16_t p = (int16_t)constrain((int)lroundf(8.0f * tl.gearMul), 4, 11);
    int16_t r = (int16_t)constrain((int)lroundf(3.0f * tl.gearMul), 2, 5);
    char gbuf[24];
    buildGearLabel(snap.gear, snap, gbuf, sizeof(gbuf));
    while (p > 2 && measureNdotBmpW(gbuf, p, r) > (int16_t)sz - 16) {
      p--;
      r = max<int16_t>(1, (int16_t)((p * 38) / 100));
    }
    drawNdotSprCentered(tft, g_gearSpr, (int16_t)(274 + tl.gearDx),
                        (int16_t)(180 + tl.gearDy), sz, sz, gbuf, p, r,
                        fgCol, fillCol, 0, true);
  }

  /* Bottom-left dark charcoal stadium pill with crisp white Ndot widget */
  if (g_ui.showWidget) {
    char rawWid[24];
    char wbuf[28];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, rawWid, sizeof(rawWid),
                        nullptr, 0, wcol);
    buildWidLabel(rawWid, snap, wbuf, sizeof(wbuf));
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      const uint16_t ww = (uint16_t)constrain((int)lroundf(126.0f * tl.widMul), 82, 188);
      const uint16_t wh = (uint16_t)constrain((int)lroundf(50.0f * tl.widMul), 32, 68);
      int16_t p = (int16_t)constrain((int)lroundf(3.0f * tl.widMul), 2, 5);
      int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.widMul), 1, 2);
      while (p > 2 && measureNdotBmpW(wbuf, p, r) > (int16_t)ww - 18) {
        p--;
      }
      const uint16_t pillFg = (wcol == th.err) ? th.err : th.text;
      drawNdotSprCentered(tft, g_widSpr, (int16_t)(150 + tl.widDx),
                          (int16_t)(274 + tl.widDy), ww, wh, wbuf, p, r,
                          pillFg, th.surface, (int16_t)(wh / 2));
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }

  /* Bottom-right dark charcoal circle with crisp red HB dot */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const int16_t hbx = clampPos(250 + tl.hbDx - 25, 50) + 25;
    const int16_t hby = clampPos(274 + tl.hbDy - 25, 50) + 25;
    tft.fillCircle(hbx, hby, 24, th.surface);
    tft.fillCircle(hbx, hby, 9,
                   snap.hb ? th.hb : uiColorLerp565(th.surface, th.dim, 60));
  }

  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 13: NOTHING ORBIT (270° RPM + GEAR ORBS, NO CLOCK) ==================== */
static void drawNothingOrbitChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_ORBIT);
  tft.fillScreen(th.bg);
}

static void drawNothingOrbitRpmCol(Tft &tft, int colIdx, int totalCols,
                                   int redCol, bool lit, bool cut,
                                   uint8_t cutPhase) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_ORBIT);
  /* 270° sweep: 9 o'clock (180°) clockwise over top & right to 6 o'clock (-90°) */
  const float deg = 180.0f - ((float)colIdx / (float)(totalCols - 1)) * 270.0f;
  uint16_t col = th.track;
  if (lit) {
    if (colIdx >= redCol) {
      col = (cut && g_ui.cutOffEn && cutPhase == 0) ? th.text : th.err;
    } else {
      col = th.ok;
    }
  }
  static constexpr float kRows[2] = {152.0f, 165.0f};
  for (uint8_t r = 0; r < 2; r++) {
    int16_t px, py;
    polarPt(kRows[r], deg, px, py);
    tft.fillCircle(px, py, 5, col);
  }
}

static bool updateNothingOrbit(Tft &tft, const ClusterSnapshot &snap,
                               float rpmAnim, float spdAnim, bool cut,
                               uint8_t cutPhase, uint8_t /*recPulse*/,
                               bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_ORBIT);
  const ThemeLayout tl = themeLayout(THEME_NOTHING_ORBIT);

  /* Extended 270° 2-row dot-matrix RPM ring (43 cols, matching Contrast density) */
  static constexpr int kCols = 43;
  const float rpmMaxF = (float)max(100, g_ui.rpmMax);
  const float rpmFrac = constrain(rpmAnim / rpmMaxF, 0.0f, 1.0f);
  const float redFrac = constrain((float)g_ui.rpmRed / rpmMaxF, 0.62f, 0.86f);
  const int redCol = (int)lroundf(redFrac * (float)kCols);
  const int litCnt = (int)lroundf(rpmFrac * (float)kCols);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);

  if (g_ui.showArc) {
    if (force || g_lastRpmW < 0 || cutChanged) {
      for (int i = 0; i < kCols; i++) {
        drawNothingOrbitRpmCol(tft, i, kCols, redCol, i < litCnt, cut, cutPhase);
      }
    } else if (litCnt != g_lastRpmW) {
      const int lo = min(litCnt, g_lastRpmW);
      const int hi = max(litCnt, g_lastRpmW);
      for (int i = lo; i < hi; i++) {
        drawNothingOrbitRpmCol(tft, i, kCols, redCol, i < litCnt, cut, cutPhase);
      }
    }
    g_lastRpmW = litCnt;
  }

  /* Upper Ndot RPM readout */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d RPM", rpmShown, snap, rbuf, sizeof(rbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(4.0f * tl.rpmMul), 2, 7);
    int16_t p = maxP;
    int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.rpmMul), 1, 3);
    const uint16_t rw = (uint16_t)constrain((int)lroundf(208.0f * tl.rpmMul), 124, 268);
    const uint16_t rh = (uint16_t)constrain(6 * maxP + r * 2 + 6, 20, 52);
    while (p > 2 && measureNdotBmpW(rbuf, p, r) > (int16_t)rw - 6) {
      p--;
      r = max<int16_t>(1, (int16_t)((p * 35) / 100));
    }
    drawNdotSprCentered(tft, g_smallSpr, (int16_t)(UI_CX + tl.rpmDx),
                        (int16_t)(116 + tl.rpmDy), rw, rh, rbuf, p, r,
                        cut ? th.err : uiColorLerp565(th.dim, th.text, 175), th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Dead-center massive Ndot Speed (236px fits 3 digits at 100% size) */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(13.0f * tl.spdMul), 6, 17);
    const int16_t maxR = (int16_t)constrain((int)lroundf(5.0f * tl.spdMul), 2, 7);
    const uint16_t swBox = (uint16_t)constrain((int)lroundf(236.0f * tl.spdMul), 116, 268);
    const uint16_t shBox = (uint16_t)constrain(6 * maxP + maxR * 2 + 8, 52, 122);
    int16_t p = maxP;
    int16_t r = maxR;
    while (p > 4 && measureNdotBmpW(sbuf, p, r) > (int16_t)swBox - 6) {
      p--;
      r = max<int16_t>(2, (int16_t)((p * 4) / 10));
    }
    drawNdotSprCentered(tft, g_spdSpr, (int16_t)(UI_CX + tl.spdDx),
                        (int16_t)(184 + tl.spdDy), swBox, shBox, sbuf, p, r,
                        th.text, th.bg);
    g_lastSpdNum = spdInt;
  }

  /* Bottom-left quarter arc (-164° -> -106°): 6 progressive gear circles (1..6) */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cutChanged)) {
    const int16_t orbR = (int16_t)constrain((int)lroundf(11.0f * tl.gearMul), 7, 16);
    const int gLit = (snap.gear > 0 && snap.gear <= 6) ? snap.gear : 0;
    const bool isN = (snap.gear == 0);
    for (int i = 0; i < 6; i++) {
      const float deg = -164.0f + ((float)i / 5.0f) * 58.0f;
      int16_t gx, gy;
      polarPt(158.5f, deg, gx, gy);
      gx = (int16_t)(gx + tl.gearDx);
      gy = (int16_t)(gy + tl.gearDy);
      uint16_t col = th.ring;
      if (i < gLit) {
        if (cut && g_ui.cutOffEn && cutPhase == 0) {
          col = th.text;
        } else if (g_gearAnimTick > 0 && i == gLit - 1) {
          col = uiColorLerp565(th.accent, th.text, (uint8_t)(g_gearAnimTick * 18u));
        } else {
          col = th.accent;
        }
      } else if (isN && i == 0) {
        col = th.bg;
      }
      tft.fillCircle(gx, gy, orbR, col);
      /* Neutral (N): crisp subtle stark-white hollow ring on the 1st orb */
      if (isN && i == 0) {
        tft.drawCircle(gx, gy, orbR, th.text);
        if (orbR > 2) tft.drawCircle(gx, gy, orbR - 1, th.text);
        tft.fillCircle(gx, gy, max<int16_t>(2, orbR / 3), th.text);
      }
    }
  }

  /* Subtle minimal HB dot below speed (no clock / hours card) */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const int16_t hbx = clampPos(UI_CX + tl.hbDx - 10, 20) + 10;
    const int16_t hby = clampPos(266 + tl.hbDy - 10, 20) + 10;
    tft.fillCircle(hbx, hby, 8, th.bg);
    if (snap.hb) {
      tft.fillCircle(hbx, hby, 7, th.hb);
    } else {
      tft.fillCircle(hbx, hby, 5, th.track);
    }
  }

  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 14: NOTHING DUAL (340° 2-ROW RPM + 340° SPEED DOTS + 6 LOWER GEAR ORBS) ==================== */
static void drawNothingDualChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_DUAL);
  tft.fillScreen(th.bg);
}

static void drawNothingDualRpmCol(Tft &tft, int colIdx, int totalCols,
                                  int redCol, bool lit, bool cut,
                                  uint8_t cutPhase) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_DUAL);
  /* Full 340° sweep: 6:20 (260°) clockwise over 9, 12, 3 to 5:40 (-80°) */
  const float deg = 260.0f - ((float)colIdx / (float)(totalCols - 1)) * 340.0f;
  uint16_t col = th.track;
  if (lit) {
    if (colIdx >= redCol) {
      col = (cut && g_ui.cutOffEn && cutPhase == 0) ? th.text : th.err;
    } else {
      col = th.ok;
    }
  }
  static constexpr float kRows[2] = {154.0f, 165.0f};
  for (uint8_t r = 0; r < 2; r++) {
    int16_t px, py;
    polarPt(kRows[r], deg, px, py);
    tft.fillCircle(px, py, 4, col);
  }
}

static void drawNothingDualSpdCol(Tft &tft, int colIdx, int totalCols,
                                  bool lit) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_DUAL);
  const float deg = 260.0f - ((float)colIdx / (float)(totalCols - 1)) * 340.0f;
  const uint16_t col = lit ? th.warn : th.border;
  int16_t px, py;
  polarPt(139.0f, deg, px, py);
  tft.fillCircle(px, py, 3, col);
}

static bool updateNothingDual(Tft &tft, const ClusterSnapshot &snap,
                              float rpmAnim, float spdAnim, bool cut,
                              uint8_t cutPhase, uint8_t /*recPulse*/,
                              bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_NOTHING_DUAL);
  const ThemeLayout tl = themeLayout(THEME_NOTHING_DUAL);

  /* 1) Full 340° 2-row outer RPM dot ring (54 cols) */
  static constexpr int kRpmCols = 54;
  const float rpmMaxF = (float)max(100, g_ui.rpmMax);
  const float rpmFrac = constrain(rpmAnim / rpmMaxF, 0.0f, 1.0f);
  const float redFrac = constrain((float)g_ui.rpmRed / rpmMaxF, 0.62f, 0.86f);
  const int redCol = (int)lroundf(redFrac * (float)kRpmCols);
  const int rpmLit = (int)lroundf(rpmFrac * (float)kRpmCols);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);

  if (g_ui.showArc) {
    if (force || g_lastRpmW < 0 || cutChanged) {
      for (int i = 0; i < kRpmCols; i++) {
        drawNothingDualRpmCol(tft, i, kRpmCols, redCol, i < rpmLit, cut, cutPhase);
      }
    } else if (rpmLit != g_lastRpmW) {
      const int lo = min(rpmLit, g_lastRpmW);
      const int hi = max(rpmLit, g_lastRpmW);
      for (int i = lo; i < hi; i++) {
        drawNothingDualRpmCol(tft, i, kRpmCols, redCol, i < rpmLit, cut, cutPhase);
      }
    }
    g_lastRpmW = rpmLit;
  }

  /* 2) Full 340° inner Speed dot ring (50 cols at r=139) */
  static constexpr int kSpdCols = 50;
  const float spdMaxF = (float)max(20, g_ui.spdMax);
  const float spdFrac = constrain(spdAnim / spdMaxF, 0.0f, 1.0f);
  const int spdLit = (int)lroundf(spdFrac * (float)kSpdCols);
  if (g_ui.showSpdArc) {
    if (force || g_lastSpdW < 0) {
      for (int i = 0; i < kSpdCols; i++) {
        drawNothingDualSpdCol(tft, i, kSpdCols, i < spdLit);
      }
    } else if (spdLit != g_lastSpdW) {
      const int lo = min(spdLit, g_lastSpdW);
      const int hi = max(spdLit, g_lastSpdW);
      for (int i = lo; i < hi; i++) {
        drawNothingDualSpdCol(tft, i, kSpdCols, i < spdLit);
      }
    }
    g_lastSpdW = spdLit;
  }

  /* 3) Upper-center Ndot RPM readout */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (g_ui.showRpm && (force || rpmShown != g_lastRpmNum || cut != g_lastCut)) {
    char rbuf[28];
    buildRpmLabel("%d RPM", rpmShown, snap, rbuf, sizeof(rbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(3.0f * tl.rpmMul), 2, 6);
    int16_t p = maxP;
    int16_t r = (int16_t)constrain((int)lroundf(1.0f * tl.rpmMul), 1, 2);
    const uint16_t rw = (uint16_t)constrain((int)lroundf(188.0f * tl.rpmMul), 116, 240);
    const uint16_t rh = (uint16_t)constrain(6 * maxP + r * 2 + 6, 20, 44);
    while (p > 2 && measureNdotBmpW(rbuf, p, r) > (int16_t)rw - 6) {
      p--;
    }
    drawNdotSprCentered(tft, g_smallSpr, (int16_t)(UI_CX + tl.rpmDx),
                        (int16_t)(104 + tl.rpmDy), rw, rh, rbuf, p, r,
                        cut ? th.err : uiColorLerp565(th.dim, th.text, 175), th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* 4) Center bold Ndot Speed (206px box fits 3 digits cleanly inside r=139 speed ring) */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (g_ui.showSpeed && (force || spdInt != g_lastSpdNum)) {
    char sbuf[28];
    buildSpdLabel(spdInt, snap, sbuf, sizeof(sbuf));
    const int16_t maxP = (int16_t)constrain((int)lroundf(11.0f * tl.spdMul), 5, 15);
    const int16_t maxR = (int16_t)constrain((int)lroundf(4.0f * tl.spdMul), 2, 6);
    const uint16_t swBox = (uint16_t)constrain((int)lroundf(206.0f * tl.spdMul), 108, 248);
    const uint16_t shBox = (uint16_t)constrain(6 * maxP + maxR * 2 + 8, 48, 108);
    int16_t p = maxP;
    int16_t r = maxR;
    while (p > 4 && measureNdotBmpW(sbuf, p, r) > (int16_t)swBox - 6) {
      p--;
      r = max<int16_t>(2, (int16_t)((p * 38) / 100));
    }
    drawNdotSprCentered(tft, g_spdSpr, (int16_t)(UI_CX + tl.spdDx),
                        (int16_t)(164 + tl.spdDy), swBox, shBox, sbuf, p, r,
                        th.text, th.bg);
    g_lastSpdNum = spdInt;
  }

  /* 5) Lower half of inner circle (-155° -> -25°, r=115): 6 bold progressive gear circles */
  if (g_ui.showGear &&
      (force || snap.gear != g_lastGear || g_gearAnimTick > 0 || cutChanged)) {
    const int16_t orbR = (int16_t)constrain((int)lroundf(13.0f * tl.gearMul), 8, 18);
    const int gLit = (snap.gear > 0 && snap.gear <= 6) ? snap.gear : 0;
    const bool isN = (snap.gear == 0);
    for (int i = 0; i < 6; i++) {
      const float deg = -155.0f + ((float)i / 5.0f) * 130.0f;
      int16_t gx, gy;
      polarPt(115.0f, deg, gx, gy);
      gx = (int16_t)(gx + tl.gearDx);
      gy = (int16_t)(gy + tl.gearDy);
      uint16_t col = th.ring;
      if (i < gLit) {
        if (cut && g_ui.cutOffEn && cutPhase == 0) {
          col = th.text;
        } else if (g_gearAnimTick > 0 && i == gLit - 1) {
          col = uiColorLerp565(th.accent, th.text, (uint8_t)(g_gearAnimTick * 18u));
        } else {
          col = th.accent;
        }
      } else if (isN && i == 0) {
        col = th.bg;
      }
      tft.fillCircle(gx, gy, orbR, col);
      if (isN && i == 0) {
        tft.drawCircle(gx, gy, orbR, th.text);
        if (orbR > 2) tft.drawCircle(gx, gy, orbR - 1, th.text);
        tft.fillCircle(gx, gy, max<int16_t>(2, orbR / 3), th.text);
      }
    }
  }

  /* 6) Subtle minimal HB dot below speed */
  if (g_ui.showHb && (force || snap.hb != g_lastHb)) {
    const int16_t hbx = clampPos(UI_CX + tl.hbDx - 8, 16) + 8;
    const int16_t hby = clampPos(234 + tl.hbDy - 8, 16) + 8;
    tft.fillCircle(hbx, hby, 7, th.bg);
    tft.fillCircle(hbx, hby, snap.hb ? 6 : 4, snap.hb ? th.hb : th.track);
  }

  return g_gearAnimTick > 0 || cut;
}

/* ==================== Public Entry Points ==================== */
void uiThemeDrawChrome(Tft &tft, uint8_t themeId) {
  switch (themeId) {
  case THEME_APEX_HALO:
    drawHaloChrome(tft);
    break;
  case THEME_TACTICAL_PILL:
    drawTacticalChrome(tft);
    break;
  case THEME_PIXEL_PODS:
    drawPodsChrome(tft);
    break;
  case THEME_RALLY_HORIZON:
    drawRallyChrome(tft);
    break;
  case THEME_NEON_SPLIT:
    drawNeonChrome(tft);
    break;
  case THEME_PIXEL_RETRO:
    drawPixelRetroChrome(tft);
    break;
  case THEME_NOTHING_GLYPH:
    drawNothingChrome(tft);
    break;
  case THEME_NOTHING_MODULAR:
    drawNothingModularChrome(tft);
    break;
  case THEME_NOTHING_CHRONO:
    drawNothingChronoChrome(tft, THEME_NOTHING_CHRONO);
    break;
  case THEME_NOTHING_CONTRAST:
    drawNothingContrastChrome(tft);
    break;
  case THEME_NOTHING_DAYLIGHT:
    drawNothingChronoChrome(tft, THEME_NOTHING_DAYLIGHT);
    break;
  case THEME_NOTHING_MATRIX:
    drawNothingMatrixChrome(tft);
    break;
  case THEME_NOTHING_ORBIT:
    drawNothingOrbitChrome(tft);
    break;
  case THEME_NOTHING_DUAL:
    drawNothingDualChrome(tft);
    break;
  default:
    tft.fillScreen(COL_BG);
    break;
  }
  g_lastRpmW = -1;
  g_lastSpdW = -1;
}

bool uiThemeUpdateMain(Tft &tft, const ClusterSnapshot &snap, bool force) {
  const float rawRpm = (float)max(0, snap.rpm);
  const float rawSpd = (float)max(0, snap.speed);

  if (!g_animInit || !g_ui.smoothAnim || force) {
    g_animRpm = rawRpm;
    g_animSpd = rawSpd;
    g_animInit = true;
  } else {
    const float dr = rawRpm - g_animRpm;
    const float ds = rawSpd - g_animSpd;
    g_animRpm = (fabsf(dr) < 18.0f) ? rawRpm : (g_animRpm + dr * 0.30f);
    g_animSpd = (fabsf(ds) < 0.45f) ? rawSpd : (g_animSpd + ds * 0.30f);
  }

  /* Trigger crisp micro-animation when gear changes */
  if (g_lastGear != -99 && snap.gear != g_lastGear && g_ui.smoothAnim) {
    g_gearAnimTick = 8;
  }

  /* Shift-light / redline pulse phase (frozen across strip-capture bands so no tearing) */
  const bool capActive = screenCaptureBusy();
  const int redThresh =
      (g_ui.cutOffEn && g_ui.rpmCutOff > 0) ? g_ui.rpmCutOff : g_ui.rpmRed;
  const bool cut = (redThresh > 0 && g_animRpm >= (float)redThresh);
  const uint16_t period = (g_ui.cutOffMs < 60) ? 60 : (uint16_t)g_ui.cutOffMs;
  const uint8_t cutPhase =
      capActive ? g_lastCutPhase
                : (cut ? (uint8_t)((millis() / period) % 3u) : 0u);
  const uint8_t recPulse =
      capActive ? g_lastRecPulse : (uint8_t)((millis() / 240u) % 4u);

  tft.startWrite();
  bool busy = false;
  switch (g_ui.themeId) {
  case THEME_APEX_HALO:
    busy = updateHalo(tft, snap, g_animRpm, g_animSpd, cut, cutPhase, recPulse,
                      force);
    break;
  case THEME_TACTICAL_PILL:
    busy = updateTactical(tft, snap, g_animRpm, g_animSpd, cut, cutPhase,
                          recPulse, force);
    break;
  case THEME_PIXEL_PODS:
    busy = updatePods(tft, snap, g_animRpm, g_animSpd, cut, cutPhase, recPulse,
                      force);
    break;
  case THEME_RALLY_HORIZON:
    busy = updateRally(tft, snap, g_animRpm, g_animSpd, cut, cutPhase, recPulse,
                       force);
    break;
  case THEME_NEON_SPLIT:
    busy = updateNeon(tft, snap, g_animRpm, g_animSpd, cut, cutPhase, recPulse,
                      force);
    break;
  case THEME_PIXEL_RETRO:
    busy = updatePixelRetro(tft, snap, g_animRpm, g_animSpd, cut, cutPhase,
                            recPulse, force);
    break;
  case THEME_NOTHING_GLYPH:
    busy = updateNothing(tft, snap, g_animRpm, g_animSpd, cut, cutPhase,
                         recPulse, force);
    break;
  case THEME_NOTHING_MODULAR:
    busy = updateNothingModular(tft, snap, g_animRpm, g_animSpd, cut, cutPhase,
                                recPulse, force);
    break;
  case THEME_NOTHING_CHRONO:
    busy = updateNothingChrono(tft, THEME_NOTHING_CHRONO, false, snap,
                               g_animRpm, g_animSpd, cut, cutPhase, force);
    break;
  case THEME_NOTHING_CONTRAST:
    busy = updateNothingContrast(tft, snap, g_animRpm, g_animSpd, cut, cutPhase,
                                 recPulse, force);
    break;
  case THEME_NOTHING_DAYLIGHT:
    busy = updateNothingChrono(tft, THEME_NOTHING_DAYLIGHT, true, snap,
                               g_animRpm, g_animSpd, cut, cutPhase, force);
    break;
  case THEME_NOTHING_MATRIX:
    busy = updateNothingMatrix(tft, snap, g_animRpm, g_animSpd, cut, cutPhase,
                               recPulse, force);
    break;
  case THEME_NOTHING_ORBIT:
    busy = updateNothingOrbit(tft, snap, g_animRpm, g_animSpd, cut, cutPhase,
                              recPulse, force);
    break;
  case THEME_NOTHING_DUAL:
    busy = updateNothingDual(tft, snap, g_animRpm, g_animSpd, cut, cutPhase,
                             recPulse, force);
    break;
  default:
    break;
  }
  tft.endWrite();

  g_lastGear = snap.gear;
  g_lastHb = snap.hb;
  g_lastCut = cut;
  g_lastCutPhase = cutPhase;
  g_lastRec = snap.recActive;
  g_lastNight = snap.nightActive;
  g_lastRecPulse = recPulse;

  if (!capActive && g_gearAnimTick > 0) {
    g_gearAnimTick--;
  }

  const bool animPending =
      g_ui.smoothAnim &&
      (fabsf(rawRpm - g_animRpm) >= 18.0f || fabsf(rawSpd - g_animSpd) >= 0.45f);
  return busy || animPending;
}
