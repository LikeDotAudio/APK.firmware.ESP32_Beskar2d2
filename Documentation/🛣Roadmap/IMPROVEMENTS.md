# 🛣 Improvements — ESP32_Beskar2d2 (from the 2026-10-30 architecture audit)

What this repo should change to meet the standard, most valuable first. Source: [🔍Audits/ARCHITECTURE-AUDIT.md](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md).
← [Roadmap](INDEX.md)

Findings 2–14 are fixed, compiled and tested — 11 and 12 by the owner's decisions of 2026-10-31 (see [DELIVERY](../%F0%9F%8C%8DPublishing/DELIVERY.md#delivered-from-the-2026-10-30-audit)). What is left:

Keeping the token off the wire is root ROAD-3534 (APK.audio `Documentation/🛣Roadmap/roadmap.htm`). Renaming the `/sensors` keys to one style as `v: 2` waits for a second consumer (finding 14); with one reader it is not a defect. CI for `./check.sh` runs on every push since 2026-11-05 (`.github/workflows/check.yml`).
Everything else delivered — see [🌍Publishing/DELIVERY.md](../%F0%9F%8C%8DPublishing/DELIVERY.md).
