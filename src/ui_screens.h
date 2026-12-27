/**
 * Secondary round screens for GC9B72 360×360:
 * - SCREEN_TRIP: Trip Computer (Engine Hours, Service, ODO, Trip A/B, Max/Avg)
 * - SCREEN_DIAG: On-Bike Sensor Diagnostics (RPM/SPD Hz, Gear GPIO mask, HB, Buttons, Flash)
 */
#pragma once

#include "cluster_ipc.h"
#include "lgfx_enduro.h"

void uiScreenTripDraw(Tft &tft, const ClusterSnapshot &s, bool force);
void uiScreenDiagDraw(Tft &tft, const ClusterSnapshot &s, bool force);
