#pragma once

#include <Arduino.h>

/** Parse "UI key=val ..." — returns true if any field changed. */
bool serialUiApply(char *args);

/** Short summary (legacy UI GET). */
void serialUiPrint();

/** Full v19 config dump (UI DUMP) for bidirectional Enduro Studio Pull. */
void serialUiDump();
