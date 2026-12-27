/**
 * Persistent Motorcycle Stats & Trip Computer (Core 0 / LittleFS).
 * - Engine Hour Meter (counts when RPM >= 400 in real ride mode)
 * - Service Interval reminder (configurable hours)
 * - ODO, Trip A, Trip B (millimeter precision from wheel pulses)
 * - Session Trip Computer (ride time, max speed, max RPM, avg speed)
 *
 * Uses atomic dual-file storage (/stats.bin + /stats.bak) with CRC16.
 */
#pragma once

#include <Arduino.h>

struct BikeStats {
  uint32_t engineSec;      /* Total engine running seconds (hour meter) */
  uint32_t lastServiceSec; /* Engine seconds at last maintenance reset */
  uint64_t odoMm;          /* Lifetime odometer in millimeters */
  uint64_t tripAMm;        /* Resettable Trip A in millimeters */
  uint64_t tripBMm;        /* Resettable Trip B in millimeters */
  uint32_t totalRides;     /* Ride count */
};

struct TripSession {
  uint32_t rideSec;        /* Moving time in current session (s) */
  uint32_t sessionMm;      /* Distance in current session (mm) */
  uint16_t maxSpeedKmh;    /* Peak speed in current session */
  uint16_t maxRpm;         /* Peak RPM in current session */
};

struct StatsView {
  uint32_t engineSec;
  uint32_t lastServiceSec;
  uint32_t odoMeters;
  uint32_t tripAMeters;
  uint32_t tripBMeters;
  uint32_t rideSec;
  uint16_t maxSpeedKmh;
  uint16_t maxRpm;
  uint16_t avgSpeedKmh;
  int32_t svcRemSec; /* <= 0 means service overdue */
  bool svcDue;
};

/** Initialize LittleFS (if not already mounted) and load persisted stats. */
bool statsBegin();
/** Update hour meter, ODO, Trips and session peaks (call from Core 0 loop). */
void statsTick(int speedKmh, int rpm, bool simulated);
/** Force persist stats to LittleFS now (Core 0 only). */
bool statsSave();
/** Reset Trip A, B, or session ('A', 'B', 'S', or 'X' for all trips). */
void statsResetTrip(char which);
/** Mark service completed at current engine hours. */
void statsResetService();
/** Set absolute engine hours (in tenths of an hour, e.g. 125 = 12.5h). */
void statsSetEngineTenths(uint32_t tenths);
/** Set absolute ODO in tenths of a km (e.g. 14250 = 1425.0 km). */
void statsSetOdoTenthsKm(uint32_t tenthsKm);
/** Read a copy of computed stats for UI/Serial. */
StatsView statsGetView();
/** True if LittleFS mounted successfully. */
bool statsFsReady();
