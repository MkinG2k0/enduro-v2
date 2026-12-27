#include "ui_arc.h"

#include <math.h>

#include "ui_colors.h"

static constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
static constexpr float kRayScale = 16384.0f;

struct ArcMetrics {
  int div;
  uint8_t kc;
  uint16_t secSteps;
  uint16_t totalW;
  int rIn;
  float secSweep;
  float gap;
};

static ArcMetrics computeMetrics(const ArcSpec &s) {
  ArcMetrics m;
  m.div = arcDivOf(s);
  m.kc = arcKCountOf(s);
  m.gap = arcGapSweepOf(s);
  m.secSweep = arcSectionSweepOf(s);
  m.secSteps = arcSectionStepsOf(s);
  m.totalW = (uint16_t)((uint16_t)m.kc * m.secSteps);
  m.rIn = (s.rOut > s.thickness) ? (s.rOut - s.thickness) : 0;
  return m;
}

static float sectionEdgeDeg(const ArcSpec &s, const ArcMetrics &m, uint8_t k,
                            uint16_t j) {
  const float deg0 = s.startDeg - (float)k * (m.secSweep + m.gap);
  if (j == 0) {
    return deg0;
  }
  if (j >= m.secSteps) {
    return deg0 - m.secSweep;
  }
  return deg0 - ((float)j * m.secSweep) / (float)m.secSteps;
}

static inline int32_t floorDivPos(int32_t a, int32_t b) {
  return (a >= 0) ? (a / b) : -(((-a) + b - 1) / b);
}

static inline int32_t ceilDivPos(int32_t a, int32_t b) {
  return (a >= 0) ? ((a + b - 1) / b) : -((-a) / b);
}

static int32_t isqrt32(int32_t n) {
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

static float normDeg360(float mathDeg) {
  float d = fmodf(mathDeg, 360.0f);
  if (d < 0.0f) {
    d += 360.0f;
  }
  if (d >= 360.0f) {
    d = 0.0f;
  }
  return d;
}

static void rayVec(float mathDeg, int32_t &ux, int32_t &uy) {
  const float rad = normDeg360(mathDeg) * kDegToRad;
  ux = (int32_t)lroundf(cosf(rad) * kRayScale);
  uy = (int32_t)lroundf(-sinf(rad) * kRayScale);
}

static bool spanContainsAngle(float degStart, float degEnd, float target) {
  float d = fmodf(target - degEnd, 360.0f);
  if (d < 0.0f) {
    d += 360.0f;
  }
  return d <= (degStart - degEnd);
}

static inline void emitSpanClipped(Tft &tft, int32_t py, int32_t dx0,
                                   int32_t dx1) {
  int32_t x0 = UI_CX + dx0;
  int32_t x1 = UI_CX + dx1;
  if (x0 < 0) {
    x0 = 0;
  }
  if (x1 >= UI_SIZE) {
    x1 = UI_SIZE - 1;
  }
  if (x0 < x1) {
    tft.writeFastHLine(x0, py, x1 - x0 + 1);
  } else if (x0 == x1) {
    tft.drawPixel(x0, py);
  }
}

static inline bool sectorContainsPoint(int32_t rOut2, int32_t rIn2,
                                       int32_t ux0, int32_t uy0,
                                       int32_t ux1, int32_t uy1,
                                       int32_t dx, int32_t dy) {
  const int32_t r2 = dx * dx + dy * dy;
  if (r2 >= rOut2 || r2 < rIn2) {
    return false;
  }
  if (uy0 * dx > ux0 * dy || uy1 * dx <= ux1 * dy) {
    return false;
  }
  return true;
}

/**
 * Avoid 1x1 writeFastHLine (setWindow 1x1 + 16-bit writeDataRepeat len=1),
 * which leaves stray rim pixels on RP2040 + GC9B72. Promote 1px horizontal
 * spans to a 1x2 vertical span inside the same sector, or drawPixel if isolated.
 */
static inline void emitSectorSpan(Tft &tft, int32_t py, int32_t dy,
                                  int32_t dx0, int32_t dx1,
                                  int32_t rOut2, int32_t rIn2,
                                  int32_t ux0, int32_t uy0,
                                  int32_t ux1, int32_t uy1) {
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
  if (x0 < x1) {
    tft.writeFastHLine(x0, py, x1 - x0 + 1);
    return;
  }
  const int32_t dx = x0 - UI_CX;
  if (py + 1 < UI_SIZE &&
      sectorContainsPoint(rOut2, rIn2, ux0, uy0, ux1, uy1, dx, dy + 1)) {
    tft.writeFastVLine(x0, py, 2);
  } else if (py - 1 >= 0 &&
             sectorContainsPoint(rOut2, rIn2, ux0, uy0, ux1, uy1, dx, dy - 1)) {
    tft.writeFastVLine(x0, py - 1, 2);
  } else {
    tft.drawPixel(x0, py);
  }
}

static void fillFullAnnulus(Tft &tft, int32_t rOut, int32_t rIn) {
  const int32_t rOut2 = rOut * (rOut + 1);
  const int32_t rIn2 = (rIn > 0) ? (rIn * (rIn - 1)) : 0;
  int32_t yMin = -rOut;
  int32_t yMax = rOut;
  if (UI_CY + yMin < 0) {
    yMin = -UI_CY;
  }
  if (UI_CY + yMax >= UI_SIZE) {
    yMax = (UI_SIZE - 1) - UI_CY;
  }
  for (int32_t dy = yMin; dy <= yMax; dy++) {
    const int32_t y2 = dy * dy;
    const int32_t co = rOut2 - y2;
    if (co <= 0) {
      continue;
    }
    const int32_t xOut = isqrt32(co - 1);
    const int32_t py = UI_CY + dy;
    const int32_t ci = rIn2 - y2;
    if (ci <= 0) {
      emitSpanClipped(tft, py, -xOut, xOut);
    } else {
      const int32_t xIn = isqrt32(ci - 1) + 1;
      if (-xOut <= -xIn) {
        emitSpanClipped(tft, py, -xOut, -xIn);
      }
      if (xIn <= xOut) {
        emitSpanClipped(tft, py, xIn, xOut);
      }
    }
  }
}

/**
 * Exact half-open annulus sector [degStart, degEnd) in math degrees (CCW),
 * drawn clockwise from degStart down to degEnd. Adjacent sectors sharing an
 * exact boundary angle have ZERO overlapping pixels and ZERO gaps.
 * Precondition: 0 < degStart - degEnd <= 120.
 */
static void fillConvexSector(Tft &tft, int32_t rOut, int32_t rIn,
                             float degStart, float degEnd) {
  int32_t ux0, uy0, ux1, uy1;
  rayVec(degStart, ux0, uy0);
  rayVec(degEnd, ux1, uy1);

  const float s0 = -sinf(normDeg360(degStart) * kDegToRad);
  const float s1 = -sinf(normDeg360(degEnd) * kDegToRad);
  const float fOut = (float)rOut;
  const float fIn = (float)rIn;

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
  if (spanContainsAngle(degStart, degEnd, 90.0f) && -fOut < fyMin) {
    fyMin = -fOut;
  }
  if (spanContainsAngle(degStart, degEnd, 270.0f) && fOut > fyMax) {
    fyMax = fOut;
  }

  int32_t yMin = (int32_t)floorf(fyMin) - 1;
  int32_t yMax = (int32_t)ceilf(fyMax) + 1;
  if (yMin < -rOut) {
    yMin = -rOut;
  }
  if (yMax > rOut) {
    yMax = rOut;
  }
  if (UI_CY + yMin < 0) {
    yMin = -UI_CY;
  }
  if (UI_CY + yMax >= UI_SIZE) {
    yMax = (UI_SIZE - 1) - UI_CY;
  }

  const int32_t rOut2 = rOut * (rOut + 1);
  const int32_t rIn2 = (rIn > 0) ? (rIn * (rIn - 1)) : 0;

  for (int32_t dy = yMin; dy <= yMax; dy++) {
    const int32_t y2 = dy * dy;
    const int32_t co = rOut2 - y2;
    if (co <= 0) {
      continue;
    }
    const int32_t xOut = isqrt32(co - 1);
    int32_t xLo = -xOut;
    int32_t xHi = xOut;

    /* Start half-plane (inclusive): uy0 * dx <= ux0 * dy */
    const int32_t rhs0 = ux0 * dy;
    if (uy0 > 0) {
      const int32_t lim = floorDivPos(rhs0, uy0);
      if (lim < xHi) {
        xHi = lim;
      }
    } else if (uy0 < 0) {
      const int32_t lim = ceilDivPos(-rhs0, -uy0);
      if (lim > xLo) {
        xLo = lim;
      }
    } else if (rhs0 < 0) {
      continue;
    }

    /* End half-plane (exclusive): uy1 * dx > ux1 * dy */
    const int32_t rhs1 = ux1 * dy;
    if (uy1 > 0) {
      const int32_t lim = floorDivPos(rhs1, uy1) + 1;
      if (lim > xLo) {
        xLo = lim;
      }
    } else if (uy1 < 0) {
      const int32_t lim = ceilDivPos(-rhs1, -uy1) - 1;
      if (lim < xHi) {
        xHi = lim;
      }
    } else if (rhs1 >= 0) {
      continue;
    }

    if (xLo > xHi) {
      continue;
    }

    const int32_t py = UI_CY + dy;
    const int32_t ci = rIn2 - y2;
    if (ci <= 0) {
      emitSectorSpan(tft, py, dy, xLo, xHi, rOut2, rIn2, ux0, uy0, ux1, uy1);
    } else {
      const int32_t xIn = isqrt32(ci - 1) + 1;
      const int32_t l1 = (-xIn < xHi) ? -xIn : xHi;
      if (xLo <= l1) {
        emitSectorSpan(tft, py, dy, xLo, l1, rOut2, rIn2, ux0, uy0, ux1, uy1);
      }
      const int32_t r0 = (xIn > xLo) ? xIn : xLo;
      if (r0 <= xHi) {
        emitSectorSpan(tft, py, dy, r0, xHi, rOut2, rIn2, ux0, uy0, ux1, uy1);
      }
    }
  }
}

static void fillSpanLocked(Tft &tft, int32_t rOut, int32_t rIn, float degStart,
                           float degEnd) {
  if (degEnd >= degStart || rOut < rIn || rOut <= 0) {
    return;
  }
  if (rIn < 0) {
    rIn = 0;
  }
  const float sweep = degStart - degEnd;
  if (sweep >= 359.999f) {
    fillFullAnnulus(tft, rOut, rIn);
  } else if (sweep <= 120.0f) {
    fillConvexSector(tft, rOut, rIn, degStart, degEnd);
  } else if (sweep <= 240.0f) {
    const float mid = degStart - sweep * 0.5f;
    fillConvexSector(tft, rOut, rIn, degStart, mid);
    fillConvexSector(tft, rOut, rIn, mid, degEnd);
  } else {
    const float a1 = degStart - sweep / 3.0f;
    const float a2 = degStart - (sweep * 2.0f) / 3.0f;
    fillConvexSector(tft, rOut, rIn, degStart, a1);
    fillConvexSector(tft, rOut, rIn, a1, a2);
    fillConvexSector(tft, rOut, rIn, a2, degEnd);
  }
}

ArcSpec arcSpecRpm() {
  return ArcSpec{UI_RPM_MAX,  UI_RPM_WARN,     UI_RPM_RED, UI_RPM_DIV,
                 ARC_R_OUT,   ARC_THICKNESS,   ARC_START_DEG, ARC_SWEEP_DEG,
                 ARC_GAP_DEG, ARC_DRAW_STEP_DEG, ARC_SHOW_TICKS, ARC_REV,
                 ARC_SYM, false, COL_OK};
}

ArcSpec arcSpecSpeed() {
  return ArcSpec{SPD_ARC_MAX,  SPD_ARC_WARN,     SPD_ARC_RED, SPD_ARC_DIV,
                 SPD_ARC_R_OUT, SPD_ARC_THICKNESS, SPD_ARC_START_DEG,
                 SPD_ARC_SWEEP_DEG, SPD_ARC_GAP_DEG, SPD_ARC_STEP_DEG,
                 SPD_ARC_SHOW_TICKS, SPD_ARC_REV, SPD_ARC_SYM, SPD_ARC_MONO,
                 SPD_ARC_COLOR};
}

int arcDivOf(const ArcSpec &s) {
  return (s.valueDiv < 1) ? 1 : s.valueDiv;
}

uint8_t arcKCountOf(const ArcSpec &s) {
  const int div = arcDivOf(s);
  const int n = s.valueMax / div;
  if (n < 1) {
    return 1;
  }
  return (n > 255) ? 255 : (uint8_t)n;
}

float arcStepDegOf(const ArcSpec &s) {
  return (s.drawStepDeg < 0.25f) ? 0.25f : s.drawStepDeg;
}

float arcGapSweepOf(const ArcSpec &s) {
  /* Gaps are part of «section divisions» — off → solid arc. */
  if (!s.showTicks || s.gapDeg <= 0.0f) {
    return 0.0f;
  }
  return s.gapDeg;
}

float arcSectionSweepOf(const ArcSpec &s) {
  const uint8_t kc = arcKCountOf(s);
  if (kc == 0) {
    return s.sweepDeg;
  }
  const float gaps = (float)(kc - 1) * arcGapSweepOf(s);
  float sec = (s.sweepDeg - gaps) / (float)kc;
  return (sec < 0.5f) ? 0.5f : sec;
}

uint16_t arcSectionStepsOf(const ArcSpec &s) {
  uint16_t n = (uint16_t)((arcSectionSweepOf(s) / arcStepDegOf(s)) + 0.5f);
  return (n < 1) ? 1 : n;
}

uint16_t arcWedgeCountOf(const ArcSpec &s) {
  return (uint16_t)arcKCountOf(s) * arcSectionStepsOf(s);
}

uint16_t arcWedgesForValue(const ArcSpec &s, int value) {
  const uint16_t n = arcWedgeCountOf(s);
  if (value <= 0) {
    return 0;
  }
  if (value >= s.valueMax) {
    return n;
  }
  return (uint16_t)(((uint32_t)value * (uint32_t)n) / (uint32_t)s.valueMax);
}

uint16_t arcColorForValue(const ArcSpec &s, int value) {
  if (s.mono) {
    return s.monoColor;
  }
  if (value >= s.valueRed) {
    return COL_ERR;
  }
  if (value >= s.valueWarn) {
    return COL_WARN;
  }
  return COL_OK;
}

void arcPolar(int r, float deg, int16_t &x, int16_t &y) {
  const float rad = deg * kDegToRad;
  x = (int16_t)(UI_CX + (int16_t)lroundf(cosf(rad) * (float)r));
  y = (int16_t)(UI_CY - (int16_t)lroundf(sinf(rad) * (float)r));
}

void arcFillSpanAt(Tft &tft, int rOut, int rIn, float degStart, float degEnd,
                   uint16_t color) {
  if (degEnd >= degStart || rOut < rIn || rOut <= 0) {
    return;
  }
  tft.startWrite();
  tft.setColor(color);
  fillSpanLocked(tft, rOut, rIn, degStart, degEnd);
  tft.endWrite();
}

static uint16_t colorForSection(const ArcSpec &s, const ArcMetrics &m,
                                uint8_t k) {
  if (s.symmetric) {
    /* Mirror zones from center: green mid → yellow → red at both tips. */
    if (m.kc <= 1) {
      return arcColorForValue(s, s.valueMax);
    }
    const float center = 0.5f * (float)(m.kc - 1);
    const float dist = fabsf((float)k - center);
    const float maxDist = (center > 0.0f) ? center : 1.0f;
    const int mark = (int)lroundf((dist / maxDist) * (float)s.valueMax);
    return arcColorForValue(s, mark);
  }
  const int mark = (int)(k + 1) * m.div;
  return arcColorForValue(s, mark);
}

static uint16_t colorForWedge(const ArcSpec &s, const ArcMetrics &m,
                              uint16_t w) {
  return colorForSection(s, m, (uint8_t)(w / m.secSteps));
}

static void drawTickLineAt(Tft &tft, const ArcSpec &s, const ArcMetrics &m,
                           uint8_t k) {
  const float deg = sectionEdgeDeg(s, m, k, 0);
  int16_t x0, y0, x1, y1;
  arcPolar(m.rIn, deg, x0, y0);
  arcPolar(s.rOut + 5, deg, x1, y1);
  tft.drawLine(x0, y0, x1, y1, COL_BG);
}

static void paintWedgeRange(Tft &tft, const ArcSpec &s, const ArcMetrics &m,
                            uint16_t w0, uint16_t w1, uint16_t color) {
  while (w0 < w1) {
    const uint8_t k = (uint8_t)(w0 / m.secSteps);
    const uint16_t secStart = (uint16_t)((uint16_t)k * m.secSteps);
    const uint16_t secEnd = (uint16_t)(secStart + m.secSteps);
    const uint16_t segEnd = (w1 < secEnd) ? w1 : secEnd;
    const uint16_t j0 = (uint16_t)(w0 - secStart);
    const uint16_t j1 = (uint16_t)(segEnd - secStart);
    const float a0 = sectionEdgeDeg(s, m, k, j0);
    const float a1 = sectionEdgeDeg(s, m, k, j1);
    tft.setColor(color);
    fillSpanLocked(tft, s.rOut, m.rIn, a0, a1);
    if (s.showTicks && m.gap <= 0.0f) {
      if (j0 == 0) {
        drawTickLineAt(tft, s, m, k);
      }
      if (j1 == m.secSteps) {
        drawTickLineAt(tft, s, m, (uint8_t)(k + 1));
      }
    }
    w0 = segEnd;
  }
}

/** Physical lit span for a fill-count (symmetric / reverse / normal). */
static void litSpan(const ArcSpec &s, uint16_t filled, uint16_t n,
                    uint16_t &lit0, uint16_t &lit1) {
  if (filled >= n) {
    lit0 = 0;
    lit1 = n;
    return;
  }
  if (s.symmetric) {
    lit0 = (uint16_t)((n - filled) / 2);
    lit1 = (uint16_t)(lit0 + filled);
    return;
  }
  if (s.reverse) {
    lit0 = (uint16_t)(n - filled);
    lit1 = n;
    return;
  }
  lit0 = 0;
  lit1 = filled;
}

static void paintPhysColored(Tft &tft, const ArcSpec &s, const ArcMetrics &m,
                             uint16_t p0, uint16_t p1) {
  if (p1 <= p0) {
    return;
  }
  uint16_t w = p0;
  while (w < p1) {
    const uint8_t psec = (uint8_t)(w / m.secSteps);
    const uint16_t col = colorForSection(s, m, psec);
    uint16_t e = (uint16_t)((uint16_t)(psec + 1) * m.secSteps);
    if (e > p1) {
      e = p1;
    }
    paintWedgeRange(tft, s, m, w, e, col);
    w = e;
  }
}

static void paintPhysTrack(Tft &tft, const ArcSpec &s, const ArcMetrics &m,
                           uint16_t p0, uint16_t p1,
                           uint16_t lit0, uint16_t lit1) {
  if (p1 <= p0) {
    return;
  }
  uint16_t w = p0;
  while (w < p1) {
    const uint8_t psec = (uint8_t)(w / m.secSteps);
    const uint16_t secStart = (uint16_t)((uint16_t)psec * m.secSteps);
    const uint16_t secEnd = (uint16_t)(secStart + m.secSteps);
    uint16_t e = secEnd;
    if (e > p1) {
      e = p1;
    }
    if (lit0 >= lit1 || lit1 <= secStart || lit0 >= secEnd) {
      paintWedgeRange(tft, s, m, secStart, secEnd, COL_TRACK);
    } else {
      paintWedgeRange(tft, s, m, w, e, COL_TRACK);
    }
    w = e;
  }
}

/** Map fill-count range [f0,f1) → physical wedge range (non-symmetric). */
static void paintFillRange(Tft &tft, const ArcSpec &s, const ArcMetrics &m,
                           uint16_t f0, uint16_t f1, uint16_t color) {
  if (f1 <= f0 || s.symmetric) {
    return;
  }
  if (!s.reverse) {
    paintWedgeRange(tft, s, m, f0, f1, color);
    return;
  }
  paintWedgeRange(tft, s, m, (uint16_t)(m.totalW - f1),
                  (uint16_t)(m.totalW - f0), color);
}

static void drawSectionTicksLocked(Tft &tft, const ArcSpec &s,
                                   const ArcMetrics &m) {
  if (!s.showTicks) {
    return;
  }
  for (uint8_t k = 0; k <= m.kc; k++) {
    drawTickLineAt(tft, s, m, k);
  }
}

static void clearGapsLocked(Tft &tft, const ArcSpec &s, const ArcMetrics &m) {
  if (m.gap <= 0.0f) {
    return;
  }
  tft.setColor(COL_BG);
  for (uint8_t k = 0; k + 1 < m.kc; k++) {
    const float gap0 = sectionEdgeDeg(s, m, k, m.secSteps);
    const float gap1 = sectionEdgeDeg(s, m, (uint8_t)(k + 1), 0);
    fillSpanLocked(tft, s.rOut, m.rIn, gap0, gap1);
  }
}

void arcDrawSectionTicksOf(Tft &tft, const ArcSpec &s) {
  if (!s.showTicks) {
    return;
  }
  const ArcMetrics m = computeMetrics(s);
  tft.startWrite();
  drawSectionTicksLocked(tft, s, m);
  tft.endWrite();
}

void arcClearGapsOf(Tft &tft, const ArcSpec &s) {
  const ArcMetrics m = computeMetrics(s);
  if (m.gap <= 0.0f) {
    return;
  }
  tft.startWrite();
  clearGapsLocked(tft, s, m);
  tft.endWrite();
}

void arcDrawGaugeOf(Tft &tft, const ArcSpec &s, int value) {
  const ArcMetrics m = computeMetrics(s);
  const uint16_t filled = arcWedgesForValue(s, value);
  uint16_t lit0 = 0;
  uint16_t lit1 = 0;
  litSpan(s, filled, m.totalW, lit0, lit1);

  tft.startWrite();
  for (uint8_t k = 0; k < m.kc; k++) {
    const uint16_t w0 = (uint16_t)((uint16_t)k * m.secSteps);
    const uint16_t w1 = (uint16_t)(w0 + m.secSteps);
    const float deg0 = sectionEdgeDeg(s, m, k, 0);
    const float deg1 = sectionEdgeDeg(s, m, k, m.secSteps);
    const uint16_t col = colorForSection(s, m, k);
    if (lit1 <= w0 || lit0 >= w1) {
      tft.setColor(COL_TRACK);
      fillSpanLocked(tft, s.rOut, m.rIn, deg0, deg1);
      continue;
    }
    if (lit0 <= w0 && lit1 >= w1) {
      tft.setColor(col);
      fillSpanLocked(tft, s.rOut, m.rIn, deg0, deg1);
      continue;
    }
    const uint16_t o0 = (lit0 > w0) ? lit0 : w0;
    const uint16_t o1 = (lit1 < w1) ? lit1 : w1;
    const float d0 = sectionEdgeDeg(s, m, k, (uint16_t)(o0 - w0));
    const float d1 = sectionEdgeDeg(s, m, k, (uint16_t)(o1 - w0));
    if (o0 > w0) {
      tft.setColor(COL_TRACK);
      fillSpanLocked(tft, s.rOut, m.rIn, deg0, d0);
    }
    if (o1 > o0) {
      tft.setColor(col);
      fillSpanLocked(tft, s.rOut, m.rIn, d0, d1);
    }
    if (w1 > o1) {
      tft.setColor(COL_TRACK);
      fillSpanLocked(tft, s.rOut, m.rIn, d1, deg1);
    }
  }
  clearGapsLocked(tft, s, m);
  drawSectionTicksLocked(tft, s, m);
  tft.endWrite();
}

void arcDrawCutoffOf(Tft &tft, const ArcSpec &s, int value, bool bright) {
  const ArcMetrics m = computeMetrics(s);
  const uint16_t filled = arcWedgesForValue(s, value);
  const uint16_t lit = bright ? COL_TEXT : COL_ERR;
  uint16_t lit0 = 0;
  uint16_t lit1 = 0;
  litSpan(s, filled, m.totalW, lit0, lit1);

  tft.startWrite();
  uint16_t w = lit0;
  while (w < lit1) {
    const uint8_t psec = (uint8_t)(w / m.secSteps);
    uint16_t e = (uint16_t)((uint16_t)(psec + 1) * m.secSteps);
    if (e > lit1) {
      e = lit1;
    }
    paintWedgeRange(tft, s, m, w, e, lit);
    w = e;
  }
  tft.endWrite();
}

uint16_t arcUpdateWedgesOf(Tft &tft, const ArcSpec &s, uint16_t fromW,
                           uint16_t toW, uint16_t maxWedges) {
  if (fromW == toW || maxWedges == 0) {
    return fromW;
  }
  const ArcMetrics m = computeMetrics(s);
  if (fromW > m.totalW) {
    fromW = m.totalW;
  }
  if (toW > m.totalW) {
    toW = m.totalW;
  }
  if (fromW == toW) {
    return fromW;
  }

  tft.startWrite();
  if (s.symmetric) {
    const uint16_t room =
        (toW > fromW) ? (uint16_t)(toW - fromW) : (uint16_t)(fromW - toW);
    const uint16_t step = (room > maxWedges) ? maxWedges : room;
    const uint16_t end =
        (toW > fromW) ? (uint16_t)(fromW + step) : (uint16_t)(fromW - step);
    uint16_t o0 = 0, o1 = 0, n0 = 0, n1 = 0;
    litSpan(s, fromW, m.totalW, o0, o1);
    litSpan(s, end, m.totalW, n0, n1);
    if (end > fromW) {
      paintPhysColored(tft, s, m, n0, o0);
      paintPhysColored(tft, s, m, o1, n1);
    } else {
      paintPhysTrack(tft, s, m, o0, n0, n0, n1);
      paintPhysTrack(tft, s, m, n1, o1, n0, n1);
    }
    tft.endWrite();
    return end;
  }

  if (toW > fromW) {
    const uint16_t room = (uint16_t)(toW - fromW);
    const uint16_t step = (room > maxWedges) ? maxWedges : room;
    const uint16_t end = (uint16_t)(fromW + step);
    uint16_t w = fromW;
    while (w < end) {
      /* Color / section follow physical dial position. */
      const uint16_t phys =
          s.reverse ? (uint16_t)(m.totalW - 1 - w) : w;
      const uint16_t col = colorForWedge(s, m, phys);
      const uint8_t psec = (uint8_t)(phys / m.secSteps);
      uint16_t e = (uint16_t)(w + 1);
      while (e < end) {
        const uint16_t p2 =
            s.reverse ? (uint16_t)(m.totalW - 1 - e) : e;
        if (colorForWedge(s, m, p2) != col ||
            (uint8_t)(p2 / m.secSteps) != psec) {
          break;
        }
        e++;
      }
      paintFillRange(tft, s, m, w, e, col);
      w = e;
    }
    tft.endWrite();
    return end;
  }

  const uint16_t room = (uint16_t)(fromW - toW);
  const uint16_t step = (room > maxWedges) ? maxWedges : room;
  const uint16_t end = (uint16_t)(fromW - step);
  uint16_t lit0 = 0, lit1 = 0;
  litSpan(s, end, m.totalW, lit0, lit1);
  uint16_t w = end;
  while (w < fromW) {
    const uint16_t phys =
        s.reverse ? (uint16_t)(m.totalW - 1 - w) : w;
    const uint8_t psec = (uint8_t)(phys / m.secSteps);
    uint16_t e = (uint16_t)(w + 1);
    while (e < fromW) {
      const uint16_t p2 =
          s.reverse ? (uint16_t)(m.totalW - 1 - e) : e;
      if ((uint8_t)(p2 / m.secSteps) != psec) {
        break;
      }
      e++;
    }
    const uint16_t secStart = (uint16_t)((uint16_t)psec * m.secSteps);
    const uint16_t secEnd = (uint16_t)(secStart + m.secSteps);
    if (lit0 >= lit1 || lit1 <= secStart || lit0 >= secEnd) {
      paintWedgeRange(tft, s, m, secStart, secEnd, COL_TRACK);
    } else {
      paintFillRange(tft, s, m, w, e, COL_TRACK);
    }
    w = e;
  }
  tft.endWrite();
  return end;
}

/* ---- RPM wrappers ---- */

int arcDivRpm() { return arcDivOf(arcSpecRpm()); }
uint8_t arcKCount() { return arcKCountOf(arcSpecRpm()); }
float arcStepDeg() { return arcStepDegOf(arcSpecRpm()); }
float arcGapSweep() { return arcGapSweepOf(arcSpecRpm()); }
float arcSectionSweep() { return arcSectionSweepOf(arcSpecRpm()); }

uint16_t arcGapSteps() {
  const ArcSpec s = arcSpecRpm();
  if (arcGapSweepOf(s) <= 0.0f) {
    return 0;
  }
  uint16_t n = (uint16_t)((arcGapSweepOf(s) / arcStepDegOf(s)) + 0.5f);
  return (n < 1) ? 1 : n;
}

uint16_t arcSectionSteps() { return arcSectionStepsOf(arcSpecRpm()); }
uint16_t arcWedgeCount() { return arcWedgeCountOf(arcSpecRpm()); }
uint16_t arcWedgesForRpm(int rpm) {
  return arcWedgesForValue(arcSpecRpm(), rpm);
}
uint16_t arcColorForRpm(int rpm) {
  return arcColorForValue(arcSpecRpm(), rpm);
}

void arcFillSpan(Tft &tft, float degStart, float degEnd, uint16_t color) {
  arcFillSpanAt(tft, ARC_R_OUT, ARC_R_IN, degStart, degEnd, color);
}

void arcClearGaps(Tft &tft) { arcClearGapsOf(tft, arcSpecRpm()); }
void arcDrawSectionTicks(Tft &tft) {
  arcDrawSectionTicksOf(tft, arcSpecRpm());
}
void arcDrawGauge(Tft &tft, int rpm) {
  arcDrawGaugeOf(tft, arcSpecRpm(), rpm);
}
void arcDrawCutoff(Tft &tft, int rpm, bool bright) {
  arcDrawCutoffOf(tft, arcSpecRpm(), rpm, bright);
}
uint16_t arcUpdateWedges(Tft &tft, uint16_t fromW, uint16_t toW,
                         uint16_t maxWedges) {
  return arcUpdateWedgesOf(tft, arcSpecRpm(), fromW, toW, maxWedges);
}
