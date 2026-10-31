# Principles — ESP32_Beskar2d2

The principles this firmware keeps, each pointed at the code that keeps it. The ecosystem rules are the APK.audio monorepo's Bare Metal golden rules and Doctrine (`Documentation/🏛Philosophy/` at the monorepo root); this page cites them and does not copy them.

← [Philosophy](INDEX.md)

## Kept

1. **A missing board degrades the loop; it never hangs it.** Every I2C peripheral is a pointer created in `setup()` and left `nullptr` when its probe fails, with an `is_*_initialized` flag the loop checks. — `src/main.cpp` (the globals and `setup()`), `src/common.h` (the `extern` flags).
2. **The network is optional too.** `setup()` waits at most `WIFI_CONNECT_TIMEOUT_MS` for Wi-Fi and then runs the loop regardless, so sensors, OLED and the motor state machine never depend on a router being in range. — `setup_web_server()` in `src/webpage.cpp`; `WIFI_CONNECT_TIMEOUT_MS` in `src/common.h`. (Until 2026-10-31 it waited for ever.)
3. **Secrets reach the binary, never the repository.** `WiFi.begin()` needs the plain-text PSK, so it is compiled in from a gitignored `include/secrets.h`; `include/secrets.h.example` is the template and carries only the names. — `src/webpage.cpp:17`, `.gitignore`.
4. **No tracked file is edited per machine.** No upload port in `platformio.ini`; PlatformIO auto-detects it, `PLATFORMIO_UPLOAD_PORT` overrides it for one run, and `pre_upload_erase.py` reads the port PlatformIO resolved (`$UPLOAD_PORT`). — `platformio.ini` comment block, `pre_upload_erase.py`.
5. **A flash is all or nothing.** Every upload erases the whole flash first, so a partition-table change can never leave a half-old image that will not boot. — `extra_scripts = pre:pre_upload_erase.py`, `partitions.csv`.
6. **One rule in one place.** The 0–255 PWM duty range is enforced in the three motor drivers themselves, so every caller — the page, `/bldc`, `/l298_m*`, `/set_param` — gets the same limit. — `clamp_duty()` (`lib/beskar_core/src/motor_logic.h`), called by `src/drivers/driver_bldc_motor.cpp` and `src/drivers/driver_l298_hbridge.cpp`.
7. **Identity is the MAC, never the IP** (house rule). The serial log names the board by `WiFi.macAddress()`; the IP is printed as where to reach it today. — `setup_web_server()`.
8. **One copy.** This repository is the only copy of the firmware; the Beskar2d2 site points at it and keeps none. — `REMOTE.Beskar2d2.com/Software/README.md` (in that repository).
9. **The page and its API are checked against each other.** `/sensors` is spelled in one place, `format_sensors_json()` (`lib/beskar_core/src/sensors_json.cpp`), carries its shape version `v` and the firmware's `fw`, and writes a NaN reading as `null` so the document is always JSON; `tools/check_sensors_contract.py` fails when the page reads a key it does not emit, and `test/test_core` checks the document itself. — `check.sh`.
10. **Logic without pins is tested without a board.** The duty clamp, the enable latch and the JSON formatter live in `lib/beskar_core` with no Arduino dependency, so `pio test -e native` runs them on the host. — `lib/beskar_core/src/motor_logic.h`, `test/test_core/test_main.cpp`.
11. **Nothing fetched at run time, nothing embedded unverified.** The page's Chart.js is served from flash; `tools/embed_chartjs.py` refuses bytes whose sha256 is not the pinned one, and `--check` re-verifies the committed header offline. — `include/chartjs_gz.h`, `handleChartJs()` in `src/webpage.cpp`.

## Where the code falls short

- **Not on the bus.** The APK.audio integration fabric is MQTT, and devices present their panel retained at `Gui/Panels/<device>`; this board speaks HTTP only. See [ARCHITECTURE-AUDIT](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md) and [IMPROVEMENTS](../%F0%9F%9B%A3Roadmap/IMPROVEMENTS.md).
- **No authentication on a motor API.** State-changing requests are plain `GET`s anyone on the network can send.
- **No CI.** `./check.sh` is the gate and the operator runs it.
