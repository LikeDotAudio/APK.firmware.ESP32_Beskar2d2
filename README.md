# 🤖 ESP32_Beskar2d2

**Written & Maintained by Anthony P. Kuzub** (`i @ Like . audio`)

The body-controller firmware for **Beskar2D2**, the full-size astromech droid whose build record is the site beskar2d2.com. One PlatformIO project for one ESP32 board (`wemos_d1_mini32`, Arduino framework): it owns one I2C bus behind a TCA9548A multiplexer (an SSD1306 OLED, three INA219 current/voltage monitors, an MPU6050 IMU, two proximity sensors), drives a BLDC motor (RioRand ZS-Z11H, with three Hall sensors for RPM) and two DC motors on an L298 H-bridge, and serves a control page and a small HTTP API on port 80 of the Wi-Fi network it joins.

| | |
|---|---|
| **Board** | `wemos_d1_mini32` (ESP32), `framework = arduino`, platform `espressif32@^6` (Arduino-ESP32 2.x core) |
| **Source** | `src/` (entry `src/main.cpp`; pins, addresses and mux channels in `src/common.h`), `include/` |
| **Repository** | private `LikeDotAudio/APK.firmware.ESP32_Beskar2d2`, mounted in the APK.audio monorepo as the NODE.BareMetal submodule `FIRMWARE/ESP32_Beskar2d2` |
| **Network** | HTTP on `:80` — `/` (the control page), `/sensors` (JSON), `/bldc`, `/l298_m1`, `/l298_m2`, `/set_param`, `/action`, `/emergency_stop`, `/calibrate_imu` |
| **On the APK.audio bus** | no — it speaks HTTP only (see [ARCHITECTURE](Documentation/%F0%9F%A7%A9Manual%20and%20Artifacts/ARCHITECTURE.md)) |

**Wiki:** [Documentation/README.md](Documentation/README.md) — principles, architecture, delivery, the audit.

## Build and flash

You need [PlatformIO](https://platformio.org/) (`pipx install platformio`, or the VS Code extension) and a USB cable to the board.

```sh
cp include/secrets.h.example include/secrets.h   # once; fill in WIFI_SSID / WIFI_PASSWORD
pio run                                          # build
pio run -t upload                                # FULL flash erase, then upload (see below)
pio device monitor                               # serial log at 115200
PLATFORMIO_UPLOAD_PORT=/dev/ttyUSB0 pio run -t upload   # name the port for one run
```

What `platformio.ini` decides, and why it matters:

- **`include/secrets.h` is yours and gitignored.** `src/webpage.cpp` includes it for `WIFI_SSID` and `WIFI_PASSWORD`; `include/secrets.h.example` is the template and carries no values. The build fails without it — on purpose. Never commit it. The Beskar2d2 site's scratch sketch (`Software/ESP32/Hello world webserver/` in `REMOTE.Beskar2d2.com`) reads its credentials the same way.
- **A custom partition table.** `partitions.csv` gives `app0` 3 MB and SPIFFS 960 KB, because the stock table cannot hold this binary. Changing it changes the flash map.
- **Every upload erases the whole flash first.** `pre_upload_erase.py` (an `extra_scripts` pre-hook) runs `esptool.py erase_flash` on the port PlatformIO resolved, so a partial flash across a partition-table change cannot brick the boot. It also wipes NVS and SPIFFS each time.
- **No upload port is declared.** PlatformIO auto-detects it; `PLATFORMIO_UPLOAD_PORT` names one without editing a tracked file.

On boot the serial log prints each peripheral's probe result, then the board's **MAC address** (its identity) and, once Wi-Fi is up, its IP. Open `http://<that IP>/`. If the network is not reachable within 20 s (`WIFI_CONNECT_TIMEOUT_MS`, `src/common.h`) the firmware carries on without it — sensors, OLED and motors keep working — and the core keeps retrying.

## Check

```sh
./check.sh
```

One command for every check: the `/sensors` contract (`tools/check_sensors_contract.py` — the JSON the firmware emits against the keys its own page reads; needs only `python3`), then `pio run` and `pio test` when PlatformIO is on `PATH`. Without PlatformIO those two are skipped with a warning. There are no unit-test suites under `test/` yet.

## Where it plugs in

- **NODE.BareMetal** (the parent repository) owns firmware in the APK.audio tree: its `FIRMWARE/` folder holds MCU projects that share no build with the terminal-node container. The node's ESP32 capability taxonomy (`Documentation/🧩Manual and Artifacts/BareMetal/ESP32/`) names this board as the first one built from it.
- **REMOTE.Beskar2d2.com** (the droid's site and build record — CAD, electrical, audio) points here for the firmware from its `Software/README.md`; it keeps no copy.

## Safety

The HTTP API drives motors and has **no authentication**: anyone on the same Wi-Fi network can move the droid. Use it on a network you control. `/emergency_stop` disables and brakes the BLDC and stops both L298 motors.

<!-- wiki:smoke -->
**Smoke test** — ✅ PASS 1/1 since 2026-10-31 00:39 EDT — [results](Documentation/%F0%9F%A7%A9Manual%20and%20Artifacts/SMOKE.md)
<!-- /wiki:smoke -->
