# Delivery — ESP32_Beskar2d2

How the firmware is built, checked, flashed and where it lands.

← [Publishing](INDEX.md) · Architecture: [🧩Manual and Artifacts/ARCHITECTURE.md](../%F0%9F%A7%A9Manual%20and%20Artifacts/ARCHITECTURE.md)

## What is delivered

A firmware image flashed over USB onto one ESP32 board (`wemos_d1_mini32`) inside the Beskar2D2 droid. There is no container, no site and no release artifact: the source in this repository, at the commit the NODE.BareMetal submodule pointer names, is the delivered thing. Nothing deploys it automatically.

## 3.0.0 — the token stays on the board (2026-11-05, root ROAD-3534)

Breaking for every control client: `X-Api-Token` is gone. A control `POST` carries `X-Api-Nonce` (from `GET /nonce`, single use, 30 s) and `X-Api-Mac` = hex HMAC-SHA256(token, nonce `\n` uri); README §Safety has the curl recipe. `FW_VERSION` was still `0.3.0` under the `v2.0.0` tag; it is now `3.0.0`. Checks: `test/test_auth` (13 native tests, RFC 4231 vectors), `tools/check_page_hmac.mjs` (the page's JS agrees), both in `./check.sh` and CI.

## Build

```sh
cp include/secrets.h.example include/secrets.h   # once per checkout; fill in Wi-Fi, API_TOKEN, the broker
pio run                                          # → .pio/build/wemos_d1_mini32/firmware.bin
```

- `platformio.ini`: the default environment `wemos_d1_mini32` (plus `native`, for host tests only); `platform = espressif32@^6` (the Arduino-ESP32 2.x core the LEDC calls need); libraries Adafruit BusIO, INA219, MPU6050, SSD1306, GFX and PubSubClient, each by caret version; `-Os`; `board_build.partitions = partitions.csv`.
- `include/secrets.h` is required and gitignored (`.gitignore`): Wi-Fi, `API_TOKEN`, `MQTT_HOST`/`MQTT_PORT`/`MQTT_USER`/`MQTT_PASSWORD`, `NTP_SERVER`. The build fails without it, and `#error`s name a missing `API_TOKEN` or `MQTT_HOST` (a pre-0.3.0 secrets.h).
- `include/chartjs_gz.h` is generated (`python3 tools/embed_chartjs.py`: fetch the pinned Chart.js, refuse it unless its sha256 matches, gzip with `mtime=0`) and committed, so the build needs no network.
- The version is `FW_VERSION` in `lib/beskar_core/src/firmware_version.h`; bump it with every flashed change and tag the commit `v<FW_VERSION>`.

Build output, 2026-10-31 (PlatformIO Core 6.2.0, `Espressif 32 (6.13.0)`, `framework-arduinoespressif32 @ 3.20017.241212`; Adafruit BusIO 1.17.4, INA219 1.2.3, MPU6050 2.2.9, SSD1306 2.5.17, GFX 1.13.0, Unified Sensor 1.1.15, PubSubClient 2.8.0), FW 0.3.0:

```
RAM:   [=         ]  14.4% (used 47300 bytes from 327680 bytes)
Flash: [===       ]  30.1% (used 946057 bytes from 3145728 bytes)
========================= [SUCCESS] Took 4.61 seconds =========================
```

(FW 0.2.0 was 47 180 / 942 753 bytes.)

Chart.js accounts for 67 540 bytes of that (199 560 un-gzipped).

## Flash

```sh
pio run -t upload                                       # auto-detected port
PLATFORMIO_UPLOAD_PORT=/dev/ttyUSB0 pio run -t upload   # named port, this run only
pio device monitor                                      # 115200: probe results, MAC, IP
```

`pre_upload_erase.py` registers a pre-action on the `upload` target and **erases the whole flash** (`esptool.py erase_flash`, at `upload_speed` 921600, on the port PlatformIO resolved), then PlatformIO writes bootloader, partition table and app. NVS and SPIFFS are wiped on every upload.

## Check (operator-run)

```sh
./check.sh
```

1. `tools/check_sensors_contract.py` — every `data.<key>` the page reads is a key `format_sensors_json()` emits, none twice, `v` present. `python3` only.
2. `tools/embed_chartjs.py --check` — `include/chartjs_gz.h` un-gzips to the pinned sha256. `python3` only, offline.
   + `tools/check_bus_topics.py` — only with `APK_PARITY=1` (it reads another repository): every bus module is a DATA.ESP32 manifest topic.
3. `pio test -e native` — Unity on the host against `lib/beskar_core`, 21 cases: `test/test_core` (duty clamp, enable latch, `/sensors` shape, NaN → `null`, short buffer, widest document) and `test/test_bus` (the API token check, MAC → node id, topics and the grammar's refusals, ISO time, the `BareMetalTelemetry` rows, the Will, the widest table against `BUS_DOC_MAX`).
4. `pio run -e wemos_d1_mini32` — compiles; a missing `include/secrets.h` is staged from the example and removed after.

PlatformIO is `pio` on `PATH` or the binary in `$PIO`; without it steps 3–4 print `⚠ SKIPPED` and the exit status is steps 1–2's. No CI runs any of it; the operator is the gate.

Last run, 2026-10-31 (`APK_PARITY=1 PIO=<venv>/bin/pio ./check.sh`, exit 0):

```
✓ /sensors contract: 23 keys emitted, 22 read by the page, all present
✓ chartjs_gz.h: Chart.js 3.9.1, sha256 matches the pin
✓ bus topics: all 9 modules are DATA.ESP32 manifest topics
================= 21 test cases: 21 succeeded in 00:00:00.695 =================
wemos_d1_mini32  SUCCESS   00:00:04.606
```

The exact documents `test/test_bus` asserts (a four-row table, the Will, `[]`) were also validated once against `contracts/schemas/BareMetalTelemetry.schema.json` with `jsonschema` (draft 2020-12, format checking on): all valid; a row with a malformed `last_seen` is rejected.

## Where it lands

- **Repository:** private `LikeDotAudio/APK.firmware.ESP32_Beskar2d2`, branch `main`. Split out of NODE.BareMetal with its history on 2026-10-31.
- **In the monorepo:** the NODE.BareMetal submodule `FIRMWARE/ESP32_Beskar2d2`. A change here is delivered to the monorepo by bumping that pointer in NODE.BareMetal (and NODE.BareMetal's pointer in the root).
- **On the bench:** the board, by `pio run -t upload` from a checkout with its own `secrets.h`.

## Not delivered here

- The droid's site, CAD, electrical and audio material: `REMOTE.Beskar2d2.com`, which points here for firmware.
- Bus control: the board subscribes to nothing; control is HTTP.
- The panel at `Gui/Panels/<device>`, the broker ACL entry for this board, and a contracts schema for its status table — handoffs (see [IMPROVEMENTS](../%F0%9F%9B%A3Roadmap/IMPROVEMENTS.md)).

## Delivered from the 2026-10-30 audit
- **Owner-held (owner decision 2026-10-31): rotate the Wi-Fi PSK** that was in the monorepo history before PLAN-136.02. Steps: change the PSK on the bench router, then put it in each board's gitignored `include/secrets.h` (`WIFI_PASSWORD`) and reflash.
- **Owner-held (owner decision 2026-10-31): first flash on a real board.** Firmware 0.3.0 builds (`pio run`) and its 21 native tests pass. To exercise it: fill `include/secrets.h` (Wi-Fi, `API_TOKEN`, `MQTT_*` with user `apkaudio-esp32` and `APK_MQTT_ESP32_PASSWORD` from `~/.apk.secrets.env`), run `pio run -t upload`, watch `mosquitto_sub -v -t 'APK.audio/System/BareMetal/ESP32/#'`, check that a token-less POST gets 401, and pull Wi-Fi to see the Last Will `offline` and the `Gui/Panels/ESP32-<node>` panel cleared.
- **Bus handoffs landed** (2026-10-31): contracts `bareMetalEsp32Heartbeat` + `Esp32HeartbeatSchema` and the `absent`/`last_will` qualities (root 16a7ec2fa); broker identity `apkaudio-esp32` with `pattern write APK.audio/System/BareMetal/ESP32/%c/#` (DATABUS.Broker.MQTT 55dd924), minted into the envelope as `APK_MQTT_ESP32_PASSWORD` and live on the bench broker; DATA.ESP32 marks the nine modules `phase: live` with `implemented_by` this repo (esp32-v0.3.1, reader fix esp32-v0.3.2); NODE.BareMetal presents `Gui/Panels/ESP32-<node>` from the live manifests while the heartbeat says online (080a497).

Each item is one finding in [🔍Audits/ARCHITECTURE-AUDIT.md](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md). Everything below is compiled for the board and tested on the host by `./check.sh` (PlatformIO 6.2.0 in a user-space venv), exit 0 on 2026-10-31. Nothing was flashed: no board is attached to this bench.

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
- **It builds without a board attached (found while compiling)** — `pre_upload_erase.py` ran its port check at script load, so `pio run` (a build, no upload) failed with "no upload port". It is now a pre-action on the `upload` target and asks PlatformIO's own `AutodetectUploadPort()` when no port was named. Verified: `pio run` succeeds with no board; the upload path is unexercised here.
- **A compile gate (finding 9)** — PlatformIO installed in user space; `pio run` compiles cleanly (output above).
- **Firmware version (finding 14)** — `FW_VERSION` (`lib/beskar_core/src/firmware_version.h`, `0.2.0`), in the boot log, in `/sensors` as `fw`, and on the page.
- **Host unit tests (finding 9)** — the duty clamp, the enable latch and the `/sensors` formatter moved into `lib/beskar_core` (no Arduino dependency); `[env:native]` + `test/test_core` (Unity, 10 cases); `pio test -e native` is step 3 of `check.sh`.
- **Chart.js offline (finding 13)** — 3.9.1 embedded gzipped in PROGMEM (`include/chartjs_gz.h`) and served at `/chart.min.js`; the page no longer loads jsDelivr. sha256 `fbc45926…e710` agreed by the npm tarball (matching the registry's sha512 integrity), the jsDelivr file and jsDelivr's published hash; `tools/embed_chartjs.py` refuses any other bytes and `--check` re-verifies offline.
- **`/sensors` versioned and complete (finding 14)** — `"v":1` and `"fw"` lead the document; the 24 V supply readings it already collected (`power24vVoltage`, `power24vCurrent`) are sent and shown on the page; a NaN reading is `null` (it used to be a bare `nan`, which made the whole document invalid JSON); the page shows `—` for it. `check_sensors_contract.py` reads the formatter and requires `v`.
- **Owner decision: motor control authenticated (finding 12)** — every state-changing route (`/bldc`, `/l298_m1`, `/l298_m2`, `/set_param`, `/action`, `/emergency_stop`, `/calibrate_imu`) is `POST`, checked by `authorised()`: `405` for a `GET`, `401` unless `X-Api-Token` equals `API_TOKEN` from `secrets.h` (`api_token_ok()`, `lib/beskar_core/src/api_token.h`; empty or the example's `change-me` refuses everything). Reads stay `GET` with no token: `/`, `/sensors`, `/chart.min.js`. The page has a token field kept in `localStorage` and sends the header on every control; a 401 shows on the page. The page's API help lists `POST` routes and a `curl` example instead of GET links. Unit tests: `test/test_bus` (2 token cases). FW 0.3.0.
- **Owner decision: on the bus, telemetry only (finding 11)** — `src/bus.cpp` (PubSubClient 2.8): retained `BareMetalTelemetry` tables at the nine DATA.ESP32 module topics under `APK.audio/System/BareMetal/ESP32/<MAC>/`, the heartbeat table `status: online` with a retained `status: offline` Last Will (quality `last_will`), republished every 5 s once SNTP has set the clock; broker, credentials and NTP server in `secrets.h`; nothing subscribed. Topics, node id, rows and ISO time in `lib/beskar_core`, unit-tested; the rows validate against the contracts' schema; `tools/check_bus_topics.py` keeps the module list honest against DATA.ESP32. Not exercised against a live broker: no board is attached.
- **Owner-acknowledged: the Wi-Fi PSK rotation (finding 1)** — the owner will rotate it; `secrets.h.example` says so.
- **Documentation** — README, PRINCIPLES, ARCHITECTURE, this page, the audit and the improvements list, written 2026-10-31.

## Delivered 2026-11-12

From this repository's own commits (the commit message is the record):

- The control page moves out of webpage.cpp into web/, embedded at build (ROAD-3773) (`4d49955`)

## Releases
- **Released `2.0.0`, tag `v2.0.0`** (2026-11-01, ROAD-3452, the owner's V2) — no SDK pin; every manifest says 2.0.0; GitHub release `v2.0.0`.
