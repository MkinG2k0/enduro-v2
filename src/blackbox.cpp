#include "blackbox.h"

#include <LittleFS.h>
#include <string.h>

#include "stats.h"
#include "ui_config.h"

static constexpr const char *kLogDir = "/logs";
static constexpr uint32_t kMinFreeBytes = 512u * 1024u;
static constexpr uint32_t kIdleStopMs = 15000u;
static constexpr uint8_t kBufCap = 32; /* 32 * 16B = 512B write chunk */

static BbRecord g_buf[kBufCap];
static uint8_t g_bufLen = 0;
static bool g_recording = false;
static bool g_manualRec = false;
static char g_curFile[32] = {0};
static uint32_t g_recStartMs = 0;
static uint32_t g_lastSampleMs = 0;
static uint32_t g_lastActiveMs = 0;
static uint32_t g_curRecords = 0;
static uint16_t g_cachedFiles = 0;
static uint32_t g_cachedUsedKB = 0;
static uint32_t g_cachedFreeKB = 0;

static void refreshFsCache();

static void ensureLogDir() {
  if (!statsFsReady()) {
    return;
  }
  if (!LittleFS.exists(kLogDir)) {
    LittleFS.mkdir(kLogDir);
  }
}

static uint16_t findNextRunNumber(uint16_t &outCount, char *oldestPath,
                                  size_t oldestCap) {
  outCount = 0;
  if (oldestPath && oldestCap > 0) {
    oldestPath[0] = 0;
  }
  if (!statsFsReady() || !LittleFS.exists(kLogDir)) {
    return 1;
  }
  uint16_t maxNum = 0;
  uint16_t minNum = 0xFFFF;
  Dir d = LittleFS.openDir(kLogDir);
  while (d.next()) {
    if (d.isDirectory()) {
      continue;
    }
    const String nm = d.fileName();
    if (!nm.endsWith(".bb")) {
      continue;
    }
    outCount++;
    int num = 0;
    if (nm.length() >= 5 && (nm[0] == 'r' || nm[0] == 'R')) {
      num = atoi(nm.c_str() + 1);
    }
    if (num > (int)maxNum) {
      maxNum = (uint16_t)num;
    }
    if (num > 0 && num < (int)minNum) {
      minNum = (uint16_t)num;
      if (oldestPath && oldestCap > 0) {
        snprintf(oldestPath, oldestCap, "%s/%s", kLogDir, nm.c_str());
      }
    }
  }
  return (uint16_t)(maxNum + 1u);
}

static void enforceQuota() {
  if (!statsFsReady()) {
    return;
  }
  for (uint8_t tries = 0; tries < 8; tries++) {
    FSInfo info = {};
    if (!LittleFS.info(info)) {
      return;
    }
    const size_t freeB =
        (info.totalBytes > info.usedBytes) ? (info.totalBytes - info.usedBytes)
                                           : 0;
    if (freeB >= kMinFreeBytes) {
      return;
    }
    uint16_t count = 0;
    char oldest[40] = {0};
    findNextRunNumber(count, oldest, sizeof(oldest));
    if (oldest[0] == 0 || strcmp(oldest, g_curFile) == 0) {
      return;
    }
    LittleFS.remove(oldest);
  }
}

static void flushBuf() {
  if (!statsFsReady() || g_bufLen == 0 || g_curFile[0] == 0) {
    return;
  }
  enforceQuota();
  File f = LittleFS.open(g_curFile, "a");
  if (f) {
    f.write(reinterpret_cast<const uint8_t *>(g_buf),
            (size_t)g_bufLen * sizeof(BbRecord));
    f.close();
  }
  g_bufLen = 0;
  refreshFsCache();
}

static void refreshFsCache() {
  if (!statsFsReady()) {
    g_cachedFiles = 0;
    g_cachedUsedKB = 0;
    g_cachedFreeKB = 0;
    return;
  }
  uint16_t count = 0;
  findNextRunNumber(count, nullptr, 0);
  g_cachedFiles = count;
  FSInfo info = {};
  if (LittleFS.info(info)) {
    g_cachedUsedKB = (uint32_t)(info.usedBytes / 1024u);
    g_cachedFreeKB = (info.totalBytes > info.usedBytes)
                         ? (uint32_t)((info.totalBytes - info.usedBytes) / 1024u)
                         : 0u;
  }
}

void blackboxBegin() {
  g_bufLen = 0;
  g_recording = false;
  g_manualRec = false;
  g_curFile[0] = 0;
  g_curRecords = 0;
  ensureLogDir();
  refreshFsCache();
}

bool blackboxStart(bool manual) {
  if (!statsFsReady()) {
    return false;
  }
  if (g_recording) {
    if (manual) {
      g_manualRec = true;
    }
    return true;
  }
  ensureLogDir();
  enforceQuota();
  uint16_t count = 0;
  const uint16_t nextNum = findNextRunNumber(count, nullptr, 0);
  snprintf(g_curFile, sizeof(g_curFile), "%s/r%04u.bb", kLogDir,
           (unsigned)nextNum);
  File f = LittleFS.open(g_curFile, "w");
  if (!f) {
    g_curFile[0] = 0;
    return false;
  }
  f.close();
  g_bufLen = 0;
  g_curRecords = 0;
  g_recStartMs = millis();
  g_lastSampleMs = 0;
  g_lastActiveMs = g_recStartMs;
  g_recording = true;
  g_manualRec = manual;
  refreshFsCache();
  return true;
}

void blackboxStop() {
  if (!g_recording) {
    return;
  }
  flushBuf();
  g_recording = false;
  g_manualRec = false;
  refreshFsCache();
}

bool blackboxIsRecording() { return g_recording; }

void blackboxTick(int speedKmh, int rpm, int gear, bool hb, bool svcDue,
                  bool night, uint32_t tripAMeters, uint32_t engineSec,
                  bool simulated) {
  if (!statsFsReady()) {
    return;
  }
  const uint32_t now = millis();
  const bool engineActive = (rpm >= 400 || speedKmh >= 2);

  if (engineActive) {
    g_lastActiveMs = now;
  }

  /* Auto start / stop in real bike mode */
  if (!simulated && g_ui.logAuto && !g_manualRec) {
    if (!g_recording && engineActive) {
      blackboxStart(false);
    } else if (g_recording && !engineActive &&
               (now - g_lastActiveMs) >= kIdleStopMs) {
      blackboxStop();
      return;
    }
  }

  if (!g_recording) {
    return;
  }

  const uint8_t hz = (g_ui.logHz >= 1 && g_ui.logHz <= 5) ? g_ui.logHz : 2;
  const uint32_t intervalMs = 1000u / hz;
  if (g_lastSampleMs != 0 && (now - g_lastSampleMs) < intervalMs) {
    return;
  }
  g_lastSampleMs = now;

  BbRecord rec = {};
  rec.ms = now - g_recStartMs;
  rec.rpm = (rpm < 0) ? 0u : ((rpm > 65535) ? 65535u : (uint16_t)rpm);
  const int sx10 = speedKmh * 10;
  rec.spdX10 = (sx10 < 0) ? 0u : ((sx10 > 65535) ? 65535u : (uint16_t)sx10);
  rec.gear = (int8_t)gear;
  rec.flags = (hb ? 1u : 0u) |
              ((g_ui.cutOffEn && rpm >= g_ui.rpmCutOff) ? 2u : 0u) |
              (svcDue ? 4u : 0u) | (night ? 8u : 0u);
  const uint32_t dm = tripAMeters / 10u;
  rec.tripDm = (dm > 65535u) ? 65535u : (uint16_t)dm;
  rec.engineSec = engineSec;

  g_buf[g_bufLen++] = rec;
  g_curRecords++;
  if (g_bufLen >= kBufCap) {
    flushBuf();
  }
}

BlackboxStatus blackboxGetStatus() {
  BlackboxStatus st = {};
  st.recording = g_recording;
  st.curRecords = g_curRecords;
  if (g_curFile[0]) {
    const char *slash = strrchr(g_curFile, '/');
    strncpy(st.curFile, slash ? (slash + 1) : g_curFile,
            sizeof(st.curFile) - 1);
  }
  st.fileCount = g_cachedFiles;
  st.usedKB = g_cachedUsedKB;
  st.freeKB = g_cachedFreeKB;
  return st;
}

void blackboxPrintStatus() {
  refreshFsCache();
  const BlackboxStatus st = blackboxGetStatus();
  Serial.print(F("LOG rec="));
  Serial.print(st.recording ? 1 : 0);
  Serial.print(F(" file="));
  Serial.print(st.curFile[0] ? st.curFile : "-");
  Serial.print(F(" recs="));
  Serial.print(st.curRecords);
  Serial.print(F(" files="));
  Serial.print(st.fileCount);
  Serial.print(F(" usedKB="));
  Serial.print(st.usedKB);
  Serial.print(F(" freeKB="));
  Serial.println(st.freeKB);
}

void blackboxPrintList() {
  if (!statsFsReady() || !LittleFS.exists(kLogDir)) {
    Serial.println(F("LOG END"));
    return;
  }
  if (g_recording) {
    flushBuf();
  }
  Dir d = LittleFS.openDir(kLogDir);
  while (d.next()) {
    if (d.isDirectory()) {
      continue;
    }
    const String nm = d.fileName();
    if (!nm.endsWith(".bb")) {
      continue;
    }
    Serial.print(F("LOGF "));
    Serial.print(nm);
    Serial.print(' ');
    Serial.println((unsigned long)d.fileSize());
  }
  Serial.println(F("LOG END"));
}

void blackboxDumpFile(const char *name) {
  if (!statsFsReady() || !name || !name[0]) {
    Serial.println(F("ERR"));
    return;
  }
  /* Reject path traversal */
  if (strchr(name, '/') != nullptr || strstr(name, "..") != nullptr) {
    Serial.println(F("ERR"));
    return;
  }
  if (g_recording) {
    flushBuf();
  }
  char path[48];
  snprintf(path, sizeof(path), "%s/%s", kLogDir, name);
  File f = LittleFS.open(path, "r");
  if (!f) {
    Serial.println(F("ERR"));
    return;
  }
  Serial.println(F("LOGD ms,rpm,spd,gear,hb,tripM,engSec"));
  BbRecord rec;
  uint32_t emitted = 0;
  while (f.read(reinterpret_cast<uint8_t *>(&rec), sizeof(rec)) ==
         sizeof(rec)) {
    Serial.print(F("LOGD "));
    Serial.print(rec.ms);
    Serial.print(',');
    Serial.print(rec.rpm);
    Serial.print(',');
    Serial.print(rec.spdX10 / 10u);
    Serial.print('.');
    Serial.print(rec.spdX10 % 10u);
    Serial.print(',');
    Serial.print((int)rec.gear);
    Serial.print(',');
    Serial.print((rec.flags & 1u) ? 1 : 0);
    Serial.print(',');
    Serial.print((uint32_t)rec.tripDm * 10u);
    Serial.print(',');
    Serial.println(rec.engineSec);
    emitted++;
    if ((emitted & 31u) == 0u) {
#if defined(ARDUINO_ARCH_RP2040)
      rp2040.wdt_reset();
#endif
      delay(1);
    }
  }
  f.close();
  Serial.println(F("LOG END"));
}

void blackboxClearAll() {
  blackboxStop();
  if (!statsFsReady() || !LittleFS.exists(kLogDir)) {
    return;
  }
  /* Collect & delete in bounded passes (LittleFS Dir iterator can reset on remove) */
  for (uint8_t pass = 0; pass < 32; pass++) {
    bool removedAny = false;
    Dir d = LittleFS.openDir(kLogDir);
    while (d.next()) {
      if (d.isDirectory()) {
        continue;
      }
      const String nm = d.fileName();
      if (!nm.endsWith(".bb")) {
        continue;
      }
      char path[48];
      snprintf(path, sizeof(path), "%s/%s", kLogDir, nm.c_str());
      LittleFS.remove(path);
      removedAny = true;
      break;
    }
    if (!removedAny) {
      break;
    }
  }
  g_curFile[0] = 0;
  g_curRecords = 0;
  refreshFsCache();
}
