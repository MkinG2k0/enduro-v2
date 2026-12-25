#include "rpm.h"
#include "ui_config.h"

volatile uint32_t rpmPulseCount = 0;
volatile uint32_t rpmLastPulseUs = 0;
volatile uint32_t rpmLastPulseMs = 0;

static uint32_t rpmSampleStartMs = 0;
static float rpmFrequencyHz = 0.0f;
static float rpmRaw = 0.0f;
static float rpmFiltered = 0.0f;
static uint32_t rpmWindowPulses = 0;
static uint32_t rpmLastPulseAgeMs = 0;

static volatile uint32_t rpmTotalIsrPulses = 0;
static volatile uint32_t rpmPeriodSumUs = 0;
static volatile uint32_t rpmPeriodCount = 0;
static volatile uint32_t rpmLastPeriodUs = 0;
static volatile bool rpmHasPulsed = false;

static void rpmISR() {
  const uint32_t nowUs = micros();
  if (rpmHasPulsed) {
    const uint32_t dtUs = nowUs - rpmLastPulseUs;
    if (dtUs < RPM_MIN_PULSE_US) {
      return;
    }
    rpmPeriodSumUs += dtUs;
    rpmPeriodCount++;
    rpmLastPeriodUs = dtUs;
  } else {
    rpmHasPulsed = true;
  }
  rpmLastPulseUs = nowUs;
  rpmLastPulseMs = millis();
  rpmPulseCount++;
  rpmTotalIsrPulses++;
}

void setupRPM() {
  pinMode(RPM_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(RPM_PIN), rpmISR, FALLING);

  const uint32_t now = millis();
  noInterrupts();
  rpmPulseCount = 0;
  rpmTotalIsrPulses = 0;
  rpmPeriodSumUs = 0;
  rpmPeriodCount = 0;
  rpmLastPeriodUs = 0;
  rpmHasPulsed = false;
  rpmLastPulseUs = 0;
  rpmLastPulseMs = now;
  interrupts();

  rpmSampleStartMs = now;
  rpmFrequencyHz = 0.0f;
  rpmRaw = 0.0f;
  rpmFiltered = 0.0f;
  rpmWindowPulses = 0;
}

void updateRPM() {
  const uint32_t now = millis();
  if ((now - rpmSampleStartMs) < RPM_SAMPLE_INTERVAL_MS) {
    return;
  }

  rpmSampleStartMs = now;

  uint32_t count;
  uint32_t periodSumUs;
  uint32_t periodCount;
  uint32_t lastPeriodUs;
  uint32_t lastPulseMs;
  bool hasPulsed;
  noInterrupts();
  count = rpmPulseCount;
  rpmPulseCount = 0;
  periodSumUs = rpmPeriodSumUs;
  rpmPeriodSumUs = 0;
  periodCount = rpmPeriodCount;
  rpmPeriodCount = 0;
  lastPeriodUs = rpmLastPeriodUs;
  lastPulseMs = rpmLastPulseMs;
  hasPulsed = rpmHasPulsed;
  interrupts();

  rpmWindowPulses = count;
  rpmLastPulseAgeMs = hasPulsed ? (now - lastPulseMs) : RPM_TIMEOUT_MS;

  const float rpmPpr = (g_ui.rpmPpr > 0.05f) ? g_ui.rpmPpr : 1.0f;

  if (periodCount > 0 && periodSumUs > 0) {
    const float avgPeriodUs = (float)periodSumUs / (float)periodCount;
    rpmFrequencyHz = 1000000.0f / avgPeriodUs;
    rpmRaw = rpmFrequencyHz * 60.0f / rpmPpr;
    const float alpha =
        (rpmRaw < rpmFiltered) ? RPM_FILTER_ALPHA_DOWN : RPM_FILTER_ALPHA;
    rpmFiltered = rpmFiltered * (1.0f - alpha) + rpmRaw * alpha;
  } else if (!hasPulsed || rpmLastPulseAgeMs >= RPM_TIMEOUT_MS) {
    rpmFrequencyHz = 0.0f;
    rpmRaw = 0.0f;
    rpmFiltered = 0.0f;
  } else if (lastPeriodUs > 0) {
    /* Hold steady between normal low-RPM pulses; decay only when overdue. */
    const uint64_t ageUs = (uint64_t)rpmLastPulseAgeMs * 1000ULL;
    if (ageUs > ((uint64_t)lastPeriodUs * 3ULL) / 2ULL) {
      const float maxHz = 1000000.0f / (float)ageUs;
      const float capRpm = maxHz * 60.0f / rpmPpr;
      if (capRpm < rpmFiltered) {
        rpmFiltered = rpmFiltered * (1.0f - RPM_FILTER_ALPHA_DOWN) +
                      capRpm * RPM_FILTER_ALPHA_DOWN;
      }
      if (rpmFiltered < 50.0f) {
        rpmFiltered = 0.0f;
      }
      rpmRaw = capRpm;
      rpmFrequencyHz = maxHz;
    }
  }

}

float getRPM() { return rpmFiltered; }

float getRawRPM() { return rpmRaw; }

float getRPMFrequency() { return rpmFrequencyHz; }

uint32_t getRPMPulseCount() { return rpmWindowPulses; }

uint32_t getRPMTotalPulses() {
  uint32_t total;
  noInterrupts();
  total = rpmTotalIsrPulses;
  interrupts();
  return total;
}

uint32_t getRPMLastPulseAgeMs() { return rpmLastPulseAgeMs; }
