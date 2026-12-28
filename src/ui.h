/**
 * Production rider UI for GC9B72 360×360 (LovyanGFX, Core 1).
 */
#pragma once

#include "cluster_ipc.h"
#include "lgfx_enduro.h"

void uiBegin(Tft &tft);
void uiReload();
void uiBootAnim(Tft &tft, const ClusterSnapshot &initSnap);
void uiDrawBootLogoOnly(Tft &tft);
void uiDrawChrome();
/** Render active screen from Core 0 snapshot. Returns true if arc still catching up. */
bool uiUpdateSnapshot(const ClusterSnapshot &snap, bool force);
