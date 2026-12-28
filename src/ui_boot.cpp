#include "ui.h"

#include "boot_logo.h"
#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_font.h"
#include "ui_icons.h"
#include "ui_themes.h"

static void bootDelay(uint32_t ms) {
  while (ms > 0) {
    const uint32_t chunk = (ms > 50) ? 50 : ms;
    delay(chunk);
    ms -= chunk;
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

void uiDrawBootLogoOnly(Tft &tft) {
  const BootLogoRam &logo = bootLogoGet();
  if (logo.valid && logo.fmt == LOGO_FMT_JPG && logo.len > 0) {
    const int cy = (logo.h > 210) ? UI_CY : 146;
    tft.drawJpg(logo.data, logo.len, UI_CX, cy, 0, 0, 0, 0, 1.0f, 1.0f,
                lgfx::datum_t::middle_center);
  } else if (logo.valid && logo.fmt == LOGO_FMT_MONO && logo.w > 0 &&
             logo.h > 0) {
    const int16_t x0 = (int16_t)(UI_CX - (int)logo.w / 2);
    const int16_t y0 = (int16_t)(146 - (int)logo.h / 2);
    const uint16_t col = logo.color565 ? logo.color565 : COL_TEXT;
    tft.drawBitmap(x0, y0, logo.data, logo.w, logo.h, col, COL_BG);
  } else {
    uiDrawDefaultBootLogo(tft, UI_CX, 140, COL_TEXT, COL_ACCENT, COL_BG);
  }
}

static void bootShowSplash(Tft &tft, bool serviceDue) {
  const BootLogoRam &logo = bootLogoGet();
  const bool fullScreenJpg =
      UI_BOOT_LOGO && logo.valid && logo.fmt == LOGO_FMT_JPG && logo.h > 210;

  if (UI_BOOT_LOGO) {
    uiDrawBootLogoOnly(tft);
  }

  if (UI_BOOT_SHOW_VER && !fullScreenJpg) {
    const int textY = UI_BOOT_LOGO ? 228 : 150;
    const int verY = UI_BOOT_LOGO ? 260 : 192;
    uiDrawTextCentered(tft, "ENDURO", UI_CX, textY, UI_FONT_SIZE_BOOT, COL_TEXT,
                       false);
    uiDrawTextCentered(tft, ENDURO_FW_VERSION, UI_CX, verY,
                       UI_FONT_SIZE_BOOT * 0.8f, COL_DIM, false);
  }

  if (serviceDue) {
    uiDrawIconWrench(tft, UI_CX - 54, 296, COL_WARN, COL_BG);
    tft.setFont(&fonts::FreeSansBold12pt7b);
    tft.setTextSize(0.85f);
    tft.setTextColor(COL_WARN, COL_BG);
    tft.setTextDatum(middle_center);
    tft.drawString("SERVICE!", UI_CX + 12, 296);
  }

  const uint16_t hold = UI_BOOT_HOLD_MS;
  if (hold) {
    bootDelay(hold);
  }

  /* Cleanly clear splash area before main UI renders */
  if (UI_THEME_ID != THEME_CLASSIC) {
    uiThemeDrawChrome(tft, UI_THEME_ID);
  } else {
    tft.fillScreen(COL_BG);
    if (ARC_SHOW_OUTER_RING) {
      tft.drawCircle(UI_CX, UI_CY, UI_RING_R, COL_RING);
      tft.drawCircle(UI_CX, UI_CY, UI_RING_R - 1, COL_RING);
    }
  }
}

void uiBootAnim(Tft &tft, bool serviceDue) {
  if (UI_THEME_ID != THEME_CLASSIC) {
    const ThemeStyle th = uiThemeStyle(UI_THEME_ID);
    tft.fillScreen(th.bg);
    uiThemeDrawBezelDecor(tft, UI_THEME_ID);
    if (UI_BOOT_ANIM) {
      const uint8_t stepMs = UI_BOOT_STEP_MS;
      for (int i = 0; i < 18; i++) {
        const float a0 = 220.0f - (float)i * (260.0f / 18.0f);
        const float a1 = a0 - (260.0f / 18.0f);
        const uint16_t c =
            uiColorLerp565(th.ok, th.accent, (uint8_t)(i * 255 / 17));
        arcFillSpanAt(tft, 162, 150, a0, a1, c);
        if (stepMs) {
          bootDelay(stepMs);
        }
      }
      for (int i = 17; i >= 0; i--) {
        const float a0 = 220.0f - (float)i * (260.0f / 18.0f);
        const float a1 = a0 - (260.0f / 18.0f);
        arcFillSpanAt(tft, 162, 150, a0, a1, th.bg);
        if (stepMs) {
          bootDelay(stepMs > 2 ? (uint8_t)(stepMs - 2) : stepMs);
        }
      }
    }
    if (UI_BOOT_SHOW_VER || UI_BOOT_LOGO || serviceDue) {
      bootShowSplash(tft, serviceDue);
    } else {
      uiThemeDrawChrome(tft, UI_THEME_ID);
    }
    return;
  }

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
  if (UI_BOOT_SHOW_VER || UI_BOOT_LOGO || serviceDue) {
    bootShowSplash(tft, serviceDue);
  }
}
