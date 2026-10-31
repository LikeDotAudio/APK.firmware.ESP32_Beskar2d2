#pragma once
// Where this board sits on the APK.audio bus. The family is the contracts'
// `bareMetal` (contracts/src/topics/builders.ts: target ESP32, retained state):
//
//     APK.audio/System/BareMetal/ESP32/<node>/<module path>
//
// <node> is the board's MAC, colons removed (identity = MAC, never IP). Every
// module path below is one DATA.ESP32 manifest's own `topic` (its OcaTable),
// so the panels those manifests describe bind to what this board publishes
// without a lookup table. tools/check_bus_topics.py checks the list against
// DATA.ESP32 when that repository is checked out beside this one.
#include <stddef.h>

#define BUS_ROOT "APK.audio/System/BareMetal/ESP32"

// DATA.ESP32 IDENTITY/Heartbeat: "periodic liveness with an MQTT Last Will".
// The retained status table, and the Will.
#define BUS_MODULE_HEARTBEAT "identity/heartbeat"
#define BUS_MODULE_PROXIMITY "gpio/sensors/proximity"
#define BUS_MODULE_ACCELEROMETER "gpio/sensors/accelerometer"
#define BUS_MODULE_HALL "gpio/sensors/hall"
#define BUS_MODULE_VOLTAGE_CURRENT "gpio/sensors/voltage_current"
#define BUS_MODULE_BLDC "gpio/motors/bldc"
#define BUS_MODULE_UPTIME "time/uptime"
#define BUS_MODULE_WIFI_STATION "network/wifi_station"
#define BUS_MODULE_HEAP "diagnostics/heap_and_task_monitor"

// The two status words, from the contracts' BareMetal status vocabulary
// (MONITOR_PROBE_STATUS_VALUES, contracts/src/monitor-probe.ts).
#define BUS_STATUS_ONLINE "online"
#define BUS_STATUS_OFFLINE "offline"

// The largest retained document (voltage_current: 8 rows); test/test_core
// checks the widest such table fits.
#define BUS_DOC_MAX 1536

// "AA:BB:CC:DD:EE:FF" -> "AABBCCDDEEFF" (upper case). Returns false, and
// writes "", unless `mac` is six colon-separated hex pairs and `out` holds 13.
bool node_segment_from_mac(const char *mac, char *out, size_t size);

// BUS_ROOT "/" node "/" module into `out`. Returns false (out "") if it does
// not fit, or `node`/`module` holds a character the contracts' address
// charset [A-Za-z0-9._:-] (plus '/' between module segments) refuses.
bool bus_topic(char *out, size_t size, const char *node, const char *module);
