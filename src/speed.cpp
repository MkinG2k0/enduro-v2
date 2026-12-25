#include "speed.h"
#include "ui_config.h"

volatile uint32_t speedPulseCount = 0;
volatile uint32_t speedLastPulseUs = 0;
volatile uint32_t speedLastPulseMs = 0;

static uint32_t speedSampleStartMs = 0;
static float speedFrequencyHz = 0.0f;
static float speedRawKmh = 0.0f;
static float speedFilteredKmh = 0.0f;
static uint32_t speedWindowPulses = 0;
static uint32_t speedTotalPulses = 0;
static uint32_t speedLastPulseAgeMs = 0;

static volatile uint32_t speedTotalIsrPulses = 0;
static volatile uint32_t speedPeriodSumUs = 0;
static volatile uint32_t speedPeriodCount = 0;
static volatile uint32_t speedLastPeriodUs = 0;
static volatile bool speedHasPulsed = false;

static void speedISR() {
  const uint32_t nowUs = micros();
  if (speedHasPulsed) {
    const uint32_t dtUs = nowUs - speedLastPulseUs;
    if (dtUs < SPEED_MIN_PULSE_US) {
      return;
    }
    speedPeriodSumUs += dtUs;
    speedPeriodCount++;
    speedLastPeriodUs = dtUs;
  } else {
    speedHasPulsed = true;
  }
  speedLastPulseUs = nowUs;
  speedLastPulseMs = millis();
  speedPulseCount++;
  speedTotalIsrPulses++;
}

void setupSpeed() {
  pinMode(SPEED_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(SPEED_PIN), speedISR, FALLING);

  const uint32_t now = millis();
  noInterrupts();
  speedPulseCount = 0;
  speedTotalIsrPulses = 0;
  speedPeriodSumUs = 0;
  speedPeriodCount = 0;
  speedLastPeriodUs = 0;
  speedHasPulsed = false;
  speedLastPulseUs = 0;
  speedLastPulseMs = now;
  interrupts();

  speedSampleStartMs = now;
  speedFrequencyHz = 0.0f;
  speedRawKmh = 0.0f;
  speedFilteredKmh = 0.0f;
  speedWindowPulses = 0;
  speedTotalPulses = 0;
  speedLastPulseAgeMs = 0;
}

void updateSpeed() {
  const uint32_t now = millis();
  if ((now - speedSampleStartMs) < SPEED_SAMPLE_INTERVAL_MS) {
    return;
  }

  speedSampleStartMs = now;

  uint32_t count;
  uint32_t periodSumUs;
  uint32_t periodCount;
  uint32_t lastPeriodUs;
  uint32_t lastPulseMs;
  bool hasPulsed;
  noInterrupts();
  count = speedPulseCount;
  speedPulseCount = 0;
  periodSumUs = speedPeriodSumUs;
  speedPeriodSumUs = 0;
  periodCount = speedPeriodCount;
  speedPeriodCount = 0;
  lastPeriodUs = speedLastPeriodUs;
  lastPulseMs = speedLastPulseMs;
  hasPulsed = speedHasPulsed;
  interrupts();

  speedWindowPulses = count;
  speedTotalPulses += count;
  speedLastPulseAgeMs = hasPulsed ? (now - lastPulseMs) : SPEED_TIMEOUT_MS;

  const float circM =
      2.0f * 3.14159265f * ((float)g_ui.wheelRadiusMm * 0.001f);
  const float spdPpr = (g_ui.spdPpr >= 1) ? (float)g_ui.spdPpr : 1.0f;

  if (periodCount > 0 && periodSumUs > 0) {
    const float avgPeriodUs = (float)periodSumUs / (float)periodCount;
    speedFrequencyHz = 1000000.0f / avgPeriodUs;
    speedRawKmh = speedFrequencyHz * circM * 3.6f / spdPpr;
    speedFilteredKmh = speedFilteredKmh * (1.0f - SPEED_FILTER_ALPHA) +
                       speedRawKmh * SPEED_FILTER_ALPHA;
  } else if (!hasPulsed || speedLastPulseAgeMs >= SPEED_TIMEOUT_MS) {
    speedFrequencyHz = 0.0f;
    speedRawKmh = 0.0f;
    speedFilteredKmh = 0.0f;
  } else if (lastPeriodUs > 0) {
    /* Hold steady between normal low-speed pulses; decay only when overdue. */
    const uint64_t ageUs = (uint64_t)speedLastPulseAgeMs * 1000ULL;
    if (ageUs > ((uint64_t)lastPeriodUs * 3ULL) / 2ULL) {
      const float maxHz = 1000000.0f / (float)ageUs;
      const float capKmh = maxHz * circM * 3.6f / spdPpr;
      if (capKmh < speedFilteredKmh) {
        speedFilteredKmh = speedFilteredKmh * (1.0f - SPEED_FILTER_ALPHA) +
                           capKmh * SPEED_FILTER_ALPHA;
      }
      if (speedFilteredKmh < 0.5f) {
        speedFilteredKmh = 0.0f;
      }
      speedRawKmh = capKmh;
      speedFrequencyHz = maxHz;
    }
  }

}

float getSpeedKmh() { return speedFilteredKmh; }

float getRawSpeedKmh() { return speedRawKmh; }

float getSpeedFrequency() { return speedFrequencyHz; }

uint32_t getSpeedPulseCount() { return speedWindowPulses; }

uint32_t getSpeedTotalPulses() { return speedTotalPulses; }

uint32_t getSpeedIsrPulses() {
  uint32_t total;
  noInterrupts();
  total = speedTotalIsrPulses;
  interrupts();
  return total;
}

uint32_t getSpeedLastPulseAgeMs() { return speedLastPulseAgeMs; }
