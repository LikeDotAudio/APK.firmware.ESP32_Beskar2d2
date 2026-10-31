# 🛣 Improvements — ESP32_Beskar2d2 (from the 2026-10-30 architecture audit)

What this repo should change to meet the standard, most valuable first. Source: [🔍Audits/ARCHITECTURE-AUDIT.md](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md).
← [Roadmap](INDEX.md)

Findings 2–10, 13 and 14 are fixed, compiled and tested (see [DELIVERY](../%F0%9F%8C%8DPublishing/DELIVERY.md#delivered-from-the-2026-10-30-audit)). What is left waits on the owner:

| # | Improvement | Category | Effort (S/M/L) | Evidence |
|---|---|---|---|---|
| 1 | **Owner decision — authenticate the motor API.** A token from `secrets.h` checked on every state-changing route, and `POST` for them; or move control to the bus (item 3). It changes how the page is used | Boundary Integrity | M | finding 12; `setup_web_server()` in `src/webpage.cpp` |
| 2 | **Owner — rotate the Wi-Fi PSK** that was committed to the monorepo's history before PLAN-136.02 | Boundary Integrity | S | finding 1; `include/secrets.h.example` header |
| 3 | **Owner decision — join the bus.** MQTT status/telemetry retained under the taxonomy's `APK.audio/System/BareMetal/ESP32/<node>/…`, identity = MAC, a panel at `Gui/Panels/<device>`, a contracts entry. Needs a roadmap card in the monorepo's `roadmap.htm` | Coupling & Cohesion | L | finding 11 |

Smaller, no owner needed, not yet done: CI for `./check.sh` (none exists in the ecosystem for firmware), and renaming the `/sensors` keys to one style as `v: 2` once a second consumer exists (finding 14).
