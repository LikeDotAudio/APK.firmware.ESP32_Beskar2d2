# 🔍 Architecture audit — ESP32_Beskar2d2 (2026-10-30)

Audited against the APK.audio multi-repo architecture standard: coupling, boundaries, duplication, contracts.
← [Audits](INDEX.md) · Improvements: [🛣Roadmap/IMPROVEMENTS.md](../%F0%9F%9B%A3Roadmap/IMPROVEMENTS.md)

## Bounded context
The Beskar2D2 droid's body controller: the firmware for one ESP32 (`wemos_d1_mini32`) that owns its I2C sensors, three motors and a local HTTP control page. C++ / Arduino on PlatformIO, ~2.2k lines in `src/` + `include/`, 25 tracked files before the audit. Audited 2026-10-31, the day it was split out of NODE.BareMetal; findings marked **fixed** were fixed the same day; **open (owner)** ones wait on an owner decision (see [DELIVERY](../%F0%9F%8C%8DPublishing/DELIVERY.md#delivered-from-the-2026-10-30-audit)).

## Context map
| Talks to | How (topic / endpoint / file / import) | Relationship |
|---|---|---|
| NODE.BareMetal | mounted as its submodule `FIRMWARE/ESP32_Beskar2d2`; no build, file or runtime link | Separate Ways (parent hosts the pointer only) |
| REMOTE.Beskar2d2.com | its `Software/README.md` points here; no shared file | Customer–Supplier (the site documents the droid this firmware drives) |
| Browser on the LAN | HTTP `:80` — `/`, `/chart.min.js`, `/sensors` JSON (`v: 1`), `/bldc`, `/l298_m1`, `/l298_m2`, `/set_param`, `/action`, `/emergency_stop`, `/calibrate_imu` (`src/webpage.cpp`) | Open Host Service, shape-versioned (`v`); the consumer page ships in the same firmware |
| Chart.js (npm / jsDelivr) | build time only: `tools/embed_chartjs.py` fetches 3.9.1, verifies its sha256, embeds it gzipped | Conformist (pinned, verified, vendored as generated data) |
| Adafruit / PlatformIO registry | `lib_deps` in `platformio.ini`; `espressif32@^6` | Conformist |
| APK.audio MQTT bus | none | — (not integrated; finding 11) |

## Scorecard
| Category | Score (0–3) | Finding |
|---|---|---|
| Coupling & Cohesion | 3 | No reference outside the repo after the workspace fix; nothing else builds from its files, it builds from nobody's. |
| Boundary Integrity | 2 | Vendor drivers are behind per-part modules (`src/drivers/`, `src/sensors/`, a local TCA9548A driver); `/sensors` is a versioned document from one formatter; the HTTP API is still unauthenticated `GET` (owner decision). |
| Duplication Control | 3 | One copy of the firmware; the speed range rule now lives once, in the drivers; the vendored dead U8glib header is gone. |
| Testing & Contracts | 2 | One command (`check.sh`): the page↔`/sensors` contract, the Chart.js pin, 10 host Unity tests, the board build. No CI, no on-device tests. |
| Change management | 2 | `FW_VERSION` in the boot log and `/sensors`, a shape version `v` with a bump rule; HTTP paths themselves are unversioned. Library and platform versions are pinned by caret. |
Score key: 3 meets the standard · 2 minor gaps · 1 significant gaps · 0 absent / violated.

## Findings

1. **Good — credentials stay out of git.** `src/webpage.cpp:17` includes `include/secrets.h`, gitignored at `.gitignore:8`; [`include/secrets.h.example`](../../include/secrets.h.example) carries names only. This repository's history holds no PSK (checked with `git log -p`). The PSK once committed in the *monorepo's* history (the example's header says so) must be treated as burned: rotating it is the network owner's job, outside this repo.
2. **Fixed — undeclared dependency, dead dependency.** `src/main.cpp:30` and `src/drivers/driver_oled_display.cpp:2` include `Adafruit_SSD1306.h`, but `platformio.ini` declared neither Adafruit SSD1306 nor Adafruit GFX, while it did declare `olikraus/U8glib` (included by nothing) and the repo vendored a 94 KB `include/clib/u8g.h` (included by nothing). A clean checkout built only if the library happened to be installed globally.
3. **Fixed — floating platform.** `platform = espressif32` was unpinned; the motor drivers call `ledcSetup`/`ledcAttachPin` ([`src/drivers/driver_bldc_motor.cpp`](../../src/drivers/driver_bldc_motor.cpp)), which the Arduino-ESP32 3.x core removed. Now `espressif32@^6`.
4. **Fixed — a reference outside the repository.** `ESP32.code-workspace` opened `..` and `../Dev Hello world for peripherals`, a sibling of the old monorepo location that is not in this repository.
5. **Fixed — hidden temporal coupling to the router.** `setup_web_server()` looped on `WiFi.status() != WL_CONNECTED` with no exit, so the board did not run `loop()` (sensors, OLED) until Wi-Fi was up. Now bounded by `WIFI_CONNECT_TIMEOUT_MS` ([`src/common.h`](../../src/common.h)).
6. **Fixed — one validation rule, applied in one of three places.** `handleSetParam()` range-checked 0–255; `handleBldcControl()` and `handleL298Motor{1,2}Control()` passed `toInt()` straight to `ledcWrite`. The clamp now lives in the three `set_*` drivers.
7. **Fixed — the toggle that only enabled.** `/bldc?enable=toggle` (the page's `toggleBldcEnable()`) called `enable_bldc_motor()` unconditionally. The driver now tracks the level it drives on `BLDC_STOP_PIN` and the toggle flips it.
8. **Fixed — identity was the IP.** The boot log named the board only by `WiFi.localIP()`; house rule is identity = MAC/serial. It now prints `WiFi.macAddress()` first.
9. **Fixed — no test of the one contract it has, no compile.** The page's `data.<key>` reads and the hand-built JSON were tied by nothing, and nothing compiled the firmware. Now [`tools/check_sensors_contract.py`](../../tools/check_sensors_contract.py) checks the page against the formatter, `test/test_core` (10 Unity cases, `pio test -e native`) tests the clamp, the latch and the document, and `pio run` builds the board — all from [`check.sh`](../../check.sh). Compiling also found that `pre_upload_erase.py` made every `pio run` fail without a board attached; fixed. Still open: no CI, no on-device tests.
10. **Fixed — stale header.** `src/main.cpp`'s header said `upload_port = COM5` was hardcoded (it was removed by PLAN-136.02) and named the retired `APK:Softapps` / `APK:BareMetal` paths.
11. **Open (owner) — not on the bus.** The integration fabric is MQTT and devices present panels retained at `Gui/Panels/<device>`; NODE.BareMetal's ESP32 taxonomy even names the topics (`APK.audio/System/BareMetal/ESP32/<node>/status|config|control|identify`). This board speaks HTTP to one browser. Joining needs an MQTT client, a broker address in `secrets.h`/NVS, a contracts entry and a panel template — a plan card, not an audit fix.
12. **Open (owner) — unauthenticated motor control over GET.** Every route in `setup_web_server()` changes state on a plain `GET` with no credential; anyone on the network can drive the motors (CSRF-able from any page that browser opens). A token or a bus-only control path is an owner decision (it changes how the page is used).
13. **Fixed — the page needed the internet.** Chart.js loaded from jsDelivr, so on an isolated network the charts did not render. It is now embedded gzipped in PROGMEM ([`include/chartjs_gz.h`](../../include/chartjs_gz.h), 67 540 bytes) with a pinned, three-source-verified sha256, and served at `/chart.min.js`.
14. **Fixed (mostly) — internal model on the wire, unversioned.** `/sensors` now leads with `"v":1` and `"fw"`, sends the 24 V readings it collected (`src/action_data_collation.cpp:89`) but never emitted, and writes NaN as `null` instead of an invalid bare `nan` — all from one formatter ([`lib/beskar_core/src/sensors_json.cpp`](../../lib/beskar_core/src/sensors_json.cpp)). The key names keep their mixed style (`frontProximityCm`, `hall_state_a`): renaming them is a `v: 2`, worth doing only when a second consumer appears.
15. **Good — degrade, don't hang.** Every I2C part is probed and left `nullptr` on failure with an `is_*_initialized` flag the loop honours (`src/main.cpp` `setup()`); `pre_upload_erase.py` makes every flash all-or-nothing and reads the resolved port instead of a tracked one.
