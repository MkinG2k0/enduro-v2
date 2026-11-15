#include "ui_config.h"

#include <EEPROM.h>

/* GC9B72 360×360 — preset from constructor */
static const UiCfg kUiDefaults = {
    12000, 5000, 8000, 1000, 165, 15, 220.0f, 260.0f, 3.5f, 2.0f,
    false /* rev */, false /* sym */, false, true /* ticks */, true, true, true,
    true, true, 7 /* FreeSansBold18 */,
    3.05f, 0.8f, 1.8f, 1.0f, 72, 260, -90.0f, 40.0f, 165, 10,
    false, true, 400, 12,
    false, 8000, 120,
    /* speed arc — solid, mono white by default */
    true, 200, 120, 160, 20, 140, 8, 220.0f, 260.0f, 0.0f, 2.0f,
    false /* spdRev */, false /* spdSym */, false,
    true /* spdMono */, 0xFFFF /* white */,
};

UiCfg g_ui = kUiDefaults;

static constexpr int kEepromBase = 0;
static constexpr uint16_t kEepromMagic = 0xE201;
static constexpr uint8_t kEepromVer = 17; /* arc symmetric fill */
static constexpr size_t kEepromBytes = 512;

struct EepromUiHdr {
  uint16_t magic;
  uint8_t ver;
  uint8_t reserved;
};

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

void uiCfgReset() { g_ui = kUiDefaults; }

bool uiCfgLoad() {
  eepromReady();
  EepromUiHdr hdr;
  EEPROM.get(kEepromBase, hdr);
  if (hdr.magic != kEepromMagic || hdr.ver != kEepromVer) {
    return false;
  }
  const int cfgAddr = kEepromBase + (int)sizeof(hdr);
  UiCfg cfg;
  EEPROM.get(cfgAddr, cfg);
  uint16_t stored = 0;
  EEPROM.get(cfgAddr + (int)sizeof(cfg), stored);
  const uint16_t expect =
      crc16(reinterpret_cast<const uint8_t *>(&cfg), sizeof(cfg));
  if (stored != expect) {
    return false;
  }
  g_ui = cfg;
  return true;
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
