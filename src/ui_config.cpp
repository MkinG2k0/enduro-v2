#include "ui_config.h"

#include <EEPROM.h>
#include <stddef.h>
#include <string.h>

/* GC9B72 360×360 — preset from Enduro Studio (v20) */
static const UiCfg kUiDefaults = {
    12000, 5000, 8000, 1000, 165, 15, 220.0f, 260.0f, 3.5f, 2.0f,
    false /* rev */, false /* sym */, false, true /* ticks */, true, true, true,
    true, true, 8 /* Roboto Bold VLW smooth */,
    3.05f, 0.8f, 1.8f, 1.0f, 72, 248, -90.0f, 40.0f, 165, 10,
    false, true, 400, 12,
    false, 8000, 120,
    /* speed arc — solid, mono white by default */
    true, 200, 120, 160, 20, 140, 8, 220.0f, 260.0f, 0.0f, 2.0f,
    false /* spdRev */, false /* spdSym */, false,
    true /* spdMono */, 0xFFFF /* white */,
    /* v18: rotation, wheel radius/PPR, XY positions, RGB565 palette */
    0 /* rotation */, 347 /* wheelRadiusMm */, 1 /* spdPpr */, 1.0f /* rpmPpr */,
    180 /* spdX */, 176 /* spdY */, 180 /* rpmX */, 180 /* gearX */,
    0x0000 /* colBg */, 0x4208 /* colRing */, 0x2104 /* colTrack */,
    0x07E0 /* colOk */, 0xFFE0 /* colWarn */, 0xF800 /* colErr */,
    0xFFFF /* colText */, 0x7BEF /* colDim */, 0x07FF /* colAccent */,
    0x5CDF /* colHb */,
    /* v19: backlight PWM, widget slot, service interval, boot logo, blackbox */
    100 /* brightDay */, 35 /* brightNight */, false /* nightMode */,
    false /* nightAutoHb */, true /* showWidget */, 0 /* widgetMode: Hours */,
    180 /* widgetX */, 312 /* widgetY */, 0.72f /* szWidget */,
    15 /* serviceIntHr */, true /* bootLogo */, true /* logAuto */,
    2 /* logHz */,
    /* v20: visual theme & smooth animations */
    THEME_CLASSIC /* themeId */, true /* smoothAnim */,
    /* v21: per-theme custom overrides (all disabled = built-in defaults) */
    {},
};

UiCfg g_ui = kUiDefaults;

static constexpr int kEepromBase = 0;
static constexpr uint16_t kEepromMagic = 0xE201;
static constexpr uint8_t kEepromVerV19 = 19;
static constexpr uint8_t kEepromVerPrev = 20; /* v20 -> v21 migration */
static constexpr uint8_t kEepromVer = 21;     /* v21: themeCustom[7] */
static constexpr size_t kEepromBytes = 768;

struct EepromUiHdr {
  uint16_t magic;
  uint8_t ver;
  uint8_t reserved;
};

static_assert(sizeof(EepromUiHdr) + sizeof(UiCfg) + sizeof(uint16_t) <=
                  kEepromBytes,
              "UiCfg exceeds EEPROM");

static uint16_t crc16(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : (crc >> 1);
    }
  }
  return crc;
}

static void eepromReady() {
#if defined(ARDUINO_ARCH_RP2040)
  static bool started = false;
  if (!started) {
    EEPROM.begin(kEepromBytes);
    started = true;
  }
#endif
}

static int clampInt(int v, int lo, int hi) {
  return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static float clampFloat(float v, float lo, float hi) {
  if (!(v >= lo)) {
    return lo;
  }
  return (v > hi) ? hi : v;
}

void uiCfgSanitize(UiCfg &c) {
  c.rpmMax = clampInt(c.rpmMax, 100, 30000);
  c.rpmDiv = clampInt(c.rpmDiv, 1, c.rpmMax);
  c.spdMax = clampInt(c.spdMax, 1, 999);
  c.spdDiv = clampInt(c.spdDiv, 1, c.spdMax);
  c.rOut = clampInt(c.rOut, 4, UI_SIZE / 2);
  c.spdROut = clampInt(c.spdROut, 4, UI_SIZE / 2);
  c.hbROut = clampInt(c.hbROut, 4, UI_SIZE / 2);
  c.thickness = clampInt(c.thickness, 1, c.rOut - 1);
  c.spdThick = clampInt(c.spdThick, 1, c.spdROut - 1);
  c.hbThickness = clampInt(c.hbThickness, 1, c.hbROut - 1);
  c.sweepDeg = clampFloat(c.sweepDeg, 1.0f, 360.0f);
  c.spdSweepDeg = clampFloat(c.spdSweepDeg, 1.0f, 360.0f);
  c.hbSweepDeg = clampFloat(c.hbSweepDeg, 1.0f, 360.0f);
  c.drawStepDeg = clampFloat(c.drawStepDeg, 0.25f, 30.0f);
  c.spdStepDeg = clampFloat(c.spdStepDeg, 0.25f, 30.0f);
  c.gapDeg = clampFloat(c.gapDeg, 0.0f, 30.0f);
  c.spdGapDeg = clampFloat(c.spdGapDeg, 0.0f, 30.0f);
  if (c.fontId > UI_FONT_MAX_ID) {
    c.fontId = UI_FONT_MAX_ID;
  }
  c.szSpeed = clampFloat(c.szSpeed, 0.25f, 6.0f);
  c.szRpm = clampFloat(c.szRpm, 0.25f, 6.0f);
  c.szGear = clampFloat(c.szGear, 0.25f, 6.0f);
  c.szBoot = clampFloat(c.szBoot, 0.25f, 6.0f);
  if (c.cutOffMs < 40) {
    c.cutOffMs = 40;
  } else if (c.cutOffMs > 250) {
    c.cutOffMs = 250;
  }
  if (c.bootHoldMs > 5000) {
    c.bootHoldMs = 5000;
  }
  c.rotation = (uint8_t)(c.rotation & 3u);
  if (c.wheelRadiusMm < 100) {
    c.wheelRadiusMm = 100;
  } else if (c.wheelRadiusMm > 600) {
    c.wheelRadiusMm = 600;
  }
  if (c.spdPpr < 1) {
    c.spdPpr = 1;
  } else if (c.spdPpr > 64) {
    c.spdPpr = 64;
  }
  c.rpmPpr = clampFloat(c.rpmPpr, 0.25f, 8.0f);
  c.spdX = clampInt(c.spdX, 0, UI_SIZE);
  c.spdY = clampInt(c.spdY, 0, UI_SIZE);
  c.rpmX = clampInt(c.rpmX, 0, UI_SIZE);
  c.rpmY = clampInt(c.rpmY, 0, UI_SIZE);
  c.gearX = clampInt(c.gearX, 0, UI_SIZE);
  c.gearY = clampInt(c.gearY, 0, UI_SIZE);
  /* v19 */
  if (c.brightDay < 10) {
    c.brightDay = 10;
  } else if (c.brightDay > 100) {
    c.brightDay = 100;
  }
  if (c.brightNight < 5) {
    c.brightNight = 5;
  } else if (c.brightNight > 100) {
    c.brightNight = 100;
  }
  if (c.widgetMode >= WIDGET_COUNT) {
    c.widgetMode = 0;
  }
  c.widgetX = clampInt(c.widgetX, 0, UI_SIZE);
  c.widgetY = clampInt(c.widgetY, 0, UI_SIZE);
  c.szWidget = clampFloat(c.szWidget, 0.25f, 3.0f);
  if (c.serviceIntHr < 1) {
    c.serviceIntHr = 1;
  } else if (c.serviceIntHr > 500) {
    c.serviceIntHr = 500;
  }
  if (c.logHz < 1) {
    c.logHz = 1;
  } else if (c.logHz > 5) {
    c.logHz = 5;
  }
  /* v20 */
  if (c.themeId >= THEME_COUNT) {
    c.themeId = THEME_CLASSIC;
  }
  /* v21 */
  for (uint8_t i = 0; i < THEME_COUNT - 1; i++) {
    ThemeOverride &ov = c.themeCustom[i];
    ov.enabled = ov.enabled ? 1 : 0;
    if (ov.cardRadius > 24) {
      ov.cardRadius = 24;
    }
    auto clOff = [](int8_t v) -> int8_t {
      return (v < -120) ? -120 : ((v > 120) ? 120 : v);
    };
    auto clPct = [](uint8_t v) -> uint8_t {
      if (v == 0) return 100;
      return (v < 50) ? 50 : ((v > 160) ? 160 : v);
    };
    ov.spdDx = clOff(ov.spdDx);   ov.spdDy = clOff(ov.spdDy);
    ov.rpmDx = clOff(ov.rpmDx);   ov.rpmDy = clOff(ov.rpmDy);
    ov.gearDx = clOff(ov.gearDx); ov.gearDy = clOff(ov.gearDy);
    ov.widDx = clOff(ov.widDx);   ov.widDy = clOff(ov.widDy);
    ov.hbDx = clOff(ov.hbDx);     ov.hbDy = clOff(ov.hbDy);
    ov.spdPct = clPct(ov.spdPct);
    ov.rpmPct = clPct(ov.rpmPct);
    ov.gearPct = clPct(ov.gearPct);
    ov.widPct = clPct(ov.widPct);
  }
}

void uiCfgReset() { g_ui = kUiDefaults; }

bool uiCfgLoad() {
  eepromReady();
  EepromUiHdr hdr;
  EEPROM.get(kEepromBase, hdr);
  if (hdr.magic != kEepromMagic) {
    return false;
  }
  const int cfgAddr = kEepromBase + (int)sizeof(hdr);

  if (hdr.ver == kEepromVer) {
    UiCfg cfg;
    EEPROM.get(cfgAddr, cfg);
    uint16_t stored = 0;
    EEPROM.get(cfgAddr + (int)sizeof(cfg), stored);
    const uint16_t expect =
        crc16(reinterpret_cast<const uint8_t *>(&cfg), sizeof(cfg));
    if (stored != expect) {
      return false;
    }
    uiCfgSanitize(cfg);
    g_ui = cfg;
    return true;
  }

  /* Seamless v20 → v21 migration (keeps all v20 settings, zeroes themeCustom) */
  if (hdr.ver == kEepromVerPrev) {
    static constexpr size_t kV20Size = offsetof(UiCfg, themeCustom);
    UiCfg cfg = kUiDefaults;
    uint8_t *dst = reinterpret_cast<uint8_t *>(&cfg);
    for (size_t i = 0; i < kV20Size; i++) {
      dst[i] = EEPROM.read(cfgAddr + (int)i);
    }
    uint16_t stored = 0;
    EEPROM.get(cfgAddr + (int)kV20Size, stored);
    const uint16_t expect = crc16(dst, kV20Size);
    if (stored != expect) {
      return false;
    }
    uiCfgSanitize(cfg);
    g_ui = cfg;
    return true;
  }

  /* Seamless v19 → v21 migration (preserves wheel/RPM calibration & palette) */
  if (hdr.ver == kEepromVerV19) {
    static constexpr size_t kV19Size = offsetof(UiCfg, themeId);
    UiCfg cfg = kUiDefaults;
    uint8_t *dst = reinterpret_cast<uint8_t *>(&cfg);
    for (size_t i = 0; i < kV19Size; i++) {
      dst[i] = EEPROM.read(cfgAddr + (int)i);
    }
    uint16_t stored = 0;
    EEPROM.get(cfgAddr + (int)kV19Size, stored);
    const uint16_t expect = crc16(dst, kV19Size);
    if (stored != expect) {
      return false;
    }
    cfg.themeId = THEME_CLASSIC;
    cfg.smoothAnim = true;
    uiCfgSanitize(cfg);
    g_ui = cfg;
    return true;
  }

  return false;
}

bool uiCfgSave() {
  eepromReady();
  EepromUiHdr hdr = {kEepromMagic, kEepromVer, 0};
  EEPROM.put(kEepromBase, hdr);
  const int cfgAddr = kEepromBase + (int)sizeof(hdr);
  EEPROM.put(cfgAddr, g_ui);
  const uint16_t sum =
      crc16(reinterpret_cast<const uint8_t *>(&g_ui), sizeof(g_ui));
  EEPROM.put(cfgAddr + (int)sizeof(g_ui), sum);
#if defined(ARDUINO_ARCH_RP2040)
  EEPROM.commit();
#endif
  return true;
}

void uiCfgErase() {
  eepromReady();
  EepromUiHdr hdr = {0, 0, 0};
  EEPROM.put(kEepromBase, hdr);
#if defined(ARDUINO_ARCH_RP2040)
  EEPROM.commit();
#endif
}
