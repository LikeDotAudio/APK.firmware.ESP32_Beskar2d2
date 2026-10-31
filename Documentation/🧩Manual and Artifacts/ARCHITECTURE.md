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
        │  Wi-Fi: HTTP :80
        ▼
   a browser on the same network
```

It shares no build, no file and no runtime link with the terminal-node container. It is **not on the APK.audio MQTT bus**: the NODE.BareMetal ESP32 taxonomy describes the topics an ESP32 node would use (`APK.audio/System/BareMetal/ESP32/<node>/status|config|control|identify`), and this board does not speak them yet.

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

`loop()`: `collect_all_sensor_data()` (`src/action_data_collation.cpp`, fills the global `SensorData currentSensorData`, skipping uninitialised parts) → `display_on_oled()` → `handle_web_clients()`. Single-threaded and cooperative: a slow I2C read delays the web server and vice versa.

## The HTTP surface

`src/webpage.cpp`: `WebServer server(80)`, credentials from `include/secrets.h`.

| Path | Effect |
|---|---|
| `/` | the control page (HTML/CSS/JS in a raw string literal) |
| `/chart.min.js` | Chart.js 3.9.1 from flash (`include/chartjs_gz.h`, gzipped PROGMEM, `Content-Encoding: gzip`), so the page needs no internet |
| `/sensors` | JSON written by `format_sensors_json()` — `v` (shape version, 1), `fw` (`FW_VERSION`), then 21 readings including the 24 V supply (`power24vVoltage`, `power24vCurrent`); a NaN reading is `null`. The page polls it |
| `/bldc?speed=&direction=forward\|reverse&enable=toggle&brake=apply\|release` | BLDC control |
| `/l298_m1`, `/l298_m2` `?speed=&direction=` | H-bridge motors |
| `/set_param?type=bldc_speed\|l298_m1_speed\|l298_m2_speed&value=0..255` | one speed, range-checked (400 outside it) |
| `/action?command=…` | named commands (enable/disable/forward/reverse/brake for BLDC; stop/forward/reverse per L298 motor) |
| `/emergency_stop` | disable + brake BLDC, stop both L298 motors |
| `/calibrate_imu` | re-run the MPU6050 calibration (blocks the loop while it samples) |

Every request is a `GET`; none is authenticated.

`/sensors` adds keys without a bump; renaming or removing one bumps `SENSORS_JSON_VERSION`. `tools/check_sensors_contract.py` checks that every `data.<key>` the page reads is a key the formatter emits.

## The logic library

`lib/beskar_core/` (a PlatformIO private library, no Arduino dependency) holds what can be tested off the board: `firmware_version.h` (`FW_VERSION`, `SENSORS_JSON_VERSION`), `sensor_data.h` (`SensorData`), `motor_logic.h` (`clamp_duty()`, `EnableLatch`), `sensors_json.{h,cpp}`. The board build links it; `pio test -e native` builds it for the host with `test/test_core`.

## Files

| | |
|---|---|
| `platformio.ini` | `wemos_d1_mini32` (the default env: library versions, partition table, the erase hook) and `native` (host unit tests) |
| `partitions.csv` | nvs 20 KB, otadata 8 KB, app0 3 MB, spiffs 960 KB |
| `pre_upload_erase.py` | SCons pre-upload hook: `esptool.py erase_flash` on PlatformIO's resolved port |
| `include/secrets.h.example` | the template for the gitignored `include/secrets.h` |
| `check.sh`, `tools/check_sensors_contract.py` | every check in one command |
| `tools/embed_chartjs.py`, `include/chartjs_gz.h` | the pinned, sha256-verified, gzipped Chart.js and its generator (the header is generated; do not edit) |
| `lib/beskar_core/`, `test/test_core/` | the host-testable logic and its Unity tests (`[env:native]`) |
| `ESP32.code-workspace` | VS Code workspace for this folder only |
