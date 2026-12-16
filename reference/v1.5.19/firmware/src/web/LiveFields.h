#pragma once

#include <Arduino.h>

// Flat field layer for GET /api/live.
//
// The poller keeps a nested snapshot (pv{}, battery{}, grid{}, load{}).
// The map card and the mobile shell address values by flat names such as
// pv_power or battery_soc (the same names ha-solarman profiles use).
// This function renames the snapshot for them: no second register read.
//
// A value that was not read in this snapshot stays null. It never becomes
// a synthetic zero.
//
// Returns "null" when there is no snapshot, else a JSON object.
String buildLiveFields(const String& telemetryJson);
