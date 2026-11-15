#include "ui_arc.h"

#include <math.h>

#include "ui_colors.h"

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
  const float rad = deg * (3.14159265f / 180.0f);
  x = (int16_t)(UI_CX + (int16_t)lroundf(cosf(rad) * (float)r));
  y = (int16_t)(UI_CY - (int16_t)lroundf(sinf(rad) * (float)r));
}

static float toLgfxDeg(float mathDeg) {
  float a = -mathDeg;
  while (a < 0.0f) {
    a += 360.0f;
  }
  while (a >= 360.0f) {
    a -= 360.0f;
  }
  return a;
}

void arcFillSpanAt(Tft &tft, int rOut, int rIn, float degStart, float degEnd,
                   uint16_t color) {
  if (degEnd >= degStart || rOut < rIn) {
    return;
  }
  tft.fillArc(UI_CX, UI_CY, rOut, rIn, toLgfxDeg(degStart), toLgfxDeg(degEnd),
              color);
}

static int arcRIn(const ArcSpec &s) {
  return s.rOut - s.thickness;
}

static float wedgeWidthDeg(const ArcSpec &s) {
  return arcSectionSweepOf(s) / (float)arcSectionStepsOf(s);
}

static float wedgeDeg0(const ArcSpec &s, uint16_t w) {
  const uint16_t sec = arcSectionStepsOf(s);
  const uint16_t k = w / sec;
  const uint16_t j = w % sec;
  const float sectionStart =
      s.startDeg - (float)k * (arcSectionSweepOf(s) + arcGapSweepOf(s));
  return sectionStart - (float)j * wedgeWidthDeg(s);
}

static uint16_t colorForWedge(const ArcSpec &s, uint16_t w) {
  const uint16_t sec = arcSectionStepsOf(s);
  const uint16_t k = (uint16_t)(w / sec);
  if (s.symmetric) {
    /* Mirror zones from center: green mid → yellow → red at both tips. */
    const uint8_t kc = arcKCountOf(s);
    if (kc <= 1) {
      return arcColorForValue(s, s.valueMax);
    }
    const float center = 0.5f * (float)(kc - 1);
    const float dist = fabsf((float)k - center);
    const float maxDist = (center > 0.0f) ? center : 1.0f;
    const int mark =
        (int)lroundf((dist / maxDist) * (float)s.valueMax);
    return arcColorForValue(s, mark);
  }
  const int mark = (int)(k + 1) * arcDivOf(s);
  return arcColorForValue(s, mark);
}

static void paintWedgeRange(Tft &tft, const ArcSpec &s, uint16_t w0,
                            uint16_t w1, uint16_t color) {
  if (w1 <= w0) {
    return;
  }
  const float a0 = wedgeDeg0(s, w0);
  const float a1 = wedgeDeg0(s, (uint16_t)(w1 - 1)) - wedgeWidthDeg(s);
  arcFillSpanAt(tft, s.rOut, arcRIn(s), a0, a1, color);
}

/** Physical lit span for a fill-count (symmetric / reverse / normal). */
static void litSpan(const ArcSpec &s, uint16_t filled, uint16_t n, uint16_t &lit0,
                    uint16_t &lit1) {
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

static void paintPhysColored(Tft &tft, const ArcSpec &s, uint16_t p0,
                             uint16_t p1) {
  if (p1 <= p0) {
    return;
  }
  const uint16_t sec = arcSectionStepsOf(s);
  uint16_t w = p0;
  while (w < p1) {
    const uint16_t col = colorForWedge(s, w);
    const uint16_t psec = (uint16_t)(w / sec);
    uint16_t e = (uint16_t)(w + 1);
    while (e < p1 && colorForWedge(s, e) == col &&
           (uint16_t)(e / sec) == psec) {
      e++;
    }
    paintWedgeRange(tft, s, w, e, col);
    w = e;
  }
}

static void paintPhysTrack(Tft &tft, const ArcSpec &s, uint16_t p0,
                           uint16_t p1) {
  if (p1 <= p0) {
    return;
  }
  const uint16_t sec = arcSectionStepsOf(s);
  uint16_t w = p0;
  while (w < p1) {
    const uint16_t psec = (uint16_t)(w / sec);
    uint16_t e = (uint16_t)(w + 1);
    while (e < p1 && (uint16_t)(e / sec) == psec) {
      e++;
    }
    paintWedgeRange(tft, s, w, e, COL_TRACK);
    w = e;
  }
}

/** Map fill-count range [f0,f1) → physical wedge range (non-symmetric). */
static void paintFillRange(Tft &tft, const ArcSpec &s, uint16_t f0, uint16_t f1,
                           uint16_t color) {
  if (f1 <= f0) {
    return;
  }
  if (s.symmetric) {
    return;
  }
  if (!s.reverse) {
    paintWedgeRange(tft, s, f0, f1, color);
    return;
  }
  const uint16_t n = arcWedgeCountOf(s);
  paintWedgeRange(tft, s, (uint16_t)(n - f1), (uint16_t)(n - f0), color);
}

void arcDrawSectionTicksOf(Tft &tft, const ArcSpec &s) {
  if (!s.showTicks) {
    return;
  }
  const float sec = arcSectionSweepOf(s);
  const float gap = arcGapSweepOf(s);
  const uint8_t kc = arcKCountOf(s);
  const int rIn = arcRIn(s);
  for (uint8_t k = 0; k <= kc; k++) {
    const float deg = s.startDeg - (float)k * (sec + gap);
    int16_t x0, y0, x1, y1;
    arcPolar(rIn, deg, x0, y0);
    arcPolar(s.rOut + 5, deg, x1, y1);
    tft.drawLine(x0, y0, x1, y1, COL_BG);
  }
}

void arcClearGapsOf(Tft &tft, const ArcSpec &s) {
  const float sec = arcSectionSweepOf(s);
  const float gap = arcGapSweepOf(s);
  if (gap <= 0.0f) {
    return;
  }
  const uint8_t kc = arcKCountOf(s);
  for (uint8_t k = 0; k + 1 < kc; k++) {
    const float gap0 = s.startDeg - (float)k * (sec + gap) - sec;
    arcFillSpanAt(tft, s.rOut, arcRIn(s), gap0, gap0 - gap, COL_BG);
  }
}

void arcDrawGaugeOf(Tft &tft, const ArcSpec &s, int value) {
  const uint16_t filled = arcWedgesForValue(s, value);
  const uint16_t n = arcWedgeCountOf(s);
  uint16_t lit0 = 0;
  uint16_t lit1 = 0;
  litSpan(s, filled, n, lit0, lit1);
  const uint16_t sec = arcSectionStepsOf(s);
  const uint8_t kc = arcKCountOf(s);
  const float secSweep = arcSectionSweepOf(s);
  const float gap = arcGapSweepOf(s);
  const int rIn = arcRIn(s);
  for (uint8_t k = 0; k < kc; k++) {
    const uint16_t w0 = (uint16_t)(k * sec);
    const uint16_t w1 = (uint16_t)(w0 + sec);
    const float deg0 = s.startDeg - (float)k * (secSweep + gap);
    const uint16_t col = colorForWedge(s, w0);
    if (lit1 <= w0 || lit0 >= w1) {
      arcFillSpanAt(tft, s.rOut, rIn, deg0, deg0 - secSweep, COL_TRACK);
      continue;
    }
    if (lit0 <= w0 && lit1 >= w1) {
      arcFillSpanAt(tft, s.rOut, rIn, deg0, deg0 - secSweep, col);
      continue;
    }
    const uint16_t o0 = (lit0 > w0) ? lit0 : w0;
    const uint16_t o1 = (lit1 < w1) ? lit1 : w1;
    const float d0 =
        deg0 - ((float)(o0 - w0) / (float)sec) * secSweep;
    const float d1 =
        deg0 - ((float)(o1 - w0) / (float)sec) * secSweep;
    if (o0 > w0) {
      arcFillSpanAt(tft, s.rOut, rIn, deg0, d0, COL_TRACK);
    }
    if (o1 > o0) {
      arcFillSpanAt(tft, s.rOut, rIn, d0, d1, col);
    }
    if (w1 > o1) {
      arcFillSpanAt(tft, s.rOut, rIn, d1, deg0 - secSweep, COL_TRACK);
    }
  }
  arcClearGapsOf(tft, s);
  arcDrawSectionTicksOf(tft, s);
}

void arcDrawCutoffOf(Tft &tft, const ArcSpec &s, int value, bool bright) {
  const uint16_t filled = arcWedgesForValue(s, value);
  const uint16_t n = arcWedgeCountOf(s);
  const uint16_t lit = bright ? COL_TEXT : COL_ERR;
  uint16_t lit0 = 0;
  uint16_t lit1 = 0;
  litSpan(s, filled, n, lit0, lit1);
  const uint16_t sec = arcSectionStepsOf(s);
  uint16_t w = lit0;
  while (w < lit1) {
    uint16_t e = (uint16_t)(w + 1);
    while (e < lit1 && (e / sec) == (w / sec)) {
      e++;
    }
    paintWedgeRange(tft, s, w, e, lit);
    w = e;
  }
}

uint16_t arcUpdateWedgesOf(Tft &tft, const ArcSpec &s, uint16_t fromW,
                           uint16_t toW, uint16_t maxWedges) {
  if (fromW == toW || maxWedges == 0) {
    return fromW;
  }
  const uint16_t n = arcWedgeCountOf(s);
  if (s.symmetric) {
    const uint16_t room =
        (toW > fromW) ? (uint16_t)(toW - fromW) : (uint16_t)(fromW - toW);
    const uint16_t step = (room > maxWedges) ? maxWedges : room;
    const uint16_t end =
        (toW > fromW) ? (uint16_t)(fromW + step) : (uint16_t)(fromW - step);
    uint16_t o0 = 0, o1 = 0, n0 = 0, n1 = 0;
    litSpan(s, fromW, n, o0, o1);
    litSpan(s, end, n, n0, n1);
    if (end > fromW) {
      paintPhysColored(tft, s, n0, o0);
      paintPhysColored(tft, s, o1, n1);
    } else {
      paintPhysTrack(tft, s, o0, n0);
      paintPhysTrack(tft, s, n1, o1);
    }
    return end;
  }
  const uint16_t sec = arcSectionStepsOf(s);
  if (toW > fromW) {
    const uint16_t room = (uint16_t)(toW - fromW);
    const uint16_t step = (room > maxWedges) ? maxWedges : room;
    const uint16_t end = (uint16_t)(fromW + step);
    uint16_t w = fromW;
    while (w < end) {
      /* Color / section follow physical dial position. */
      const uint16_t phys =
          s.reverse ? (uint16_t)(n - 1 - w) : w;
      const uint16_t col = colorForWedge(s, phys);
      const uint16_t psec = (uint16_t)(phys / sec);
      uint16_t e = (uint16_t)(w + 1);
      while (e < end) {
        const uint16_t p2 =
            s.reverse ? (uint16_t)(n - 1 - e) : e;
        if (colorForWedge(s, p2) != col ||
            (uint16_t)(p2 / sec) != psec) {
          break;
        }
        e++;
      }
      paintFillRange(tft, s, w, e, col);
      w = e;
    }
    return end;
  }
  const uint16_t room = (uint16_t)(fromW - toW);
  const uint16_t step = (room > maxWedges) ? maxWedges : room;
  const uint16_t end = (uint16_t)(fromW - step);
  uint16_t w = end;
  while (w < fromW) {
    const uint16_t phys =
        s.reverse ? (uint16_t)(n - 1 - w) : w;
    const uint16_t psec = (uint16_t)(phys / sec);
    uint16_t e = (uint16_t)(w + 1);
    while (e < fromW) {
      const uint16_t p2 =
          s.reverse ? (uint16_t)(n - 1 - e) : e;
      if ((uint16_t)(p2 / sec) != psec) {
        break;
      }
      e++;
    }
    paintFillRange(tft, s, w, e, COL_TRACK);
    w = e;
  }
  if (end > 0) {
    const uint16_t edge = (uint16_t)(end - 1);
    const uint16_t phys =
        s.reverse ? (uint16_t)(n - 1 - edge) : edge;
    paintFillRange(tft, s, edge, end, colorForWedge(s, phys));
  }
  if (end < fromW) {
    paintFillRange(tft, s, end, (uint16_t)(end + 1), COL_TRACK);
  }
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
