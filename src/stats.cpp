#include "stats.h"

#include <LittleFS.h>
#include <math.h>

#include "speed.h"
#include "ui_config.h"

static constexpr uint16_t kStatsMagic = 0xE57A;
static constexpr uint16_t kStatsVer = 1;
static constexpr const char *kStatsPath = "/stats.bin";
static constexpr const char *kStatsBakPath = "/stats.bak";
static constexpr uint32_t kAutosaveStopMs = 5000;
static constexpr uint32_t kAutosavePeriodicMs = 300000; /* 5 min */

struct StatsBlob {
  uint16_t magic;
  uint16_t ver;
  BikeStats data;
  uint16_t crc;
};

static bool g_fsOk = false;
static BikeStats g_stats = {};
static TripSession g_sess = {};
static bool g_dirty = false;
static uint32_t g_lastPulseSnap = 0;
static uint32_t g_lastSecTickMs = 0;
static uint32_t g_stoppedSinceMs = 0;
static uint32_t g_lastSaveMs = 0;
static bool g_rideCounted = false;

static uint16_t crc16Stats(const uint8_t *p, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= p[i];
    for (uint8_t b = 0; b < 8; b++) {
      c = (c & 1) ? (c >> 1) ^ 0xA001 : (c >> 1);
    }
  }
  return c;
}

static bool loadBlobFrom(const char *path, BikeStats &out) {
  if (!g_fsOk || !LittleFS.exists(path)) {
    return false;
  }
  File f = LittleFS.open(path, "r");
  if (!f || f.size() != sizeof(StatsBlob)) {
    if (f) {
      f.close();
    }
    return false;
  }
  StatsBlob blob = {};
  const size_t n = f.read(reinterpret_cast<uint8_t *>(&blob), sizeof(blob));
  f.close();
  if (n != sizeof(blob)) {
    return false;
  }
  if (blob.magic != kStatsMagic || blob.ver != kStatsVer) {
    return false;
  }
  const uint16_t expect = crc16Stats(
      reinterpret_cast<const uint8_t *>(&blob.data), sizeof(blob.data));
  if (blob.crc != expect) {
    return false;
  }
  out = blob.data;
  return true;
}

static bool writeBlobTo(const char *path, const StatsBlob &blob) {
  File f = LittleFS.open(path, "w");
  if (!f) {
    return false;
  }
  const size_t n =
      f.write(reinterpret_cast<const uint8_t *>(&blob), sizeof(blob));
  f.close();
  return n == sizeof(blob);
}

bool statsFsReady() { return g_fsOk; }

bool statsBegin() {
  if (!g_fsOk) {
    g_fsOk = LittleFS.begin();
    if (!g_fsOk) {
      LittleFS.format();
      g_fsOk = LittleFS.begin();
    }
  }
  g_stats = {};
  g_sess = {};
  if (!loadBlobFrom(kStatsPath, g_stats)) {
    loadBlobFrom(kStatsBakPath, g_stats);
  }
  g_dirty = false;
  g_lastPulseSnap = getSpeedIsrPulses();
  const uint32_t now = millis();
  g_lastSecTickMs = now;
  g_stoppedSinceMs = now;
  g_lastSaveMs = now;
  g_rideCounted = false;
  return g_fsOk;
}

bool statsSave() {
  if (!g_fsOk) {
    return false;
  }
  StatsBlob blob = {};
  blob.magic = kStatsMagic;
  blob.ver = kStatsVer;
  blob.data = g_stats;
  blob.crc = crc16Stats(reinterpret_cast<const uint8_t *>(&blob.data),
                        sizeof(blob.data));
  /* Write backup first, then primary, so sudden power cut preserves one valid copy. */
  const bool ok1 = writeBlobTo(kStatsBakPath, blob);
  const bool ok2 = writeBlobTo(kStatsPath, blob);
  if (ok1 || ok2) {
    g_dirty = false;
    g_lastSaveMs = millis();
    return true;
  }
  return false;
}

void statsResetTrip(char which) {
  if (which == 'A' || which == 'a' || which == 'X' || which == 'x') {
    g_stats.tripAMm = 0;
    g_dirty = true;
  }
  if (which == 'B' || which == 'b' || which == 'X' || which == 'x') {
    g_stats.tripBMm = 0;
    g_dirty = true;
  }
  if (which == 'S' || which == 's' || which == 'A' || which == 'a' ||
      which == 'X' || which == 'x') {
    g_sess = {};
  }
  statsSave();
}

void statsResetService() {
  g_stats.lastServiceSec = g_stats.engineSec;
  g_dirty = true;
  statsSave();
}

void statsSetEngineTenths(uint32_t tenths) {
  g_stats.engineSec = tenths * 360u;
  if (g_stats.lastServiceSec > g_stats.engineSec) {
    g_stats.lastServiceSec = g_stats.engineSec;
  }
  g_dirty = true;
  statsSave();
}

void statsSetOdoTenthsKm(uint32_t tenthsKm) {
  g_stats.odoMm = (uint64_t)tenthsKm * 100000ULL;
  g_dirty = true;
  statsSave();
}

void statsTick(int speedKmh, int rpm, bool simulated) {
  const uint32_t now = millis();

  /* Track session peaks even in live/demo for easy testing & UI preview */
  if (speedKmh > (int)g_sess.maxSpeedKmh && speedKmh <= 400) {
    g_sess.maxSpeedKmh = (uint16_t)speedKmh;
  }
  if (rpm > (int)g_sess.maxRpm && rpm <= 30000) {
    g_sess.maxRpm = (uint16_t)rpm;
  }

  /* Real wheel-pulse distance integration (only from physical ISR pulses) */
  const uint32_t curPulses = getSpeedIsrPulses();
  const uint32_t dPulses = curPulses - g_lastPulseSnap;
  g_lastPulseSnap = curPulses;
  if (!simulated && dPulses > 0 && dPulses < 10000) {
    const float circMm = 2.0f * 3.14159265f * (float)g_ui.wheelRadiusMm;
    const float ppr = (g_ui.spdPpr >= 1) ? (float)g_ui.spdPpr : 1.0f;
    const uint64_t dMm = (uint64_t)(((double)dPulses * (double)circMm) / ppr + 0.5);
    g_stats.odoMm += dMm;
    g_stats.tripAMm += dMm;
    g_stats.tripBMm += dMm;
    g_sess.sessionMm += (uint32_t)dMm;
    g_dirty = true;
  }

  /* 1-second cadence for hour meter & ride time */
  if ((now - g_lastSecTickMs) >= 1000) {
    const uint32_t dtSec = (now - g_lastSecTickMs) / 1000u;
    g_lastSecTickMs += dtSec * 1000u;

    if (!simulated) {
      if (rpm >= 400) {
        g_stats.engineSec += dtSec;
        g_dirty = true;
        if (!g_rideCounted) {
          g_stats.totalRides++;
          g_rideCounted = true;
        }
      }
      if (speedKmh >= 2) {
        g_sess.rideSec += dtSec;
      }
    } else {
      /* In DEMO/bench mode keep session rideSec moving for trip preview without polluting flash ODO/Hours */
      if (speedKmh >= 2) {
        g_sess.rideSec += dtSec;
      }
    }
  }

  /* Wear-safe autosave: only when dirty & stopped for 5s, or every 5 min */
  if (speedKmh > 0) {
    g_stoppedSinceMs = now;
  }
  if (g_dirty && !simulated) {
    const bool stoppedEnough = (now - g_stoppedSinceMs) >= kAutosaveStopMs;
    const bool periodicDue = (now - g_lastSaveMs) >= kAutosavePeriodicMs;
    if (stoppedEnough || periodicDue) {
      statsSave();
    }
  }
}

StatsView statsGetView() {
  StatsView v = {};
  v.engineSec = g_stats.engineSec;
  v.lastServiceSec = g_stats.lastServiceSec;
  v.odoMeters = (uint32_t)(g_stats.odoMm / 1000ULL);
  v.tripAMeters = (uint32_t)(g_stats.tripAMm / 1000ULL);
  v.tripBMeters = (uint32_t)(g_stats.tripBMm / 1000ULL);
  v.rideSec = g_sess.rideSec;
  v.maxSpeedKmh = g_sess.maxSpeedKmh;
  v.maxRpm = g_sess.maxRpm;
  if (g_sess.rideSec >= 5) {
    /* avg km/h = (mm / 1e6) / (sec / 3600) = mm * 3.6 / (sec * 1000) */
    const float kmh =
        ((float)g_sess.sessionMm * 0.0036f) / (float)g_sess.rideSec;
    v.avgSpeedKmh = (kmh > 400.0f) ? 400u : (uint16_t)(kmh + 0.5f);
  } else {
    v.avgSpeedKmh = 0;
  }

  const uint32_t intSec = (uint32_t)g_ui.serviceIntHr * 3600u;
  const uint32_t sinceSvc =
      (g_stats.engineSec >= g_stats.lastServiceSec)
          ? (g_stats.engineSec - g_stats.lastServiceSec)
          : 0u;
  v.svcRemSec = (int32_t)intSec - (int32_t)sinceSvc;
  v.svcDue = (v.svcRemSec <= 0);
  return v;
}
