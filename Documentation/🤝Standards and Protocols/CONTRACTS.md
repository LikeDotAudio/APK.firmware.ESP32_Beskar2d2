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
