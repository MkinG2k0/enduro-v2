#include "ui_themes.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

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

ThemeStyle uiThemeStyle(uint8_t themeId) {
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
        C565(72, 148, 255),  /* hb */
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
        C565(96, 165, 250),  /* hb */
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
        C565(96, 165, 250),  /* hb */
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
        C565(56, 189, 248),  /* hb */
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
        C565(96, 165, 250),  /* hb */
        10, false, true, true, false};
  case THEME_CLASSIC:
  default:
    return ThemeStyle{
        COL_BG,   COL_BG,   COL_TRACK, COL_TRACK, COL_RING, COL_TRACK,
        COL_TEXT, COL_DIM,  COL_ACCENT, COL_OK,   COL_WARN, COL_ERR,
        COL_HB,   5,        false,     false,     false,    false};
  }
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

/* ==================== Shared Polar & Gradient Arc Primitives ==================== */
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

static uint16_t gradArcStepCol(const GradArcCfg &g, uint16_t idx, bool cut,
                               uint8_t cutPhase) {
  if (cut) {
    /* Smooth 3-step red <-> bright flash */
    const uint8_t bright = (cutPhase == 0) ? 255 : (cutPhase == 1 ? 140 : 0);
    return uiColorLerp565(g.c3, C565(255, 255, 255), bright);
  }
  const float t = (g.steps <= 1) ? 1.0f : ((float)idx / (float)(g.steps - 1));
  return sampleGrad4(g.c0, g.c1, g.c2, g.c3, t);
}

static void paintGradWedge(Tft &tft, const GradArcCfg &g, uint16_t idx,
                           uint16_t col) {
  const float step = g.sweepDeg / (float)g.steps;
  if (!g.ccw) {
    const float a0 = g.startDeg - (float)idx * step;
    const float a1 = a0 - step;
    arcFillSpanAt(tft, g.rOut, g.rIn, a0, a1, col);
  } else {
    const float a0 = g.startDeg + (float)idx * step;
    const float a1 = a0 + step;
    arcFillSpanAt(tft, g.rOut, g.rIn, a1, a0, col);
  }
}

static void drawArcCapAt(Tft &tft, const GradArcCfg &g, float deg,
                         uint16_t col, int radiusOverride = -1) {
  const float rMid = 0.5f * (float)(g.rOut + g.rIn);
  const int capR =
      (radiusOverride > 0) ? radiusOverride : ((g.rOut - g.rIn) / 2);
  int16_t x, y;
  polarPt(rMid, deg, x, y);
  tft.fillCircle(x, y, capR, col);
}

static float gradArcAngleAt(const GradArcCfg &g, uint16_t filled) {
  const float step = g.sweepDeg / (float)g.steps;
  return g.ccw ? (g.startDeg + (float)filled * step)
               : (g.startDeg - (float)filled * step);
}

static void drawGradArcFull(Tft &tft, const GradArcCfg &g, uint16_t filled,
                            bool cut, uint8_t cutPhase) {
  if (filled > g.steps) {
    filled = g.steps;
  }
  if (g.roundCaps) {
    const float endDeg = gradArcAngleAt(g, g.steps);
    drawArcCapAt(tft, g, g.startDeg,
                 filled > 0 ? gradArcStepCol(g, 0, cut, cutPhase) : g.trackCol);
    drawArcCapAt(tft, g, endDeg,
                 filled >= g.steps
                     ? gradArcStepCol(g, g.steps - 1, cut, cutPhase)
                     : g.trackCol);
  }
  for (uint16_t i = 0; i < g.steps; i++) {
    const uint16_t col =
        (i < filled) ? gradArcStepCol(g, i, cut, cutPhase) : g.trackCol;
    paintGradWedge(tft, g, i, col);
  }
  if (filled > 0) {
    const float tipDeg = gradArcAngleAt(g, filled);
    if (g.roundCaps) {
      drawArcCapAt(tft, g, tipDeg,
                   gradArcStepCol(g, filled - 1, cut, cutPhase));
    }
    if (g.whiteTipDot) {
      const int dotR = max(3, (g.rOut - g.rIn) / 3);
      drawArcCapAt(tft, g, tipDeg, C565(255, 255, 255), dotR);
    }
  }
}

static void drawGradArcDelta(Tft &tft, const GradArcCfg &g, int prevFilled,
                             uint16_t filled, bool cut, uint8_t cutPhase,
                             bool forceAll) {
  if (filled > g.steps) {
    filled = g.steps;
  }
  if (forceAll || prevFilled < 0) {
    drawGradArcFull(tft, g, filled, cut, cutPhase);
    return;
  }
  const uint16_t oldF = (uint16_t)prevFilled;
  if (oldF == filled) {
    return;
  }

  /* Repaint a small window around old tip to cleanly erase previous cap/dot */
  const int clearLo = max(0, (int)oldF - 3);
  const int clearHi = min((int)g.steps, (int)oldF + 3);
  const int lo = min(clearLo, (int)min(oldF, filled));
  const int hi = max(clearHi, (int)max(oldF, filled));

  if (oldF == 0 || filled == 0) {
    if (g.roundCaps) {
      drawArcCapAt(tft, g, g.startDeg,
                   filled > 0 ? gradArcStepCol(g, 0, cut, cutPhase)
                              : g.trackCol);
    }
  }
  if (oldF == g.steps || filled == g.steps) {
    if (g.roundCaps) {
      drawArcCapAt(tft, g, gradArcAngleAt(g, g.steps),
                   filled >= g.steps
                       ? gradArcStepCol(g, g.steps - 1, cut, cutPhase)
                       : g.trackCol);
    }
  }

  for (int i = lo; i < hi; i++) {
    const uint16_t col =
        (i < (int)filled) ? gradArcStepCol(g, (uint16_t)i, cut, cutPhase)
                          : g.trackCol;
    paintGradWedge(tft, g, (uint16_t)i, col);
  }

  if (filled > 0) {
    const float tipDeg = gradArcAngleAt(g, filled);
    if (g.roundCaps) {
      drawArcCapAt(tft, g, tipDeg,
                   gradArcStepCol(g, filled - 1, cut, cutPhase));
    }
    if (g.whiteTipDot) {
      const int dotR = max(3, (g.rOut - g.rIn) / 3);
      drawArcCapAt(tft, g, tipDeg, C565(255, 255, 255), dotR);
    }
  }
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

/* ==================== Shared Bezel Decor (Main + Trip + Diag) ==================== */
void uiThemeDrawBezelDecor(Tft &tft, uint8_t themeId) {
  if (themeId == THEME_TACTICAL_PILL) {
    for (int i = 0; i < 60; i++) {
      const float deg = 90.0f - (float)i * 6.0f;
      const bool maj = (i % 5) == 0;
      int16_t x0, y0, x1, y1;
      polarPt(176.0f, deg, x0, y0);
      polarPt(maj ? 168.0f : 171.0f, deg, x1, y1);
      const bool leftSide = (deg < -90.0f || deg > 90.0f);
      const uint16_t col = leftSide
                               ? (maj ? C565(139, 92, 246) : C565(59, 45, 99))
                               : (maj ? C565(56, 189, 248) : C565(31, 63, 84));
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
      tft.drawWideLine(x0, y0, x1, y1, 3.6f, C565(226, 232, 240));
    }
  }
}

/* ==================== THEME 1: APEX HALO ==================== */
static void drawHaloChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_APEX_HALO);
  tft.fillScreen(th.bg);
  /* Subtle 12 inner ticks */
  for (int i = 0; i <= 12; i++) {
    const float deg = 220.0f - ((float)i / 12.0f) * 260.0f;
    const bool maj = (i % 2) == 0;
    int16_t x0, y0, x1, y1;
    polarPt(138.0f, deg, x0, y0);
    polarPt(maj ? 131.0f : 134.0f, deg, x1, y1);
    const uint16_t col = (i >= 10) ? C565(80, 32, 40) : C565(42, 48, 61);
    if (maj) {
      tft.drawWideLine(x0, y0, x1, y1, 1.8f, col);
    } else {
      tft.drawLine(x0, y0, x1, y1, col);
    }
  }
  drawTinyLabel(tft, UI_CX, 105, "RPM", C565(80, 90, 110), th.bg);
  /* Speed micro-bar track */
  tft.fillRoundRect(UI_CX - 46, 224, 92, 4, 2, C565(27, 32, 42));
}

static void drawHaloGearPod(Tft &tft, int gear, bool cut, uint8_t animTick) {
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool isN = (gear == 0);
  const uint16_t bgCol = isN ? C565(12, 34, 48) : C565(10, 34, 26);
  const uint16_t baseRing =
      isN ? C565(56, 189, 248) : (cut ? C565(255, 59, 92) : C565(16, 185, 129));
  const uint16_t ringCol =
      (animTick > 0)
          ? uiColorLerp565(baseRing, C565(255, 255, 255),
                           (uint8_t)(animTick * 28u))
          : baseRing;
  const uint16_t txtCol = isN ? C565(125, 211, 252) : C565(255, 255, 255);

  if (!ensureThemeSpr(tft, g_gearSpr, 62, 62, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(0x0000);
  const uint32_t kFill = tft.color16to24(bgCol);
  const uint32_t kRing = tft.color16to24(ringCol);
  const uint32_t kTxt = tft.color16to24(txtCol);

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  const int r = 27 + ((animTick > 4) ? 2 : (animTick > 0 ? 1 : 0));
  spr.fillCircle(31, 31, r, kRing);
  spr.fillCircle(31, 31, r - (animTick > 0 ? 3 : 2), kFill);

  char gbuf[2];
  formatGearStr(gear, gbuf);
  spr.setTextSize(0.56f);
  spr.setTextColor(kTxt, kFill);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, 31, 32);
  spr.pushSprite(&tft, UI_CX - 31, 274 - 31);
}

static bool updateHalo(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                       float spdAnim, bool cut, uint8_t cutPhase,
                       uint8_t recPulse, bool force) {
  const ThemeStyle th = uiThemeStyle(THEME_APEX_HALO);
  const SmoothFontPair *sp = themeSmoothFonts();

  const GradArcCfg rpmArc = {162, 146, 220.0f, 260.0f, false, 64,
                             th.track, C565(0, 229, 160), C565(56, 189, 248),
                             C565(251, 191, 36), C565(255, 59, 92), true, true};
  const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
  const uint16_t rpmW = (uint16_t)lroundf(rpmFrac * (float)rpmArc.steps);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);
  drawGradArcDelta(tft, rpmArc, g_lastRpmW, rpmW, cut, cutPhase,
                   force || cutChanged);
  g_lastRpmW = (int)rpmW;

  /* Speed hero digits + horizontal speed bar */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  const float spdFrac = constrain(spdAnim / (float)max(20, g_ui.spdMax), 0.0f, 1.0f);
  const int barFill = (int)lroundf(spdFrac * 92.0f);
  if (force || spdInt != g_lastSpdNum) {
    char sbuf[8];
    snprintf(sbuf, sizeof(sbuf), "%d", spdInt);
    paintSprText(tft, g_spdSpr, UI_CX - 82, 172 - 42, 164, 84, sp->largeVlw,
                 1.35f, sbuf, th.text, th.bg);
    g_lastSpdNum = spdInt;
  }
  if (force || barFill != g_lastSpdW) {
    tft.fillRoundRect(UI_CX - 46, 224, 92, 4, 2, C565(27, 32, 42));
    if (barFill >= 4) {
      tft.fillRoundRect(UI_CX - 46, 224, barFill, 4, 2, th.accent);
    }
    g_lastSpdW = barFill;
  }

  /* Top RPM numeric readout */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (force || rpmShown != g_lastRpmNum || cut != g_lastCut) {
    char rbuf[12];
    snprintf(rbuf, sizeof(rbuf), "%d", rpmShown);
    paintSprText(tft, g_smallSpr, UI_CX - 54, 75, 108, 24, sp->smallVlw, 0.85f,
                 rbuf, cut ? th.err : th.dim, th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* REC breathing dot */
  if (force || snap.recActive != g_lastRec ||
      (snap.recActive && recPulse != g_lastRecPulse)) {
    const uint16_t recCol =
        snap.recActive
            ? uiColorLerp565(C565(90, 20, 20), th.err, (uint8_t)(recPulse * 85u))
            : th.bg;
    tft.fillCircle(UI_CX + 56, 87, 4, recCol);
  }

  /* Gear pod with pop animation */
  if (force || snap.gear != g_lastGear || g_gearAnimTick > 0 ||
      cut != g_lastCut) {
    drawHaloGearPod(tft, snap.gear, cut, g_gearAnimTick);
  }

  /* Bottom High Beam arc + icon */
  if (force || snap.hb != g_lastHb) {
    arcFillSpanAt(tft, 170, 165, -72.0f, -108.0f,
                  snap.hb ? th.hb : C565(24, 30, 42));
    if (snap.hb) {
      uiDrawIconHighBeam(tft, UI_CX + 66, 274, th.hb, th.bg);
    } else {
      tft.fillRect(UI_CX + 52, 265, 28, 18, th.bg);
    }
  }

  /* Bottom widget */
  if (g_ui.showWidget) {
    char wbuf[24];
    uint16_t wcol = th.dim;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, wbuf, sizeof(wbuf),
                        nullptr, 0, wcol);
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      paintSprText(tft, g_smallSpr, UI_CX - 64, 310, 128, 24, sp->smallVlw,
                   0.72f, wbuf, wcol, th.bg);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }
  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 2: TACTICAL PILL ==================== */
static void drawTacticalChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_TACTICAL_PILL);
  tft.fillScreen(th.bg);
  uiThemeDrawBezelDecor(tft, THEME_TACTICAL_PILL);

  /* Top capsule */
  tft.fillRoundRect(104, 62, 152, 42, 14, th.surface);
  tft.drawRoundRect(104, 62, 152, 42, 14, th.border);
  drawTinyLabel(tft, 128, 83, "GEAR", th.dim, th.surface);

  /* Center dark speed capsule */
  tft.fillRoundRect(62, 128, 236, 102, 18, th.surface);
  tft.drawRoundRect(62, 128, 236, 102, 18, th.border);

  /* KM/H static white micro badge */
  tft.fillRoundRect(74, 144, 34, 18, 5, th.text);
  drawTinyLabel(tft, 91, 153, "KMH", th.bg, th.text);

  /* Bottom divider + micro labels */
  tft.drawFastVLine(UI_CX, 248, 34, th.border);
  drawTinyLabel(tft, 166, 278, "RPM", C565(108, 117, 137), th.bg,
                lgfx::middle_right);

  /* Bottom ENDURO pill */
  tft.fillRoundRect(142, 300, 76, 22, 11, th.surface);
  drawTinyLabel(tft, UI_CX, 311, "ENDURO", th.dim, th.surface);
}

static void drawTacticalGearPod(Tft &tft, int gear, bool cut,
                                uint8_t animTick) {
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool isN = (gear == 0);
  const uint16_t fill = isN ? C565(22, 40, 56) : C565(29, 34, 48);
  const uint16_t baseBdr =
      isN ? C565(56, 189, 248) : (cut ? C565(239, 68, 68) : C565(58, 66, 86));
  const uint16_t bdr =
      (animTick > 0)
          ? uiColorLerp565(baseBdr, C565(255, 255, 255),
                           (uint8_t)(animTick * 28u))
          : baseBdr;
  const uint16_t txt = isN ? C565(125, 211, 252) : C565(255, 255, 255);

  if (!ensureThemeSpr(tft, g_gearSpr, 56, 54, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(0x0000);
  const uint32_t kFill = tft.color16to24(fill);
  const uint32_t kBdr = tft.color16to24(bdr);
  const uint32_t kTxt = tft.color16to24(txt);

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  spr.fillRoundRect(0, 0, 56, 54, 14, kFill);
  spr.drawRoundRect(0, 0, 56, 54, 14, kBdr);
  if (animTick > 0) {
    spr.drawRoundRect(1, 1, 54, 52, 13, kBdr);
  }
  char gbuf[2];
  formatGearStr(gear, gbuf);
  spr.setTextSize(0.58f);
  spr.setTextColor(kTxt, kFill);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, 28, 28);
  spr.pushSprite(&tft, 152, 54);
}

static bool updateTactical(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                           float spdAnim, bool cut, uint8_t cutPhase,
                           uint8_t recPulse, bool force) {
  (void)recPulse;
  const ThemeStyle th = uiThemeStyle(THEME_TACTICAL_PILL);
  const SmoothFontPair *sp = themeSmoothFonts();

  /* Left side RPM arc (228° -> 132° CW) */
  const GradArcCfg rpmArc = {158, 146, 228.0f, 96.0f, false, 36,
                             th.track, C565(168, 85, 247), C565(192, 132, 252),
                             C565(245, 158, 11), C565(239, 68, 68), true, false};
  const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
  const uint16_t rpmW = (uint16_t)lroundf(rpmFrac * (float)rpmArc.steps);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);
  drawGradArcDelta(tft, rpmArc, g_lastRpmW, rpmW, cut, cutPhase,
                   force || cutChanged);
  g_lastRpmW = (int)rpmW;

  /* Right side Speed arc (-48° -> +48° CCW) */
  const GradArcCfg spdArc = {158, 146, -48.0f, 96.0f, true, 36,
                             C565(19, 32, 44), C565(99, 102, 241),
                             C565(56, 189, 248), C565(56, 189, 248),
                             C565(125, 211, 252), true, false};
  const float spdFrac = constrain(spdAnim / (float)max(20, g_ui.spdMax), 0.0f, 1.0f);
  const uint16_t spdW = (uint16_t)lroundf(spdFrac * (float)spdArc.steps);
  drawGradArcDelta(tft, spdArc, g_lastSpdW, spdW, false, 0, force);
  g_lastSpdW = (int)spdW;

  /* Redline border flash on center capsule */
  if (cutChanged) {
    const uint16_t bCol =
        cut ? uiColorLerp565(th.err, C565(255, 255, 255),
                             (uint8_t)(cutPhase == 0 ? 180 : 0))
            : th.border;
    tft.drawRoundRect(62, 128, 236, 102, 18, bCol);
    tft.drawRoundRect(63, 129, 234, 100, 17, cut ? bCol : th.surface);
  }

  /* Speed inside dark capsule */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (force || spdInt != g_lastSpdNum) {
    char sbuf[8];
    snprintf(sbuf, sizeof(sbuf), "%d", spdInt);
    paintSprText(tft, g_spdSpr, 114, 140, 168, 78, sp->largeVlw, 1.18f, sbuf,
                 th.text, th.surface);
    g_lastSpdNum = spdInt;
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
  if (force || snap.gear != g_lastGear || g_gearAnimTick > 0 ||
      cut != g_lastCut) {
    drawTacticalGearPod(tft, snap.gear, cut, g_gearAnimTick);
  }
  if (force || snap.hb != g_lastHb) {
    uiDrawIconHighBeam(tft, 232, 83, snap.hb ? th.hb : C565(59, 68, 89),
                       th.surface);
  }

  /* Bottom RPM (left) + Widget (right) */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (force || rpmShown != g_lastRpmNum) {
    char rbuf[12];
    snprintf(rbuf, sizeof(rbuf), "%d", rpmShown);
    paintSprText(tft, g_smallSpr, 74, 246, 94, 24, sp->smallVlw, 0.85f, rbuf,
                 C565(192, 132, 252), th.bg, lgfx::middle_right, 2);
    g_lastRpmNum = rpmShown;
  }
  if (g_ui.showWidget) {
    char wbuf[24];
    char wlbl[12];
    uint16_t wcol = th.accent;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, wbuf, sizeof(wbuf),
                        wlbl, sizeof(wlbl), wcol);
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      paintSprText(tft, g_smallSpr, 190, 246, 104, 24, sp->smallVlw, 0.80f,
                   wbuf, wcol, th.bg, lgfx::middle_left, 2);
      tft.fillRect(190, 272, 92, 12, th.bg);
      drawTinyLabel(tft, 192, 278, wlbl, C565(108, 117, 137), th.bg,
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
  tft.fillScreen(th.bg);
  /* Left-center main Speed pill capsule */
  tft.fillRoundRect(36, 128, 174, 96, 46, th.surface);
  drawTinyLabel(tft, 123, 210, "KM/H", C565(110, 231, 183), th.surface);
  /* Bottom widget pill */
  tft.fillRoundRect(96, 256, 116, 38, 19, th.surface);
}

static void drawPodsGearRing(Tft &tft, int gear, bool cut, uint8_t animTick) {
  const SmoothFontPair *sp = themeSmoothFonts();
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_PODS);
  const bool isN = (gear == 0);
  const uint16_t podBg = isN ? C565(13, 34, 46) : (cut ? C565(38, 17, 20) : th.surface);
  const uint16_t trackCol = isN ? C565(22, 56, 74) : (cut ? C565(58, 26, 31) : th.track);
  const uint16_t baseCol = isN ? C565(56, 189, 248) : (cut ? th.err : th.ok);
  const uint16_t actCol =
      (animTick > 0)
          ? uiColorLerp565(baseCol, C565(255, 255, 255),
                           (uint8_t)(animTick * 26u))
          : baseCol;
  const uint16_t txtCol = isN ? C565(125, 211, 252) : C565(236, 252, 203);

  /* Atomic 94×94 sprite (~17 KB) draws the entire Pixel Watch circular gear pod */
  if (!ensureThemeSpr(tft, g_gearSpr, 94, 94, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const int c = 47;
  const uint32_t kBlk = tft.color16to24(0x0000);
  const uint32_t kBg = tft.color16to24(podBg);
  const uint32_t kTrk = tft.color16to24(trackCol);
  const uint32_t kAct = tft.color16to24(actCol);
  const uint32_t kTxt = tft.color16to24(txtCol);
  const uint32_t kWht = tft.color16to24(C565(255, 255, 255));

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
  spr.setTextSize(0.62f);
  spr.setTextColor(kTxt, kBg);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, c, c - 4);

  spr.unloadFont();
  spr.setFont(&fonts::Font0);
  spr.setTextSize(1.0f);
  spr.setTextColor(tft.color16to24(th.dim), kBg);
  spr.drawString("GEAR", c, c + 24);
  spr.loadFont(sp->largeVlw);

  spr.pushSprite(&tft, 266 - c, 176 - c);
}

static bool updatePods(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                       float spdAnim, bool cut, uint8_t cutPhase,
                       uint8_t recPulse, bool force) {
  (void)recPulse;
  const ThemeStyle th = uiThemeStyle(THEME_PIXEL_PODS);
  const SmoothFontPair *sp = themeSmoothFonts();

  /* Top outer RPM arc (162° -> 18° CW, 144° sweep) with white bead */
  const GradArcCfg rpmArc = {164, 156, 162.0f, 144.0f, false, 48,
                             th.track, th.ok, th.ok, th.warn, th.err, true, true};
  const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
  const uint16_t rpmW = (uint16_t)lroundf(rpmFrac * (float)rpmArc.steps);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);
  drawGradArcDelta(tft, rpmArc, g_lastRpmW, rpmW, cut, cutPhase,
                   force || cutChanged);
  g_lastRpmW = (int)rpmW;

  /* Bottom outer Speed arc (-135° -> -45° CCW, 90° sweep) */
  const GradArcCfg spdArc = {164, 158, -135.0f, 90.0f, true, 32,
                             C565(24, 48, 36), C565(110, 231, 183),
                             C565(134, 239, 172), C565(134, 239, 172),
                             C565(217, 249, 157), true, true};
  const float spdFrac = constrain(spdAnim / (float)max(20, g_ui.spdMax), 0.0f, 1.0f);
  const uint16_t spdW = (uint16_t)lroundf(spdFrac * (float)spdArc.steps);
  drawGradArcDelta(tft, spdArc, g_lastSpdW, spdW, false, 0, force);
  g_lastSpdW = (int)spdW;

  /* Main Speed capsule tint + speed digits */
  const uint16_t spdBg = cut ? C565(38, 17, 20) : th.surface;
  if (cut != g_lastCut) {
    tft.fillRoundRect(36, 128, 174, 96, 46, spdBg);
    drawTinyLabel(tft, 123, 210, "KM/H", cut ? th.err : C565(110, 231, 183),
                  spdBg);
  }
  if (cutChanged) {
    const uint16_t bCol =
        cut ? uiColorLerp565(th.err, C565(255, 255, 255),
                             (uint8_t)(cutPhase == 0 ? 160 : 0))
            : th.bg;
    tft.drawRoundRect(36, 128, 174, 96, 46, cut ? bCol : spdBg);
  }
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (force || spdInt != g_lastSpdNum || cut != g_lastCut) {
    char sbuf[8];
    snprintf(sbuf, sizeof(sbuf), "%d", spdInt);
    paintSprText(tft, g_spdSpr, 58, 140, 130, 62, sp->largeVlw, 1.02f, sbuf,
                 cut ? C565(254, 202, 202) : th.text, spdBg);
    g_lastSpdNum = spdInt;
  }

  /* Top RPM readout */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (force || rpmShown != g_lastRpmNum || cut != g_lastCut) {
    char rbuf[16];
    snprintf(rbuf, sizeof(rbuf), "%d RPM", rpmShown);
    paintSprText(tft, g_smallSpr, UI_CX - 64, 58, 128, 24, sp->smallVlw, 0.78f,
                 rbuf, cut ? th.err : th.ok, th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Right Circular Gear Pod */
  if (force || snap.gear != g_lastGear || g_gearAnimTick > 0 ||
      cut != g_lastCut) {
    drawPodsGearRing(tft, snap.gear, cut, g_gearAnimTick);
  }

  /* Bottom Widget Pill */
  if (g_ui.showWidget) {
    char wbuf[24];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, wbuf, sizeof(wbuf),
                        nullptr, 0, wcol);
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      paintSprText(tft, g_smallSpr, 106, 263, 96, 24, sp->smallVlw, 0.72f, wbuf,
                   wcol, th.surface);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }

  /* Bottom HB circular pod */
  if (force || snap.hb != g_lastHb) {
    const uint16_t hbBg = snap.hb ? C565(23, 45, 77) : C565(17, 26, 21);
    tft.fillCircle(238, 275, 19, hbBg);
    uiDrawIconHighBeam(tft, 239, 275, snap.hb ? th.hb : C565(50, 72, 59), hbBg);
  }
  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 4: RALLY HORIZON ==================== */
static void drawRallyChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_RALLY_HORIZON);
  tft.fillScreen(th.bg);

  /* Scale numbers 2, 4, 6, 8, 10 */
  for (int k = 2; k <= 10; k += 2) {
    const float deg = 180.0f - ((float)k / 12.0f) * 180.0f;
    int16_t tx, ty;
    polarPt(118.0f, deg, tx, ty);
    char kbuf[4];
    snprintf(kbuf, sizeof(kbuf), "%d", k);
    drawTinyLabel(tft, tx, ty, kbuf, (k >= 10) ? th.err : C565(122, 132, 150),
                  th.bg);
  }
  drawTinyLabel(tft, 198, 232, "KM/H", C565(120, 126, 140), th.bg,
                lgfx::middle_right);

  /* Crisp horizon line */
  tft.drawFastHLine(54, 254, 252, C565(63, 63, 70));
  drawTinyLabel(tft, 274, 302, "RPM", th.dim, th.bg, lgfx::middle_right);
}

static void drawRallySegment(Tft &tft, int i, bool lit, bool cut,
                             uint8_t cutPhase) {
  static constexpr int kSegs = 24;
  static constexpr float kGap = 2.2f;
  static constexpr float kSegSw = (180.0f - (kSegs - 1) * kGap) / (float)kSegs;
  const float a0 = 180.0f - (float)i * (kSegSw + kGap);
  const float a1 = a0 - kSegSw;
  const float t = (float)(i + 1) / (float)kSegs;

  uint16_t col = C565(29, 31, 38);
  if (lit) {
    if (cut) {
      col = (cutPhase == 0) ? C565(255, 255, 255) : C565(255, 42, 42);
    } else if (t > 0.83f) {
      col = C565(255, 42, 42);
    } else if (t > 0.65f) {
      col = C565(255, 123, 0);
    } else {
      col = uiColorLerp565(C565(245, 158, 11), C565(255, 107, 0),
                           (uint8_t)(t / 0.65f * 255.0f));
    }
  }
  const int extra = (i * 5) / kSegs;
  arcFillSpanAt(tft, 160 + extra, 136, a0, a1, col);
}

static void drawRallyGearBadge(Tft &tft, int gear, bool cut, uint8_t animTick) {
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool isN = (gear == 0);
  const uint16_t baseCol =
      isN ? C565(14, 165, 233) : (cut ? C565(239, 68, 68) : C565(255, 107, 0));
  const uint16_t fillCol =
      (animTick > 0)
          ? uiColorLerp565(baseCol, C565(255, 255, 255),
                           (uint8_t)(animTick * 22u))
          : baseCol;

  if (!ensureThemeSpr(tft, g_gearSpr, 60, 88, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(0x0000);
  const uint32_t kFill = tft.color16to24(fillCol);
  const uint32_t kInk = tft.color16to24(C565(9, 9, 11));

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  spr.fillRoundRect(0, 0, 60, 88, 14, kFill);

  char gbuf[2];
  formatGearStr(gear, gbuf);
  spr.setTextSize(0.82f);
  spr.setTextColor(kInk, kFill);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, 30, 38);

  spr.unloadFont();
  spr.setFont(&fonts::Font0);
  spr.setTextSize(1.0f);
  spr.setTextColor(kInk, kFill);
  spr.drawString(isN ? "NEUT" : "GEAR", 30, 74);
  spr.loadFont(sp->largeVlw);

  spr.pushSprite(&tft, 232, 140);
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

  /* Top shift-light halo bar */
  const int haloState = cut ? (cutPhase == 0 ? 3 : 2) : (rpmFrac > 0.82f ? 1 : 0);
  if (force || haloState != g_lastSpdW) {
    const uint16_t hCol =
        (haloState == 3)
            ? C565(255, 255, 255)
            : (haloState == 2 ? th.err : (haloState == 1 ? th.accent : th.bg));
    arcFillSpanAt(tft, 174, 170, 120.0f, 60.0f, hCol);
    g_lastSpdW = haloState;
  }

  /* Left giant speed */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (force || spdInt != g_lastSpdNum) {
    char sbuf[8];
    snprintf(sbuf, sizeof(sbuf), "%d", spdInt);
    paintSprText(tft, g_spdSpr, 48, 144, 168, 80, sp->largeVlw, 1.30f, sbuf,
                 th.text, th.bg, lgfx::middle_right, 4);
    g_lastSpdNum = spdInt;
  }

  /* Right vertical gear badge */
  if (force || snap.gear != g_lastGear || g_gearAnimTick > 0 ||
      cut != g_lastCut) {
    drawRallyGearBadge(tft, snap.gear, cut, g_gearAnimTick);
  }

  /* Bottom right RPM */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (force || rpmShown != g_lastRpmNum || cut != g_lastCut) {
    char rbuf[12];
    snprintf(rbuf, sizeof(rbuf), "%d", rpmShown);
    paintSprText(tft, g_smallSpr, 186, 270, 90, 24, sp->smallVlw, 0.82f, rbuf,
                 cut ? th.err : C565(255, 140, 56), th.bg, lgfx::middle_right, 2);
    g_lastRpmNum = rpmShown;
  }

  /* Bottom left Widget */
  if (g_ui.showWidget) {
    char wbuf[24];
    char wlbl[12];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, wbuf, sizeof(wbuf),
                        wlbl, sizeof(wlbl), wcol);
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      paintSprText(tft, g_smallSpr, 80, 270, 98, 24, sp->smallVlw, 0.80f, wbuf,
                   wcol, th.bg, lgfx::middle_left, 2);
      tft.fillRect(80, 296, 86, 12, th.bg);
      drawTinyLabel(tft, 82, 302, wlbl, th.dim, th.bg, lgfx::middle_left);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }

  /* Bottom center HB pill */
  if (force || snap.hb != g_lastHb) {
    const uint16_t pillBg = snap.hb ? C565(18, 46, 68) : C565(20, 22, 27);
    tft.fillRoundRect(UI_CX - 22, 306, 44, 24, 12, pillBg);
    uiDrawIconHighBeam(tft, UI_CX + 2, 318, snap.hb ? th.hb : C565(63, 69, 84),
                       pillBg);
  }
  return g_gearAnimTick > 0 || cut;
}

/* ==================== THEME 5: NEON SPLIT ==================== */
static void drawNeonChrome(Tft &tft) {
  const ThemeStyle th = uiThemeStyle(THEME_NEON_SPLIT);
  tft.fillScreen(th.bg);
  uiThemeDrawBezelDecor(tft, THEME_NEON_SPLIT);
  drawTinyLabel(tft, UI_CX, 108, "RPM", C565(100, 116, 139), th.bg);
  drawTinyLabel(tft, 262, 194, "KM/H", th.accent, th.bg, lgfx::middle_left);
}

static void drawNeonGearRing(Tft &tft, int gear, bool cut, uint8_t animTick) {
  const SmoothFontPair *sp = themeSmoothFonts();
  const bool isN = (gear == 0);
  const uint16_t baseCol =
      isN ? C565(34, 211, 238) : (cut ? C565(244, 63, 94) : C565(192, 132, 252));
  const uint16_t ringCol =
      (animTick > 0)
          ? uiColorLerp565(baseCol, C565(255, 255, 255),
                           (uint8_t)(animTick * 28u))
          : baseCol;

  const uint16_t haloCol = uiColorLerp565(0x0000, baseCol, 70);

  if (!ensureThemeSpr(tft, g_gearSpr, 58, 58, sp->largeVlw)) {
    return;
  }
  tft.waitDMA();
  const uint32_t kBlk = tft.color16to24(0x0000);
  const uint32_t kHalo = tft.color16to24(haloCol);
  const uint32_t kRing = tft.color16to24(ringCol);
  const uint32_t kWht = tft.color16to24(C565(255, 255, 255));

  LGFX_Sprite &spr = g_gearSpr.spr;
  spr.fillSprite(kBlk);
  spr.fillCircle(29, 29, 27, kHalo);
  spr.fillCircle(29, 29, 24, kRing);
  spr.fillCircle(29, 29, animTick > 0 ? 20 : 21, kBlk);

  char gbuf[2];
  formatGearStr(gear, gbuf);
  spr.setTextSize(0.54f);
  spr.setTextColor(kWht, kBlk);
  spr.setTextDatum(lgfx::middle_center);
  spr.drawString(gbuf, 29, 30);
  spr.pushSprite(&tft, 132 - 29, 256 - 29);
}

static bool updateNeon(Tft &tft, const ClusterSnapshot &snap, float rpmAnim,
                       float spdAnim, bool cut, uint8_t cutPhase,
                       uint8_t recPulse, bool force) {
  (void)recPulse;
  const ThemeStyle th = uiThemeStyle(THEME_NEON_SPLIT);
  const SmoothFontPair *sp = themeSmoothFonts();

  /* Top broad 196° RPM arc (188° -> -8° CW) */
  const GradArcCfg rpmArc = {161, 143, 188.0f, 196.0f, false, 56,
                             th.track, C565(34, 211, 238), C565(99, 102, 241),
                             C565(217, 70, 239), C565(244, 63, 94), true, false};
  const float rpmFrac = constrain(rpmAnim / (float)max(100, g_ui.rpmMax), 0.0f, 1.0f);
  const uint16_t rpmW = (uint16_t)lroundf(rpmFrac * (float)rpmArc.steps);
  const bool cutChanged = (cut != g_lastCut) || (cut && cutPhase != g_lastCutPhase);
  drawGradArcDelta(tft, rpmArc, g_lastRpmW, rpmW, cut, cutPhase,
                   force || cutChanged);
  g_lastRpmW = (int)rpmW;

  /* Bottom 76° Speed arc (-128° -> -52° CCW) */
  const GradArcCfg spdArc = {160, 144, -128.0f, 76.0f, true, 28,
                             C565(18, 29, 43), C565(37, 99, 235),
                             C565(56, 189, 248), C565(34, 211, 238),
                             C565(103, 232, 249), true, false};
  const float spdFrac = constrain(spdAnim / (float)max(20, g_ui.spdMax), 0.0f, 1.0f);
  const uint16_t spdW = (uint16_t)lroundf(spdFrac * (float)spdArc.steps);
  drawGradArcDelta(tft, spdArc, g_lastSpdW, spdW, false, 0, force);
  g_lastSpdW = (int)spdW;

  /* Top RPM numeric */
  const int rpmShown = ((int)lroundf(rpmAnim) / 50) * 50;
  if (force || rpmShown != g_lastRpmNum || cut != g_lastCut) {
    char rbuf[12];
    snprintf(rbuf, sizeof(rbuf), "%d", rpmShown);
    paintSprText(tft, g_smallSpr, UI_CX - 54, 78, 108, 24, sp->smallVlw, 0.85f,
                 rbuf, cut ? th.err : C565(196, 181, 253), th.bg);
    g_lastRpmNum = rpmShown;
  }

  /* Center Speed */
  const int spdInt = (int)lroundf(constrain(spdAnim, 0.0f, 999.0f));
  if (force || spdInt != g_lastSpdNum) {
    char sbuf[8];
    snprintf(sbuf, sizeof(sbuf), "%d", spdInt);
    paintSprText(tft, g_spdSpr, UI_CX - 86, 174 - 40, 162, 80, sp->largeVlw,
                 1.25f, sbuf, th.text, th.bg);
    g_lastSpdNum = spdInt;
  }

  /* Bottom Gear neon ring */
  if (force || snap.gear != g_lastGear || g_gearAnimTick > 0 ||
      cut != g_lastCut) {
    drawNeonGearRing(tft, snap.gear, cut, g_gearAnimTick);
  }

  /* Bottom right Widget + HB status */
  if (g_ui.showWidget) {
    char wbuf[24];
    uint16_t wcol = th.text;
    uiThemeFormatWidget(g_ui.widgetMode, snap.stats, th, wbuf, sizeof(wbuf),
                        nullptr, 0, wcol);
    if (force || wcol != g_lastWidCol || strcmp(wbuf, g_lastWid) != 0) {
      paintSprText(tft, g_smallSpr, 170, 236, 114, 24, sp->smallVlw, 0.78f,
                   wbuf, wcol, th.bg, lgfx::middle_left, 2);
      strncpy(g_lastWid, wbuf, sizeof(g_lastWid) - 1);
      g_lastWidCol = wcol;
    }
  }
  if (force || snap.hb != g_lastHb || snap.recActive != g_lastRec) {
    tft.fillRect(172, 261, 108, 14, th.bg);
    const char *stTxt =
        snap.hb ? "HIGH BEAM ON" : (snap.recActive ? "REC TELEMETRY" : "ENDURO READY");
    const uint16_t stCol =
        snap.hb ? th.hb : (snap.recActive ? th.err : C565(71, 85, 105));
    drawTinyLabel(tft, 172, 268, stTxt, stCol, th.bg, lgfx::middle_left);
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

  /* Shift-light / redline pulse phase */
  const int redThresh =
      (g_ui.cutOffEn && g_ui.rpmCutOff > 0) ? g_ui.rpmCutOff : g_ui.rpmRed;
  const bool cut = (redThresh > 0 && g_animRpm >= (float)redThresh);
  const uint16_t period = (g_ui.cutOffMs < 60) ? 60 : (uint16_t)g_ui.cutOffMs;
  const uint8_t cutPhase =
      cut ? (uint8_t)((millis() / period) % 3u) : 0u;
  const uint8_t recPulse = (uint8_t)((millis() / 240u) % 4u);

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

  if (g_gearAnimTick > 0) {
    g_gearAnimTick--;
  }

  const bool animPending =
      g_ui.smoothAnim &&
      (fabsf(rawRpm - g_animRpm) >= 18.0f || fabsf(rawSpd - g_animSpd) >= 0.45f);
  return busy || animPending;
}
