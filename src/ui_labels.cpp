#include "ui_labels.h"

#include "ui_arc.h"
#include "ui_colors.h"
#include "ui_font.h"

static TextSlot g_spdSlot = {};
static TextSlot g_rpmSlot = {};
static TextSlot g_gearSlot = {};

/* Off-screen buffer for large speed digits — one SPI blit instead of
 * clearRect + Free-font drawString on the panel (main hitch source). */
static LGFX_Sprite g_spdSpr;
static bool g_spdSprReady = false;
static uint16_t g_spdSprW = 0;
static uint16_t g_spdSprH = 0;

static void releaseSpeedSpr() {
  if (g_spdSprReady) {
    g_spdSpr.deleteSprite();
    g_spdSprReady = false;
    g_spdSprW = 0;
    g_spdSprH = 0;
  }
}

static void clearOutside(Tft &tft, const TextSlot &old, int16_t x, int16_t y,
                         uint16_t w, uint16_t h) {
  if (!old.valid) {
    return;
  }
  const int16_t ox2 = (int16_t)(old.x + (int16_t)old.w);
  const int16_t oy2 = (int16_t)(old.y + (int16_t)old.h);
  const int16_t nx2 = (int16_t)(x + (int16_t)w);
  const int16_t ny2 = (int16_t)(y + (int16_t)h);

  if (old.y < y) {
    tft.fillRect(old.x, old.y, (int16_t)old.w, (int16_t)(y - old.y), COL_BG);
  }
  if (oy2 > ny2) {
    tft.fillRect(old.x, ny2, (int16_t)old.w, (int16_t)(oy2 - ny2), COL_BG);
  }
  if (old.x < x) {
    const int16_t top = (old.y > y) ? old.y : y;
    const int16_t bot = (oy2 < ny2) ? oy2 : ny2;
    if (bot > top) {
      tft.fillRect(old.x, top, (int16_t)(x - old.x), (int16_t)(bot - top),
                   COL_BG);
    }
  }
  if (ox2 > nx2) {
    const int16_t top = (old.y > y) ? old.y : y;
    const int16_t bot = (oy2 < ny2) ? oy2 : ny2;
    if (bot > top) {
      tft.fillRect(nx2, top, (int16_t)(ox2 - nx2), (int16_t)(bot - top),
                   COL_BG);
    }
  }
}

static void trimSides(Tft &tft, const TextSlot &old, int16_t x, int16_t y,
                      uint16_t w, uint16_t h) {
  (void)y;
  (void)h;
  if (!old.valid) {
    return;
  }
  const int16_t ox2 = (int16_t)(old.x + (int16_t)old.w);
  const int16_t nx2 = (int16_t)(x + (int16_t)w);
  if (old.x < x) {
    tft.fillRect(old.x, old.y, (int16_t)(x - old.x), (int16_t)old.h, COL_BG);
  }
  if (ox2 > nx2) {
    tft.fillRect(nx2, old.y, (int16_t)(ox2 - nx2), (int16_t)old.h, COL_BG);
  }
}

static void paintCentered(Tft &tft, TextSlot &slot, const char *text,
                          int anchorX, int anchorY, float size, uint16_t color,
                          bool vCenter) {
  int16_t x = 0;
  int16_t y = 0;
  uint16_t w = 0;
  uint16_t h = 0;

  if (g_ui.fontId == 0) {
    /* GLCD opaque cells — trim only width leftovers (9↔10). */
    uiDrawTextCentered(tft, text, anchorX, anchorY, size, color, vCenter, &x,
                       &y, &w, &h);
    trimSides(tft, slot, x, y, w, h);
  } else {
    /* Measure → clear only overhang → opaque redraw (no full-slot flash). */
    tft.setFont(uiFontFace());
    const float s = (size < 0.25f) ? 0.25f : size;
    tft.setTextSize(s);
    w = (uint16_t)tft.textWidth(text);
    h = (uint16_t)tft.fontHeight();
    x = (int16_t)(anchorX - (int16_t)w / 2);
    y = vCenter ? (int16_t)(anchorY - (int16_t)h / 2) : (int16_t)anchorY;
    clearOutside(tft, slot, x, y, w, h);
    tft.setTextColor(color, COL_BG);
    tft.setTextDatum(vCenter ? middle_center : top_center);
    tft.drawString(text, anchorX, anchorY);
  }

  slot.x = x;
  slot.y = y;
  slot.w = w;
  slot.h = h;
  slot.valid = (w > 0 && h > 0);
}

static bool ensureSpeedSpr(uint16_t needW, uint16_t needH) {
  if (g_spdSprReady && g_spdSprW >= needW && g_spdSprH >= needH) {
    return true;
  }
  releaseSpeedSpr();
  g_spdSpr.setColorDepth(16);
  if (!g_spdSpr.createSprite(needW, needH)) {
    return false;
  }
  g_spdSprW = needW;
  g_spdSprH = needH;
  g_spdSprReady = true;
  return true;
}

void uiLabelsReset() {
  g_spdSlot.valid = false;
  g_rpmSlot.valid = false;
  g_gearSlot.valid = false;
  releaseSpeedSpr();
}

void uiPaintSpeed(Tft &tft, int speedKmh) {
  if (!UI_SHOW_SPEED) {
    return;
  }
  char buf[8];
  if (speedKmh < 0) {
    speedKmh = 0;
  }
  if (speedKmh > 999) {
    speedKmh = 999;
  }
  itoa(speedKmh, buf, 10);

  /* Fast path: Font0 stays on-panel (cheap opaque cells). */
  if (g_ui.fontId == 0) {
    paintCentered(tft, g_spdSlot, buf, UI_SPD_X, UI_SPD_Y, UI_FONT_SIZE_SPEED,
                  COL_TEXT, true);
    return;
  }

  tft.setFont(uiFontFace());
  const float s =
      (UI_FONT_SIZE_SPEED < 0.25f) ? 0.25f : UI_FONT_SIZE_SPEED;
  tft.setTextSize(s);
  /* Size sprite for widest "999" so digit-count changes never realloc mid-ride. */
  const uint16_t maxW = (uint16_t)tft.textWidth("999");
  const uint16_t maxH = (uint16_t)tft.fontHeight();
  if (maxW == 0 || maxH == 0) {
    paintCentered(tft, g_spdSlot, buf, UI_SPD_X, UI_SPD_Y, UI_FONT_SIZE_SPEED,
                  COL_TEXT, true);
    return;
  }

  if (!ensureSpeedSpr(maxW, maxH)) {
    paintCentered(tft, g_spdSlot, buf, UI_SPD_X, UI_SPD_Y, UI_FONT_SIZE_SPEED,
                  COL_TEXT, true);
    return;
  }

  g_spdSpr.setFont(uiFontFace());
  g_spdSpr.setTextSize(s);
  g_spdSpr.setTextDatum(middle_center);
  g_spdSpr.setTextColor(COL_TEXT, COL_BG);
  g_spdSpr.fillSprite(COL_BG);
  g_spdSpr.drawString(buf, (int32_t)(maxW / 2), (int32_t)(maxH / 2));

  const int16_t x = (int16_t)(UI_SPD_X - (int16_t)maxW / 2);
  const int16_t y = (int16_t)(UI_SPD_Y - (int16_t)maxH / 2);
  clearOutside(tft, g_spdSlot, x, y, maxW, maxH);
  g_spdSpr.pushSprite(&tft, x, y);

  g_spdSlot.x = x;
  g_spdSlot.y = y;
  g_spdSlot.w = maxW;
  g_spdSlot.h = maxH;
  g_spdSlot.valid = true;
}

void uiPaintRpmNum(Tft &tft, int rpm) {
  if (!UI_SHOW_RPM) {
    return;
  }
  char buf[8];
  itoa(rpm, buf, 10);
  paintCentered(tft, g_rpmSlot, buf, UI_RPM_X, UI_RPM_Y, UI_FONT_SIZE_RPM,
                COL_DIM, false);
}

void uiPaintGear(Tft &tft, int gear) {
  if (!UI_SHOW_GEAR) {
    return;
  }
  char gbuf[2];
  uint16_t gcol = COL_OK;
  if (gear < 0 || gear > 6) {
    gbuf[0] = '-';
    gbuf[1] = 0;
    gcol = COL_ERR;
  } else if (gear == 0) {
    gbuf[0] = 'N';
    gbuf[1] = 0;
    gcol = COL_ACCENT;
  } else {
    gbuf[0] = (char)('0' + gear);
    gbuf[1] = 0;
  }
  paintCentered(tft, g_gearSlot, gbuf, UI_GEAR_X, UI_GEAR_Y, UI_FONT_SIZE_GEAR,
                gcol, false);
}

void uiPaintHb(Tft &tft, bool hb) {
  if (!UI_SHOW_HB) {
    return;
  }
  const float half = UI_HB_SWEEP_DEG * 0.5f;
  arcFillSpanAt(tft, UI_HB_R_OUT, UI_HB_R_IN, UI_HB_CENTER_DEG + half,
                UI_HB_CENTER_DEG - half, hb ? COL_HB : COL_TRACK);
}

void uiPaintLabels(Tft &tft, int speedKmh, int rpmShown, int gear, bool hb) {
  uiPaintRpmNum(tft, rpmShown);
  uiPaintSpeed(tft, speedKmh);
  uiPaintGear(tft, gear);
  uiPaintHb(tft, hb);
}
