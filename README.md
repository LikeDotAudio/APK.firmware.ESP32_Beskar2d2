# 🤖 ESP32_Beskar2d2

**Written & Maintained by Anthony P. Kuzub** (`i @ Like . audio`)

The body-controller firmware for **Beskar2D2**, the full-size astromech droid whose build record is the site beskar2d2.com. One PlatformIO project for one ESP32 board (`wemos_d1_mini32`, Arduino framework): it owns one I2C bus behind a TCA9548A multiplexer (an SSD1306 OLED, three INA219 current/voltage monitors, an MPU6050 IMU, two proximity sensors), drives a BLDC motor (RioRand ZS-Z11H, with three Hall sensors for RPM) and two DC motors on an L298 H-bridge, and serves a control page and a small HTTP API on port 80 of the Wi-Fi network it joins.

| | |
|---|---|
| **Board** | `wemos_d1_mini32` (ESP32), `framework = arduino`, platform `espressif32@^6` (Arduino-ESP32 2.x core) |
| **Source** | `src/` (entry `src/main.cpp`; pins, addresses and mux channels in `src/common.h`), `include/` |
| **Repository** | private `LikeDotAudio/APK.firmware.ESP32_Beskar2d2`, mounted in the APK.audio monorepo as the NODE.BareMetal submodule `FIRMWARE/ESP32_Beskar2d2` |
| **Version** | `FW_VERSION` in `lib/beskar_core/src/firmware_version.h` (now `0.3.0`), printed at boot and returned in `/sensors` as `fw` |
| **HTTP** (`:80`) | reads, `GET`, no token: `/` (the control page), `/chart.min.js` (Chart.js, served from flash), `/sensors` (JSON, shape `v: 1`). `GET /nonce` (single-use, for the next control). Control, `POST` + `X-Api-Nonce`/`X-Api-Mac`: `/bldc`, `/l298_m1`, `/l298_m2`, `/set_param`, `/action`, `/emergency_stop`, `/calibrate_imu` |
| **On the APK.audio bus** | telemetry only: retained `BareMetalTelemetry` tables under `APK.audio/System/BareMetal/ESP32/<MAC>/…` (the DATA.ESP32 module topics), status `online` with an `offline` Last Will at `…/identity/heartbeat`. It subscribes to nothing; control stays HTTP (see [ARCHITECTURE](Documentation/%F0%9F%A7%A9Manual%20and%20Artifacts/ARCHITECTURE.md)) |

**Wiki:** [Documentation/README.md](Documentation/README.md) — principles, architecture, delivery, the audit.

## Build and flash

You need [PlatformIO](https://platformio.org/) (`pipx install platformio`, or the VS Code extension) and a USB cable to the board.

```sh
cp include/secrets.h.example include/secrets.h   # once; fill in Wi-Fi, API_TOKEN, and the broker (MQTT_HOST "" = no bus)
pio run                                          # build
pio run -t upload                                # FULL flash erase, then upload (see below)
pio device monitor                               # serial log at 115200
PLATFORMIO_UPLOAD_PORT=/dev/ttyUSB0 pio run -t upload   # name the port for one run
```

What `platformio.ini` decides, and why it matters:

- **`include/secrets.h` is yours and gitignored.** It holds `WIFI_SSID`/`WIFI_PASSWORD`, `API_TOKEN` (the HTTP control token), and the bus settings `MQTT_HOST`/`MQTT_PORT`/`MQTT_USER`/`MQTT_PASSWORD`/`NTP_SERVER`; `include/secrets.h.example` is the template and carries no real values. The build fails without it, or without any of those names — on purpose. A secrets.h written before 0.3.0 needs the two new sections copied in. Never commit it. The Beskar2d2 site's scratch sketch (`Software/ESP32/Hello world webserver/` in `REMOTE.Beskar2d2.com`) reads its credentials the same way.
- **A custom partition table.** `partitions.csv` gives `app0` 3 MB and SPIFFS 960 KB, because the stock table cannot hold this binary. Changing it changes the flash map.
- **Every upload erases the whole flash first.** `pre_upload_erase.py` (an `extra_scripts` pre-hook) runs `esptool.py erase_flash` on the port PlatformIO resolved, so a partial flash across a partition-table change cannot brick the boot. It also wipes NVS and SPIFFS each time.
- **No upload port is declared.** PlatformIO auto-detects it; `PLATFORMIO_UPLOAD_PORT` names one without editing a tracked file.

On boot the serial log prints each peripheral's probe result, then the board's **MAC address** (its identity) and, once Wi-Fi is up, its IP. Open `http://<that IP>/`. If the network is not reachable within 20 s (`WIFI_CONNECT_TIMEOUT_MS`, `src/common.h`) the firmware carries on without it — sensors, OLED and motors keep working — and the core keeps retrying.

## Check

```sh
./check.sh
```

One command for every check: the `/sensors` contract (`tools/check_sensors_contract.py` — the keys the formatter emits against the keys the page reads), the embedded Chart.js against its pinned sha256 (`tools/embed_chartjs.py --check`), then — when PlatformIO is `pio` on `PATH` or named by `$PIO` — the host unit tests (`pio test -e native`, Unity, `test/test_core` and `test/test_bus`: 21 cases) and the board build (`pio run`). Without PlatformIO the last two are skipped with a warning.

The page works without internet: Chart.js 3.9.1 is embedded gzipped in `include/chartjs_gz.h`, generated and sha256-verified by `tools/embed_chartjs.py`.

## Where it plugs in

- **NODE.BareMetal** (the parent repository) owns firmware in the APK.audio tree: its `FIRMWARE/` folder holds MCU projects that share no build with the terminal-node container. The node's ESP32 capability taxonomy (`Documentation/🧩Manual and Artifacts/BareMetal/ESP32/`) names this board as the first one built from it.
- **REMOTE.Beskar2d2.com** (the droid's site and build record — CAD, electrical, audio) points here for the firmware from its `Software/README.md`; it keeps no copy.

## Safety

Every route that moves anything is a `POST` that proves it holds `API_TOKEN` **without sending it** (since 3.0.0, root ROAD-3534): it fetches a nonce from `GET /nonce` (single use, good for 30 s, at most 8 outstanding) and sends `X-Api-Nonce: <nonce>` with `X-Api-Mac: <hex HMAC-SHA256(API_TOKEN, nonce + "\n" + uri)>`, where `uri` is the path then each query argument in order (`/set_param?type=bldc_speed&value=150`). A missing, used, expired or wrong proof gets `401`, a `GET` gets `405`. A board built with the example's `change-me` (or an empty token) refuses every write. The page asks for the token once, keeps it in that browser's `localStorage` and computes the MAC itself (plain JS SHA-256, since `crypto.subtle` does not exist on `http://`). By the owner's decision this includes `/emergency_stop`: **without the token the page cannot stop the motors** — cutting power is the stop that needs no token. The token never crosses the wire, and a captured request cannot be replayed (its nonce is spent). The traffic itself is still plain HTTP: someone on the path can read the telemetry, and can drop or delay a request, but cannot forge, alter or repeat one.

```sh
U=/emergency_stop
N=$(curl -s "http://<ip>/nonce")
M=$(printf '%s\n%s' "$N" "$U" | openssl dgst -sha256 -hmac "$TOKEN" -r | cut -d' ' -f1)
curl -X POST -H "X-Api-Nonce: $N" -H "X-Api-Mac: $M" "http://<ip>$U"
```

<!-- wiki:smoke -->
**Smoke test** — ✅ PASS 1/1 since 2026-10-31 00:39 EDT — [results](Documentation/%F0%9F%A7%A9Manual%20and%20Artifacts/SMOKE.md)
<!-- /wiki:smoke -->

## Documentation

- [Manual](Documentation/%F0%9F%A7%A9Manual%20and%20Artifacts/MANUAL.md) (Simplified Technical English, with screenshot)
- [Contracts](Documentation/%F0%9F%A4%9DStandards%20and%20Protocols/CONTRACTS.md)
- [Character](Documentation/%F0%9F%8F%9BPhilosophy/CHARACTER.md)
- [Development ideas](Documentation/%F0%9F%92%A1Notes%20and%20Ideas/DEVELOPMENT-IDEAS.md)
