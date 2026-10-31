# Delivery — ESP32_Beskar2d2

How the firmware is built, checked, flashed and where it lands.

← [Publishing](INDEX.md) · Architecture: [🧩Manual and Artifacts/ARCHITECTURE.md](../%F0%9F%A7%A9Manual%20and%20Artifacts/ARCHITECTURE.md)

## What is delivered

A firmware image flashed over USB onto one ESP32 board (`wemos_d1_mini32`) inside the Beskar2D2 droid. There is no container, no site and no release artifact: the source in this repository, at the commit the NODE.BareMetal submodule pointer names, is the delivered thing. Nothing deploys it automatically.

## Build

```sh
cp include/secrets.h.example include/secrets.h   # once per checkout; fill in WIFI_SSID / WIFI_PASSWORD
pio run                                          # → .pio/build/wemos_d1_mini32/firmware.bin
```

- `platformio.ini`: one environment, `wemos_d1_mini32`; `platform = espressif32@^6` (the Arduino-ESP32 2.x core the LEDC calls need); libraries Adafruit BusIO, INA219, MPU6050, SSD1306, GFX, each by caret version; `-Os`; `board_build.partitions = partitions.csv`.
- `include/secrets.h` is required and gitignored (`.gitignore`). The build fails without it rather than compiling an empty SSID.

## Flash

```sh
pio run -t upload                                       # auto-detected port
PLATFORMIO_UPLOAD_PORT=/dev/ttyUSB0 pio run -t upload   # named port, this run only
pio device monitor                                      # 115200: probe results, MAC, IP
```

`pre_upload_erase.py` runs first and **erases the whole flash** (`esptool.py erase_flash`, at `upload_speed` 921600, on the port PlatformIO resolved), then PlatformIO writes bootloader, partition table and app. NVS and SPIFFS are wiped on every upload.

## Check (operator-run)

```sh
./check.sh
```

1. `tools/check_sensors_contract.py` — every `data.<key>` the served page reads is a key `handleSensorData()` emits, none emitted twice. Needs only `python3`; always runs.
2. `pio run -e wemos_d1_mini32` — compiles. Only when `pio` is on `PATH`; a missing `include/secrets.h` is staged from the example for the build and removed after.
3. `pio test -e wemos_d1_mini32 --without-uploading --without-testing` — builds any suites under `test/`; there are none yet, and the script says so.

Without PlatformIO, steps 2–3 print `⚠ SKIPPED` and the script's exit status is step 1's. No CI runs any of it; the operator is the gate.

## Where it lands

- **Repository:** private `LikeDotAudio/APK.firmware.ESP32_Beskar2d2`, branch `main`. Split out of NODE.BareMetal with its history on 2026-10-31.
- **In the monorepo:** the NODE.BareMetal submodule `FIRMWARE/ESP32_Beskar2d2`. A change here is delivered to the monorepo by bumping that pointer in NODE.BareMetal (and NODE.BareMetal's pointer in the root).
- **On the bench:** the board, by `pio run -t upload` from a checkout with its own `secrets.h`.

## Not delivered here

- The droid's site, CAD, electrical and audio material: `REMOTE.Beskar2d2.com`, which points here for firmware.
- Anything on the APK.audio bus: this board is not on it (see the audit).

## Delivered from the 2026-10-30 audit

Each item is one finding in [🔍Audits/ARCHITECTURE-AUDIT.md](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md). PlatformIO is not installed on this bench, so the firmware edits were checked with `g++ -fsyntax-only` against stub Arduino headers (`src/webpage.cpp`, both motor drivers: clean), not compiled for the ESP32; `./check.sh` compiles them wherever `pio` exists.

- **Credentials out of the source (finding 1)** — already done before the split: `src/webpage.cpp` includes the gitignored `include/secrets.h`; `include/secrets.h.example` carries the names only. Verified 2026-10-31: `git check-ignore include/secrets.h` matches `.gitignore:8`, no `secrets.h` is tracked, and this repository's history holds no PSK (`git log -p` shows only the template value).
- **Missing OLED libraries declared, dead U8glib removed (finding 2)** — `platformio.ini` lacked `Adafruit SSD1306` and `Adafruit GFX Library`, which `src/main.cpp` and `src/drivers/driver_oled_display.cpp` include, so a clean checkout depended on a library being installed globally. Both added by caret version. `olikraus/U8glib`, its `-D U8G_CLASS_IS_SSD1306_128X64` flag and the vendored 94 KB `include/clib/u8g.h` were included by nothing and are gone.
- **Platform pinned (finding 3)** — `platform = espressif32` floated; now `espressif32@^6`, the line whose Arduino core still has the `ledcSetup`/`ledcAttachPin` API the drivers call.
- **Workspace no longer reaches outside the repo (finding 4)** — `ESP32.code-workspace` opened `..` and `../Dev Hello world for peripherals` (a sibling folder that does not exist in this repository); it now opens `.` only.
- **Boot no longer hangs without Wi-Fi (finding 5)** — `setup_web_server()` looped until connected, so out of range the board never reached `loop()`. It now waits at most `WIFI_CONNECT_TIMEOUT_MS` (20 s, `src/common.h`) and carries on.
- **One PWM range rule, in the drivers (finding 6)** — `/set_param` checked 0–255 but `/bldc` and `/l298_m*` passed any integer to `ledcWrite`. `set_bldc_speed`, `set_l298_motor1` and `set_l298_motor2` now `constrain(speed, 0, 255)`.
- **The BLDC toggle toggles (finding 7)** — `/bldc?enable=toggle` (the page's Enable/Disable button) always called `enable_bldc_motor()`. The driver now remembers the level it drove (`is_bldc_motor_enabled()`), and the toggle flips it.
- **Identity by MAC (finding 8)** — the boot log now prints `WiFi.macAddress()` before the IP.
- **A boundary test, one command (finding 9)** — `tools/check_sensors_contract.py` checks the `/sensors` JSON against its consumer page; `./check.sh` runs it and, where PlatformIO exists, `pio run` and `pio test`.
- **Stale header comment (finding 10)** — `src/main.cpp` still said `upload_port = COM5` was hardcoded and named the long-gone `APK:Softapps`/`APK:BareMetal` paths; it now describes the port auto-detection and this repository.
- **Documentation** — README, PRINCIPLES, ARCHITECTURE, this page, the audit and the improvements list, written 2026-10-31.
