#pragma once

#include <Arduino.h>

/** Parse "UI key=val ..." — returns true if any field changed. */
bool serialUiApply(char *args);

/** Short summary (legacy UI GET). */
void serialUiPrint();

/** Parse "TH <id> reset | key=val ..." into g_ui.themeCustom. */
bool serialThemeApply(char *args);

/** Full v21 config dump (UI DUMP) for bidirectional Enduro Studio Pull. */
void serialUiDump();
