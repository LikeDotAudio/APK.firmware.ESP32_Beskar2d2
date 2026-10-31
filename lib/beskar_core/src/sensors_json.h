#pragma once
#include <stddef.h>
#include "sensor_data.h"

// Writes the GET /sensors document for `d` into `out` (NUL-terminated).
// Returns the length written, or -1 when `size` is too small (out is then "").
// A non-finite reading (a sensor that returned NaN) is written as null, so the
// document is always valid JSON.
int format_sensors_json(char *out, size_t size, const SensorData &d);

// Enough for every key at its widest; a test asserts the real document fits.
#define SENSORS_JSON_MAX 768
