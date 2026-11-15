#include "ui.h"

#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_font.h"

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
      delay(stepMs);
    }
  }
  for (int k = (int)kc - 1; k >= 0; k--) {
    bootPaintSection(tft, (uint8_t)k, COL_TRACK);
    if (stepMs) {
      delay(stepMs > 2 ? (uint8_t)(stepMs - 2) : stepMs);
    }
  }
  arcClearGaps(tft);
  arcDrawSectionTicks(tft);
}

static void bootShowVersion(Tft &tft) {
  uiDrawTextCentered(tft, "ENDURO", 150, UI_FONT_SIZE_BOOT, COL_TEXT, false);
  uiDrawTextCentered(tft, ENDURO_FW_VERSION, 192, UI_FONT_SIZE_BOOT, COL_DIM,
                     false);
  const uint16_t hold = UI_BOOT_HOLD_MS;
  if (hold) {
    delay(hold);
  }
  tft.fillRect(45, 135, 270, 82, COL_BG);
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
