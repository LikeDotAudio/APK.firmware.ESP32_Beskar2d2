# 🛣 Improvements — ESP32_Beskar2d2 (from the 2026-10-30 architecture audit)

What this repo should change to meet the standard, most valuable first. Source: [🔍Audits/ARCHITECTURE-AUDIT.md](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md).
← [Roadmap](INDEX.md)

Findings 2–14 are fixed, compiled and tested — 11 and 12 by the owner's decisions of 2026-10-31 (see [DELIVERY](../%F0%9F%8C%8DPublishing/DELIVERY.md#delivered-from-the-2026-10-30-audit)). What is left:

| # | Improvement | Category | Effort (S/M/L) | Evidence |
|---|---|---|---|---|
| 1 | **Owner-acknowledged — rotate the Wi-Fi PSK** that was committed to the monorepo's history before PLAN-136.02. The owner will do it | Boundary Integrity | S | finding 1; `include/secrets.h.example` header |
| 6 | Exercise the bus and the token on a real board and broker (flash, `mosquitto_sub -v -t 'APK.audio/System/BareMetal/ESP32/#'`, pull Wi-Fi to see the Will) | Testing & Contracts | S | DELIVERY "not exercised" |

Smaller, not yet done: CI for `./check.sh`; HTTPS or another way to keep the token off the wire; renaming the `/sensors` keys to one style as `v: 2` once a second consumer exists (finding 14).
