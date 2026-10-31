#pragma once
// The retained document a DATA.ESP32 module topic carries: a bare JSON array
// of BareMetalTelemetry rows (contracts/src/baremetal-telemetry.ts):
//
//     [{"node":..,"key":..,"value":..,"unit":..,"quality":..,"last_seen":..}, ...]
//
// value is a number, string, boolean or null; unit and quality are optional;
// last_seen is an ISO-8601 UTC time. A non-finite number is written as null.
#include <stddef.h>
#include <time.h>

enum RowKind { ROW_NUMBER, ROW_BOOL, ROW_STRING, ROW_NULL };

struct TelemetryRow {
  const char *key;
  RowKind kind;
  double number;      // ROW_NUMBER
  int decimals;       // ROW_NUMBER
  bool flag;          // ROW_BOOL
  const char *text;   // ROW_STRING
  const char *unit;   // optional, nullptr = omitted
  const char *quality; // optional, nullptr = omitted
};

inline TelemetryRow row_number(const char *key, double v, int decimals, const char *unit) {
  return TelemetryRow{key, ROW_NUMBER, v, decimals, false, nullptr, unit, nullptr};
}
inline TelemetryRow row_bool(const char *key, bool v) {
  return TelemetryRow{key, ROW_BOOL, 0, 0, v, nullptr, nullptr, nullptr};
}
inline TelemetryRow row_string(const char *key, const char *v) {
  return TelemetryRow{key, ROW_STRING, 0, 0, false, v, nullptr, nullptr};
}
// A key the board has but cannot read now (its part failed to probe).
inline TelemetryRow row_absent(const char *key, const char *unit) {
  return TelemetryRow{key, ROW_NULL, 0, 0, false, nullptr, unit, "absent"};
}

// "2026-10-31T04:05:06Z" for `t` (UTC). Returns false (out "") if `out` < 21.
bool format_iso8601(time_t t, char *out, size_t size);

// Writes the array for `count` rows of `node`, all stamped `last_seen`.
// Returns the length, or -1 (out "") when it does not fit.
int format_telemetry_rows(char *out, size_t size, const char *node, const char *last_seen,
                          const TelemetryRow *rows, size_t count);

// A wall clock is trusted once it is past this (2024-01-01): before SNTP has
// answered, an ESP32's time() counts from 1970 and last_seen would be a lie.
#define CLOCK_TRUSTED_AFTER 1704067200
