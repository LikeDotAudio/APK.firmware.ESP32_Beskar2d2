# 🛣 Improvements — ESP32_Beskar2d2 (from the 2026-10-30 architecture audit)

What this repo should change to meet the standard, most valuable first. Source: [🔍Audits/ARCHITECTURE-AUDIT.md](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md).
← [Roadmap](INDEX.md)

Findings 2–10 are fixed (see [DELIVERY](../%F0%9F%8C%8DPublishing/DELIVERY.md#delivered-from-the-2026-10-30-audit)). What is left:

| # | Improvement | Category | Effort (S/M/L) | Evidence |
|---|---|---|---|---|
| 1 | Compile it: install PlatformIO on the bench (`pipx install platformio`) and run `./check.sh` once, so the 2026-10-31 edits are built, not only syntax-checked | Testing & Contracts | S | finding 9; `check.sh` |
| 2 | Authenticate the motor API — a token from `secrets.h` checked on every state-changing route, and `POST` for them; or move control to the bus (item 4). Owner decision: it changes how the page is used | Boundary Integrity | M | finding 12; `setup_web_server()` in `src/webpage.cpp` |
| 3 | Rotate the Wi-Fi PSK that was committed to the monorepo's history before PLAN-136.02 | Boundary Integrity | S (owner) | finding 1; `include/secrets.h.example` header |
| 4 | Join the bus: MQTT status/telemetry retained under the taxonomy's `APK.audio/System/BareMetal/ESP32/<node>/…`, identity = MAC, a panel at `Gui/Panels/<device>`, a contracts entry. Needs a roadmap card in the monorepo's `roadmap.htm` | Coupling & Cohesion | L | finding 11 |
| 5 | Version it: a `FIRMWARE_VERSION` in `/sensors` (or `/version`) and the boot log, tags on `main` | Change management | S | finding 14 |
| 6 | Unit suites: a `[env:native]` and `test/` suites for the pure logic (RPM from Hall edges, the clamp, the JSON shape) | Testing & Contracts | M | finding 9; `test/README` |
| 7 | Serve Chart.js from SPIFFS so the page works off-line | Boundary Integrity | M | finding 13; `src/webpage.cpp:149`, `partitions.csv` |
| 8 | Emit or drop `power24vVoltage/Current`, and name `/sensors` keys in one style before anything but the page consumes it | Boundary Integrity | S | finding 14; `src/action_data_collation.cpp:89` |
