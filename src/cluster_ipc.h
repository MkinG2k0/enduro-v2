/**
 * Dual-core RP2040 IPC snapshot between Core 0 (sensors, buttons, LittleFS,
 * USB Serial, PWM backlight) and Core 1 (GC9B72 SPI TFT rendering).
 */
#pragma once

#include <Arduino.h>
#if defined(ARDUINO_ARCH_RP2040)
#include <pico/mutex.h>
#endif

#include "stats.h"

enum ScreenMode : uint8_t {
  SCREEN_MAIN = 0,
  SCREEN_TRIP = 1,
  SCREEN_DIAG = 2,
  SCREEN_COUNT = 3,
};

struct ClusterSnapshot {
  int speed;
  int rpm;
  int gear;
  bool hb;
  uint8_t screen;
  bool nightActive;
  bool recActive;
  bool bikeConnected;
  bool usbConnected;
  bool demoMode;
  StatsView stats;
  /* Live diagnostics data for SCREEN_DIAG */
  float rpmHz;
  float spdHz;
  uint32_t rpmPulses;
  uint32_t spdPulses;
  uint8_t gearMask;
  uint8_t btnMask;
  uint32_t fsFreeKB;
  uint16_t logFiles;
  uint32_t uiCfgGen;
  uint32_t logoPreviewGen;
};

#if defined(ARDUINO_ARCH_RP2040)
extern mutex_t g_ipcMutex;
#endif
extern ClusterSnapshot g_ipcSnap;
extern volatile bool g_core0Ready;
extern volatile uint32_t g_core1HeartbeatMs;

inline void ipcInit() {
#if defined(ARDUINO_ARCH_RP2040)
  mutex_init(&g_ipcMutex);
#endif
}

inline void ipcPublish(const ClusterSnapshot &snap) {
#if defined(ARDUINO_ARCH_RP2040)
  mutex_enter_blocking(&g_ipcMutex);
  g_ipcSnap = snap;
  mutex_exit(&g_ipcMutex);
#else
  g_ipcSnap = snap;
#endif
}

inline ClusterSnapshot ipcRead() {
  ClusterSnapshot out;
#if defined(ARDUINO_ARCH_RP2040)
  mutex_enter_blocking(&g_ipcMutex);
  out = g_ipcSnap;
  mutex_exit(&g_ipcMutex);
#else
  out = g_ipcSnap;
#endif
  return out;
}
