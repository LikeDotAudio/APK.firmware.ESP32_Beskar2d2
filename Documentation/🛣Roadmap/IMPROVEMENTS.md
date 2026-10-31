# 🛣 Improvements — ESP32_Beskar2d2 (from the 2026-10-30 architecture audit)

What this repo should change to meet the standard, most valuable first. Source: [🔍Audits/ARCHITECTURE-AUDIT.md](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md).
← [Roadmap](INDEX.md)

Findings 2–14 are fixed, compiled and tested — 11 and 12 by the owner's decisions of 2026-10-31 (see [DELIVERY](../%F0%9F%8C%8DPublishing/DELIVERY.md#delivered-from-the-2026-10-30-audit)). What is left:

| # | Improvement | Category | Effort (S/M/L) | Evidence |
|---|---|---|---|---|
| 1 | **Owner-acknowledged — rotate the Wi-Fi PSK** that was committed to the monorepo's history before PLAN-136.02. The owner will do it | Boundary Integrity | S | finding 1; `include/secrets.h.example` header |
| 2 | **Handoff → contracts (coordinator):** name the ESP32 node's heartbeat table. The board publishes `BareMetalTelemetry` rows at `…/ESP32/<node>/identity/heartbeat` with keys `status` (`online`/`offline`), `firmware`, `mac`, `ip`, and a retained Will `status: offline, quality: last_will`; the `bareMetal` family's payload cell is `'-'` and no schema says this table is the status/Will shape (the MonitorProbes one is a different, single-document shape). Also: `quality` gains two words in use, `absent` and `last_will` | Testing & Contracts | S | finding 11; `src/bus.cpp`, `lib/beskar_core/src/bus_topics.h` |
| 3 | **Handoff → broker ACL (coordinator):** a user for ESP32 nodes in DATABUS.Broker.MQTT (`acl.example` and the deployed ACL) with write to its own subtree only: the client id is the node id (MAC without colons), so `user apkaudio-esp32` + `pattern write APK.audio/System/BareMetal/ESP32/%c/#` fits every board. Its password is then minted into each board's `secrets.h` | Coupling & Cohesion | S | finding 11; `bus_connect()` in `src/bus.cpp` |
| 4 | **Handoff → DATA.ESP32:** mark the nine modules this board publishes `phase: "live"` with `implemented_by` this repository (and fix the stale `implements` path in `GPIO/Sensors/Voltage Current`, which still names `APK:PODS/APK:BareMetal/SRC/firmware/…`) | Change management | S | `tools/check_bus_topics.py` lists the nine |
| 5 | **Handoff → panel (coordinator):** INSTRUMENTS has no ESP32 family; the DATA.ESP32 manifests are the frames for these topics. Something must present them at `Gui/Panels/<device>` for each live node (NODE.BareMetal's `instruments::present` binding DATA.ESP32 frames, or a DATA.ESP32 template the board publishes). Not done in the firmware: embedding a copy of DATA.ESP32's frames would be a second copy of that description | Duplication Control | M | finding 11 |
| 6 | Exercise the bus and the token on a real board and broker (flash, `mosquitto_sub -v -t 'APK.audio/System/BareMetal/ESP32/#'`, pull Wi-Fi to see the Will) | Testing & Contracts | S | DELIVERY "not exercised" |

Smaller, not yet done: CI for `./check.sh`; HTTPS or another way to keep the token off the wire; renaming the `/sensors` keys to one style as `v: 2` once a second consumer exists (finding 14).
