#pragma once
// The firmware's version, printed at boot and returned in GET /sensors as "fw".
// Bump it with every change that is flashed; tag the commit `v<FW_VERSION>`.
#define FW_VERSION "3.0.0"

// The shape version of the GET /sensors JSON, returned as "v". Bump it when a key
// is renamed or removed (adding a key is not a bump); see sensors_json.cpp.
#define SENSORS_JSON_VERSION 1
