/**
 * 16 MB Flash Telemetry Blackbox (LittleFS on Core 0).
 * Records compact 16-byte binary frames at 1..5 Hz into /logs/rXXXX.bb
 * with automatic ring-buffer cleanup when free space < 512 KB.
 */
#pragma once

#include <Arduino.h>

struct __attribute__((packed)) BbRecord {
  uint32_t ms;        /* Milliseconds since ride log start */
  uint16_t rpm;       /* Engine RPM */
  uint16_t spdX10;    /* Speed km/h * 10 */
  int8_t gear;        /* -1..6 */
  uint8_t flags;      /* bit0=hb, bit1=cutoff, bit2=svcDue, bit3=night */
  uint16_t tripDm;    /* Trip A in decameters (0.01 km) */
  uint32_t engineSec; /* Engine hour meter seconds */
};

static_assert(sizeof(BbRecord) == 16, "BbRecord must be 16 bytes");

struct BlackboxStatus {
  bool recording;
  uint16_t fileCount;
  uint32_t curRecords;
  uint32_t usedKB;
  uint32_t freeKB;
  char curFile[24];
};

void blackboxBegin();
void blackboxTick(int speedKmh, int rpm, int gear, bool hb, bool svcDue,
                  bool night, uint32_t tripAMeters, uint32_t engineSec,
                  bool simulated);
bool blackboxStart(bool manual = false);
void blackboxStop();
bool blackboxIsRecording();
BlackboxStatus blackboxGetStatus();

/** Serial commands helpers (print directly to Serial on Core 0). */
void blackboxPrintStatus();
void blackboxPrintList();
void blackboxDumpFile(const char *name);
void blackboxClearAll();
