# ESP32_Beskar2d2 contracts

## HTTP, port 80 (`src/webpage.cpp:330-340`)

| Method and path | Arguments | Effect |
|---|---|---|
| `GET /` | - | the control page |
| `GET /chart.min.js` | - | Chart.js from flash, gzip |
| `GET /sensors` | - | the sensor document |
| `GET /nonce` | - | 32 hex characters, one use, 30 s |
| `POST /bldc` | `speed`, `direction=forward\|reverse`, `enable=toggle`, `brake=apply\|release` | BLDC motor |
| `POST /l298_m1`, `/l298_m2` | `speed`, `direction` | DC motors |
| `POST /set_param` | `type=bldc_speed\|l298_m1_speed\|l298_m2_speed`, `value=0..255` | one speed |
| `POST /action` | `command=` see below | named command |
| `POST /emergency_stop` | - | disable and brake BLDC, stop both DC motors |
| `POST /calibrate_imu` | - | calibrate the IMU (blocks the loop) |

`command` values (`webpage.cpp`, `handleAction`): `emergency_stop`, `calibrate_imu`, `bldc_enable`, `bldc_disable`, `bldc_forward`, `bldc_reverse`, `bldc_brake_apply`, `bldc_brake_release`, `l298_m1_stop|forward|reverse`, `l298_m2_stop|forward|reverse`. Note: `emergency_stop` and `calibrate_imu` through `/action` answer `401`, because `handleAction` spends the nonce and then calls a handler that checks it again.

### Authorisation (`lib/beskar_core/src/api_auth.h`)

Each `POST` needs `X-Api-Nonce` and `X-Api-Mac`. The MAC is hex HMAC-SHA256(`API_TOKEN`, nonce + `\n` + uri). The uri is the path, then `?name=value&...` for each argument in order, decoded. A `GET` gives `405`. A wrong proof gives `401`. A token that is empty or `change-me` refuses all writes. 8 nonces at most are live (`NONCE_SLOTS`).

## `/sensors` document, version 1 (`lib/beskar_core/src/sensors_json.cpp`)

Keys: `v`, `fw`, `frontProximityCm`, `rearProximityCm`, `accelX`, `accelY`, `accelZ`, `gyroX`, `gyroY`, `gyroZ`, `temperature`, `hbridge1Voltage`, `hbridge1Current`, `hbridge2Voltage`, `hbridge2Current`, `bldcVoltage`, `bldcCurrent`, `power24vVoltage`, `power24vCurrent`, `hall_state_a`, `hall_state_b`, `hall_state_c`, `bldc_rpm`. A value that is not finite is `null`. A new key does not change `v`. A renamed or removed key does.

## MQTT telemetry (`src/bus.cpp`, `lib/beskar_core/src/bus_topics.h`)

Publish only. No subscriptions. Retained. Topic: `APK.audio/System/BareMetal/ESP32/<MAC without colons>/<module>`.

Modules: `identity/heartbeat`, `gpio/sensors/proximity`, `gpio/sensors/accelerometer`, `gpio/sensors/hall`, `gpio/sensors/voltage_current`, `gpio/motors/bldc`, `time/uptime`, `network/wifi_station`, `diagnostics/heap_and_task_monitor`.

Payload: an array of `BareMetalTelemetry` rows `{node, key, value, unit?, quality?, last_seen}`. Last Will on `identity/heartbeat`: `status: offline`, `quality: last_will`. Client id is the node id. Period 5000 ms; retry 10000 ms; nothing is sent before SNTP sets the clock. Largest document 1536 bytes.

## Build settings, `include/secrets.h`

`WIFI_SSID`, `WIFI_PASSWORD`, `API_TOKEN`, `MQTT_HOST` (`""` = off), `MQTT_PORT`, `MQTT_USER`, `MQTT_PASSWORD`, `NTP_SERVER`.

## Pins and addresses

All in `src/common.h`: I2C 21/22; TCA9548A `0x70`; OLED `0x3C`; MPU6050 `0x68`; INA219 `0x40`, `0x41`; BLDC PWM 13, DIR 25, BRAKE 26, STOP 27; L298 12/14/23 and 32/33/15; Hall 36/39/34.

## Tools

- `tools/check_bus_topics.py [DATA.ESP32/SRC]` compares the `BUS_MODULE_*` names with the DATA.ESP32 manifest. The argument, or `APK_DATA_ESP32`, gives that folder. With no folder the check is skipped and passes (`tools/check_bus_topics.py:43-47`).

## External standards

HTTP/1.1, HMAC-SHA256 (RFC 4231 vectors in `test/test_auth`), MQTT 3.1.1, ISO 8601 UTC, and the monorepo `contracts/` family `bareMetal`.

## HTTP responses (`src/webpage.cpp`)

| Item | Kept at |
|---|---|
| `/nonce`: `text/plain`, `Cache-Control: no-store` | `:73-83` |
| `405` with `Allow: POST`; `401` with one of two texts | `:85-99` |
| `/chart.min.js`: `Content-Encoding: gzip`, `Cache-Control: public, max-age=31536000, immutable` | `:102-106` |
| `/sensors`: `500` if the document does not fit | `:193-202` |
| `/set_param`: `400` for a missing or bad `type` or `value` | `:211-231` |
| `/action`: `400` for a missing or unknown `command` | `:277-282` |
| Unknown path: `404`, plain text that repeats the URI and arguments | `:285-298` |
| `/l298_m1`, `/l298_m2`: no `speed` means 0; no `direction` means forward | `:159-191` |
| `/bldc`: only `enable=toggle` has an effect; other values do nothing | `:140-147` |

The page keeps the token in browser `localStorage` under `apiToken` (`web/app.js:72,76`). The canonical URI leaves out the argument `plain` (request body) (`src/webpage.cpp:64`). The board accepts upper-case MAC hex; a URI above 256 bytes is refused; `NONCE_TTL_MS` is 30000 (`lib/beskar_core/src/api_auth.h:22-25`, `:69`, `:98-102`).

## Sensor values: what they are

- **Proximity values are random numbers** from 1.0 to 9.9 (`src/sensors/sensor_proximity.cpp:50-70`). `/sensors` and the bus publish them with no `quality` mark.
- **Gyroscope values are degrees per second** (`src/sensors/sensor_accelerometer.cpp:124-127`), but the bus rows say `rad/s` (`src/bus.cpp:88-90`).
- Accelerometer values are m/s² minus an offset. The Z offset subtracts `1.0`, not 9.81, so Z reads about 1 at rest (`sensor_accelerometer.cpp:86-91`, `:120-122`). The page and the OLED label them `G`.
- `/sensors` gives `0`, not `null`, for a part that did not start (`src/action_data_collation.cpp`). The bus gives `null` with `quality: absent` (`src/bus.cpp:78-119`).
- `power24v*` are copies of the BLDC INA219 reading (`src/action_data_collation.cpp:88-90`). RPM uses 90 Hall changes for each turn (`src/sensors/sensor_Hall.cpp:55-64`).

## Telemetry row keys and units (`src/bus.cpp`)

| Module | Keys (unit) | Line |
|---|---|---|
| `identity/heartbeat` | `status`, `firmware`, `mac`, `ip` | `:61-70` |
| `gpio/sensors/proximity` | `front`, `rear` (cm) | `:78-82` |
| `gpio/sensors/accelerometer` | `accel_x/y/z` (m/s2), `gyro_x/y/z` (rad/s, see above), `temperature` (C) | `:84-93` |
| `gpio/sensors/hall` | `hall_a`, `hall_b`, `hall_c`, `rpm` (rpm) | `:95-102` |
| `gpio/sensors/voltage_current` | `hbridge1_*`, `hbridge2_*`, `bldc_*`, `supply_24v_*`: `voltage` (V), `current` (A) | `:104-114` |
| `gpio/motors/bldc` | `enabled` | `:116-119` |
| `time/uptime` | `uptime` (s) | `:121-122` |
| `network/wifi_station` | `rssi` (dBm) | `:124-125` |
| `diagnostics/heap_and_task_monitor` | `free_heap`, `min_free_heap` (B) | `:127-131` |

The Last Will has QoS 1 and is retained (`:153`). The status words are `online` and `offline` (`lib/beskar_core/src/bus_topics.h:30-31`). Time is UTC from SNTP and is trusted after 1704067200 (`lib/beskar_core/src/telemetry_rows.h:49`).

## Motor and pin behaviour

| Item | Kept at |
|---|---|
| Duty is clamped to 0 to 255; PWM 5 kHz, 8 bit, LEDC channels 0, 1, 2 | `lib/beskar_core/src/motor_logic.h:7-9`, `src/common.h:39-45` |
| BLDC: DIR high = forward, BRAKE high = apply, STOP high = enable; disabled at boot | `src/drivers/driver_bldc_motor.cpp:19-74` |
| L298: IN1/IN3 high = forward; stopped at boot | `src/drivers/driver_l298_hbridge.cpp:4-51` |
| Multiplexer channels: OLED 0, proximity 1 and 2, IMU 3, H-bridge INA219 6, BLDC INA219 7 | `src/common.h:62-68` |
| MPU6050: ±8 g, ±500 °/s, 21 Hz filter; 200 calibration samples at boot and on request | `src/sensors/sensor_accelerometer.cpp:46-48`, `src/common.h:106` |
| Serial console 115200; Wi-Fi wait in `setup()` 20 s at most | `src/main.cpp:101`, `src/common.h:76` |

There is no timeout on motor commands. A motor keeps its last speed when the browser or the Wi-Fi link goes away (`src/webpage.cpp`, `src/main.cpp:276-288`).

## Safety and security limits

- `POST /action?command=emergency_stop` does **not** stop the motors (`401`, see above). Use `POST /emergency_stop`.
- `GET /nonce` needs no token and there are 8 slots. A client that asks for nonces in a loop can push out the nonce of a real request, the stop included (`lib/beskar_core/src/api_auth.h:42-56`).
- HTTP and MQTT have no TLS. MQTT user and password go in clear text (`src/bus.cpp:146-153`).

## Library surface (`lib/beskar_core`, version 0.3.0)

`clamp_duty`, `EnableLatch` (`motor_logic.h`); `api_token_configured`, `api_token_ok` (`api_token.h`); `nonce_table_init`, `nonce_issue`, `api_auth_expected_mac`, `api_auth_ok` (`api_auth.h`); `sha256_*`, `hmac_sha256`, `bytes_to_hex` (`hmac_sha256.h`); `format_sensors_json`, `SENSORS_JSON_MAX` 768 (`sensors_json.h`); `TelemetryRow`, `row_number/bool/string/absent`, `format_iso8601`, `format_telemetry_rows` (`telemetry_rows.h`); `node_segment_from_mac`, `bus_topic` (`bus_topics.h`). `FW_VERSION` is `3.0.0` and `SENSORS_JSON_VERSION` is 1 (`firmware_version.h:4-8`).

## Build, check and flash

| Item | Kept at |
|---|---|
| Environments `wemos_d1_mini32` (default) and `native`; libraries and version ranges | `platformio.ini:11-85` |
| Partitions: `nvs`, `otadata`, `app0` 0x300000, `spiffs` 0xF0000 | `partitions.csv` |
| Each upload erases the whole flash first | `pre_upload_erase.py:14-85` |
| `./check.sh` env `APK_PARITY`, `APK_DATA_ESP32`, `PIO`; exit 1 on a failed step | `check.sh:32-50` |
| Upload port override `PLATFORMIO_UPLOAD_PORT` | `platformio.ini:54-62` |
| `tools/embed_chartjs.py [--check]` (Chart.js 3.9.1, pinned SHA-256), `tools/embed_page.py [--check]` | the two scripts |
| `tools/check_sensors_contract.py`, `tools/check_page_hmac.mjs` (exit 1 on mismatch) | the two scripts |
| CI: `./check.sh` on push and pull request | `.github/workflows/check.yml` |

## Audit coverage

Read completely: `platformio.ini`, `partitions.csv`, `check.sh`, the CI workflow, `pre_upload_erase.py`, the five scripts in `tools/`, `include/secrets.h.example`, `TCA9548A.h`, `webpage.h`, all of `src/`, all of `lib/beskar_core`, the three test files, `web/index.html`, `web/app.js`, `web/style.css`, `README.md`, the three PlatformIO template READMEs, `.gitignore`, the workspace file.
Not read: `include/chartjs_gz.h` and `include/webpage_html.h` (generated from a pinned download and from `web/`), pictures, and the other pages in `Documentation/`. Nothing was built or run, and no board was used.
