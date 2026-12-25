# Architecture — ESP32_Beskar2d2

How the Beskar2D2 body-controller firmware is built: one ESP32, one cooperative loop, one I2C bus behind a multiplexer, one HTTP server.

← [Manual and Artifacts](INDEX.md) · Build and flash: [🌍Publishing/DELIVERY.md](../%F0%9F%8C%8DPublishing/DELIVERY.md)

## Where it sits

```
REMOTE.Beskar2d2.com  (the droid's site + build record; Software/README.md points here)
        │
NODE.BareMetal        (owns firmware in APK.audio; FIRMWARE/ is MCU projects, no shared build)
  └─ FIRMWARE/ESP32_Beskar2d2   ← this repository (submodule)
        │  USB serial: flash + 115200 log
        │  Wi-Fi: HTTP :80 (control: POST + nonce/HMAC)     MQTT :1883 (telemetry only, retained)
        ▼                                                    ▼
   a browser on the same network                      the APK.audio broker (DATABUS.Broker.MQTT)
```

It shares no build, no file and no runtime link with the terminal-node container. On the APK.audio bus it publishes **telemetry only** (see *The bus* below) and subscribes to nothing; every control stays on HTTP.

## Hardware it owns

All pins, I2C addresses and multiplexer channels are `#define`s in `src/common.h`.

| Part | Interface | Code |
|---|---|---|
| TCA9548A I2C multiplexer @ `0x70` | I2C SDA 21 / SCL 22 | `src/TCA9548A.cpp`, `include/TCA9548A.h` (a local driver), `src/drivers/driver_multiplexor.cpp` (init + per-channel I2C scanner) |
| SSD1306 128×64 OLED @ `0x3C` | mux ch 0 | `src/drivers/driver_oled_display.cpp` (Adafruit SSD1306) |
| Front / rear proximity | mux ch 1 / 2 | `src/sensors/sensor_proximity.cpp` |
| MPU6050 IMU @ `0x68` | mux ch 3 | `src/sensors/sensor_accelerometer.cpp` (Adafruit MPU6050; boot-time calibration, 200 samples) |
| INA219 ×2 (H-bridge 1 `0x40`, 2 `0x41`) | mux ch 6 | `src/sensors/sensor_voltage_Current.cpp` |
| INA219 (BLDC supply `0x40`) | mux ch 7 — same address as H-bridge 1, separated by the mux | same |
| RioRand ZS-Z11H BLDC driver | PWM 13 (LEDC ch 0), DIR 25, BRAKE 26, STOP 27 | `src/drivers/driver_bldc_motor.cpp` |
| Hall sensors A/B/C | GPIO 36, 39, 34 (input-only), interrupts | ISRs in `src/main.cpp`, `src/sensors/sensor_Hall.cpp` (RPM) |
| L298 H-bridge, 2 motors | IN1 12 / IN2 14 / ENA 23 (LEDC ch 1); IN3 32 / IN4 33 / ENB 15 (LEDC ch 2) | `src/drivers/driver_l298_hbridge.cpp` |

PWM is the ESP32 LEDC peripheral at 5 kHz, 8 bit; the drivers clamp every duty to 0–255. They use the Arduino-ESP32 **2.x** LEDC API (`ledcSetup` / `ledcAttachPin`), which is why `platformio.ini` pins `platform = espressif32@^6`.

## Control flow

`setup()` (`src/main.cpp`): serial → `Wire.begin` → create the I2C objects → bring up the mux; only if it answers, scan each channel and probe OLED, proximity, IMU (then calibrate) and INA219s → motor drivers and Hall interrupts (not I2C, always tried) → `setup_web_server()`. Each probe sets an `is_*_initialized` flag; a failed probe leaves its pointer `nullptr`.

`loop()`: `collect_all_sensor_data()` (`src/action_data_collation.cpp`, fills the global `SensorData currentSensorData`, skipping uninitialised parts) → `display_on_oled()` → `handle_web_clients()` → `handle_bus()`. Single-threaded and cooperative: a slow I2C read delays the web server and vice versa.

## The HTTP surface

`src/webpage.cpp`: `WebServer server(80)`, credentials from `include/secrets.h`.

| Path | Effect |
|---|---|
| `GET /` | the control page (`web/`, embedded as `include/webpage_html.h` by `tools/embed_page.py`), with the API-token field |
| `GET /chart.min.js` | Chart.js 3.9.1 from flash (`include/chartjs_gz.h`, gzipped PROGMEM, `Content-Encoding: gzip`), so the page needs no internet |
| `GET /sensors` | JSON written by `format_sensors_json()` — `v` (shape version, 1), `fw` (`FW_VERSION`), then 21 readings including the 24 V supply (`power24vVoltage`, `power24vCurrent`); a NaN reading is `null`. The page polls it |
| `POST /bldc?speed=&direction=forward\|reverse&enable=toggle&brake=apply\|release` | BLDC control |
| `POST /l298_m1`, `/l298_m2` `?speed=&direction=` | H-bridge motors |
| `POST /set_param?type=bldc_speed\|l298_m1_speed\|l298_m2_speed&value=0..255` | one speed, range-checked (400 outside it) |
| `POST /action?command=…` | named commands (enable/disable/forward/reverse/brake for BLDC; stop/forward/reverse per L298 motor) |
| `POST /emergency_stop` | disable + brake BLDC, stop both L298 motors |
| `POST /calibrate_imu` | re-run the MPU6050 calibration (blocks the loop while it samples) |

Reads are `GET` and need nothing. Every `POST` route starts with `authorised()`: a `GET` there is `405` (`Allow: POST`); then `api_auth_ok()` (`lib/beskar_core/src/api_auth.h`) or `401`: the `X-Api-Nonce` must be one `GET /nonce` issued (`handleNonce()`, 16 bytes of `esp_random()`, a table of 8 slots, oldest evicted, 30 s TTL) and is spent on first use whatever the outcome; `X-Api-Mac` must equal hex HMAC-SHA256(`API_TOKEN`, nonce `\n` canonical uri), compared in constant time. The canonical uri is `server.uri()` then `?name=value&…` for each argument in order with decoded values (`canonical_uri()`, skipping WebServer's `plain` body arg). It is always false when `API_TOKEN` is empty or the example's `change-me` (`api_token_configured()`). SHA-256/HMAC are header-only (`hmac_sha256.h`) so the same code runs natively in `test/test_auth` (RFC 4231 vectors); the page's JS twin `beskarHmacHex()` is checked against the same vectors by `tools/check_page_hmac.mjs`. `WebServer` keeps only the headers it was told to (`collectHeaders`), so both headers are registered in `setup_web_server()`.

`/sensors` adds keys without a bump; renaming or removing one bumps `SENSORS_JSON_VERSION`. `tools/check_sensors_contract.py` checks that every `data.<key>` the page reads is a key the formatter emits.

## The bus

`src/bus.cpp`, PubSubClient over `WiFiClient`, settings from `include/secrets.h` (`MQTT_HOST` `""` = off). Telemetry only: it publishes and never subscribes.

- **Family.** The contracts' `bareMetal` (`contracts/src/topics/builders.ts`), target `ESP32`, **retained** state: `APK.audio/System/BareMetal/ESP32/<node>/<module>`. `<node>` is the Wi-Fi MAC without colons (`A4CF120B7E99`) — identity, never the IP. Topic segments are checked against the contracts' address charset by `bus_topic()`.
- **Modules.** Each is one DATA.ESP32 manifest's own OcaTable topic (`lib/beskar_core/src/bus_topics.h`; `tools/check_bus_topics.py` checks them against DATA.ESP32 when asked):

| Module | Rows (key · unit) |
|---|---|
| `identity/heartbeat` | `status` (`online`), `firmware`, `mac`, `ip` — and the **Last Will**: `status` `offline`, quality `last_will` |
| `gpio/sensors/proximity` | `front`, `rear` · cm |
| `gpio/sensors/accelerometer` | `accel_x/y/z` · m/s2, `gyro_x/y/z` · rad/s, `temperature` · C |
| `gpio/sensors/hall` | `hall_a/b/c`, `rpm` · rpm |
| `gpio/sensors/voltage_current` | `hbridge1_*`, `hbridge2_*`, `bldc_*`, `supply_24v_*` — `_voltage` · V, `_current` · A |
| `gpio/motors/bldc` | `enabled` |
| `time/uptime` | `uptime` · s |
| `network/wifi_station` | `rssi` · dBm |
| `diagnostics/heap_and_task_monitor` | `free_heap`, `min_free_heap` · B |

- **Payload.** A bare array of `BareMetalTelemetry` rows (`contracts/src/baremetal-telemetry.ts`): `node`, `key`, `value` (number/string/bool/null), optional `unit` and `quality`, `last_seen` (ISO-8601 UTC). A part that failed its probe reports `value: null, quality: "absent"`; a NaN reading is `null`. Written by `format_telemetry_rows()` (`lib/beskar_core/src/telemetry_rows.cpp`); the documents in the unit tests validate against `contracts/schemas/BareMetalTelemetry.schema.json`.
- **Status words** are the contracts' BareMetal pair `online` / `offline` (`MONITOR_PROBE_STATUS_VALUES`). The Will is fixed at connect, so its `last_seen` is the connect time: the last moment the board was known alive.
- **Timing.** Nothing is published until SNTP (`NTP_SERVER`) has set the clock past 2024, since every row needs `last_seen`. Then every `TELEMETRY_INTERVAL_MS` (5 s) all tables are republished; a failed connect waits `BUS_RETRY_MS` (10 s); a connect attempt can block the loop for up to the socket timeout. Client id = the node id (so one broker ACL `pattern` line, `%c`, fits every board), QoS 1 Will, clean session.
- **Panel.** No panel is published from the board: the DATA.ESP32 manifests are the frames for these topics, and who presents them at `Gui/Panels/<device>` is a handoff (see [IMPROVEMENTS](../%F0%9F%9B%A3Roadmap/IMPROVEMENTS.md)).

## The logic library

`lib/beskar_core/` (a PlatformIO private library, no Arduino dependency) holds what can be tested off the board: `firmware_version.h` (`FW_VERSION`, `SENSORS_JSON_VERSION`), `sensor_data.h` (`SensorData`), `motor_logic.h` (`clamp_duty()`, `EnableLatch`), `api_token.h` (`api_token_ok()`), `sensors_json.{h,cpp}`, `bus_topics.h` and `telemetry_rows.{h,cpp}` (topics, node id, the rows, ISO time). The board build links it; `pio test -e native` builds it for the host with `test/test_core` and `test/test_bus`.

## Files

| | |
|---|---|
| `platformio.ini` | `wemos_d1_mini32` (the default env: library versions, partition table, the erase hook) and `native` (host unit tests) |
| `partitions.csv` | nvs 20 KB, otadata 8 KB, app0 3 MB, spiffs 960 KB |
| `pre_upload_erase.py` | SCons pre-upload hook: `esptool.py erase_flash` on PlatformIO's resolved port |
| `include/secrets.h.example` | the template for the gitignored `include/secrets.h` |
| `check.sh`, `tools/check_sensors_contract.py` | every check in one command |
| `tools/embed_chartjs.py`, `include/chartjs_gz.h` | the pinned, sha256-verified, gzipped Chart.js and its generator (the header is generated; do not edit) |
| `lib/beskar_core/`, `test/test_core/`, `test/test_bus/` | the host-testable logic and its Unity tests (`[env:native]`) |
| `src/bus.cpp`, `tools/check_bus_topics.py` | the MQTT telemetry publisher, and the opt-in check of its topics against DATA.ESP32 |
| `ESP32.code-workspace` | VS Code workspace for this folder only |
