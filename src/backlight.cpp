#include "backlight.h"

#include "pins.h"
#include "ui_config.h"

static bool g_blReady = false;
static bool g_nightActive = false;
static float g_currentLevel = 0.0f;
static uint32_t g_lastTickMs = 0;
static int16_t g_lastAppliedPwm = -1;

static void applyBlPwm(uint8_t pwm) {
  if ((int16_t)pwm == g_lastAppliedPwm) {
    return;
  }
  g_lastAppliedPwm = pwm;
  if (pwm == 0) {
    digitalWrite(PIN_TFT_BLK, LOW);
  } else if (pwm >= 255) {
    digitalWrite(PIN_TFT_BLK, HIGH);
  } else {
    analogWrite(PIN_TFT_BLK, pwm);
  }
}

static uint8_t pctToPwm(uint8_t pct) {
  if (pct == 0) {
    return 0;
  }
  if (pct >= 100) {
    return 255;
  }
  /* Perceptual gamma (~1.8) so 20-35% is comfortable at night. */
  const float norm = (float)pct * 0.01f;
  const float curved = norm * norm * 0.65f + norm * 0.35f;
  int pwm = (int)(curved * 255.0f + 0.5f);
  if (pwm < 8) {
    pwm = 8;
  }
  if (pwm > 255) {
    pwm = 255;
  }
  return (uint8_t)pwm;
}

void backlightBegin() {
#if defined(ARDUINO_ARCH_RP2040)
  pinMode(PIN_TFT_BLK, OUTPUT_12MA);
  analogWriteFreq(1000);
  analogWriteRange(255);
#else
  pinMode(PIN_TFT_BLK, OUTPUT);
#endif
  g_nightActive = g_ui.nightMode;
  /* Start dark (0%) so Core 1 finishes TFT init/first frame before smooth fade-in. */
  g_currentLevel = 0.0f;
  g_lastAppliedPwm = -1;
  applyBlPwm(0);
  g_lastTickMs = millis();
  g_blReady = true;
}

void backlightForceOff() {
#if defined(ARDUINO_ARCH_RP2040)
  pinMode(PIN_TFT_BLK, OUTPUT_12MA);
#else
  pinMode(PIN_TFT_BLK, OUTPUT);
#endif
  g_currentLevel = 0.0f;
  g_lastAppliedPwm = -1;
  applyBlPwm(0);
}

void backlightSetNightOverride(bool night) {
  g_ui.nightMode = night;
  g_nightActive = night;
}

bool backlightIsNightActive() { return g_nightActive; }

uint8_t backlightCurrentPct() {
  int v = (int)(g_currentLevel + 0.5f);
  if (v < 0) {
    v = 0;
  }
  if (v > 100) {
    v = 100;
  }
  return (uint8_t)v;
}

void backlightTick(bool highBeamOn) {
  if (!g_blReady) {
    return;
  }
  const uint32_t now = millis();
  if ((now - g_lastTickMs) < 20) {
    return;
  }
  g_lastTickMs = now;

  g_nightActive = g_ui.nightMode || (g_ui.nightAutoHb && highBeamOn);
  const uint8_t targetPct = g_nightActive ? g_ui.brightNight : g_ui.brightDay;
  const float diff = (float)targetPct - g_currentLevel;
  /* Slightly faster smooth fade-in on boot, gentle fade for day/night switching */
  const float step = (g_currentLevel < 10.0f && diff > 0.0f) ? 6.0f : 4.5f;
  if (diff > step) {
    g_currentLevel += step;
  } else if (diff < -step) {
    g_currentLevel -= step;
  } else {
    g_currentLevel = (float)targetPct;
  }
  applyBlPwm(pctToPwm((uint8_t)(g_currentLevel + 0.5f)));
}
