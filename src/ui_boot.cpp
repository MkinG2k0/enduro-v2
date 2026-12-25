#include "ui.h"

#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_font.h"

static void bootDelay(uint32_t ms) {
  while (ms > 0) {
    const uint32_t chunk = (ms > 50) ? 50 : ms;
    delay(chunk);
    ms -= chunk;
#if defined(ARDUINO_ARCH_RP2040)
    rp2040.wdt_reset();
#endif
  }
}

static void bootClearBox(Tft &tft, int16_t x, int16_t y, uint16_t w,
                         uint16_t h) {
  if (w == 0 || h == 0) {
    return;
  }
  int32_t x0 = (int32_t)x - 2;
  int32_t y0 = (int32_t)y - 2;
  int32_t x1 = (int32_t)x + (int32_t)w + 2;
  int32_t y1 = (int32_t)y + (int32_t)h + 2;
  if (x0 < 0) {
    x0 = 0;
  }
  if (y0 < 0) {
    y0 = 0;
  }
  if (x1 > UI_SIZE) {
    x1 = UI_SIZE;
  }
  if (y1 > UI_SIZE) {
    y1 = UI_SIZE;
  }
  if (x1 > x0 && y1 > y0) {
    tft.fillRect((int16_t)x0, (int16_t)y0, (int16_t)(x1 - x0),
                 (int16_t)(y1 - y0), COL_BG);
  }
}

static void bootPaintSection(Tft &tft, uint8_t k, uint16_t color) {
  const float sec = arcSectionSweep();
  const float gap = arcGapSweep();
  const float deg0 = ARC_START_DEG - (float)k * (sec + gap);
  arcFillSpan(tft, deg0, deg0 - sec, color);
}

static void bootSweep(Tft &tft) {
  const uint8_t kc = arcKCount();
  const uint8_t stepMs = UI_BOOT_STEP_MS;
  for (uint8_t k = 0; k < kc; k++) {
    bootPaintSection(tft, k, arcColorForRpm((int)((k + 1) * arcDivRpm())));
    if (stepMs) {
      bootDelay(stepMs);
    }
  }
  for (int k = (int)kc - 1; k >= 0; k--) {
    bootPaintSection(tft, (uint8_t)k, COL_TRACK);
    if (stepMs) {
      bootDelay(stepMs > 2 ? (uint8_t)(stepMs - 2) : stepMs);
    }
  }
  arcClearGaps(tft);
  arcDrawSectionTicks(tft);
}

static void bootShowVersion(Tft &tft) {
  int16_t x1 = 0, y1 = 0, x2 = 0, y2 = 0;
  uint16_t w1 = 0, h1 = 0, w2 = 0, h2 = 0;
  uiDrawTextCentered(tft, "ENDURO", UI_CX, 150, UI_FONT_SIZE_BOOT, COL_TEXT,
                     false, &x1, &y1, &w1, &h1);
  uiDrawTextCentered(tft, ENDURO_FW_VERSION, UI_CX, 192, UI_FONT_SIZE_BOOT,
                     COL_DIM, false, &x2, &y2, &w2, &h2);
  const uint16_t hold = UI_BOOT_HOLD_MS;
  if (hold) {
    bootDelay(hold);
  }
  bootClearBox(tft, x1, y1, w1, h1);
  bootClearBox(tft, x2, y2, w2, h2);
}

void uiBootAnim(Tft &tft, uint8_t blkPin) {
  digitalWrite(blkPin, HIGH);
  tft.fillScreen(COL_BG);
  if (ARC_SHOW_OUTER_RING) {
    tft.drawCircle(UI_CX, UI_CY, UI_RING_R, COL_RING);
    tft.drawCircle(UI_CX, UI_CY, UI_RING_R - 1, COL_RING);
  }
  if (UI_SHOW_ARC) {
    arcDrawGauge(tft, 0);
  }
  if (UI_SHOW_SPD_ARC) {
    arcDrawGaugeOf(tft, arcSpecSpeed(), 0);
  }

  if (UI_SHOW_ARC && UI_BOOT_ANIM) {
    bootSweep(tft);
  }
  if (UI_BOOT_SHOW_VER) {
    bootShowVersion(tft);
  }
}
