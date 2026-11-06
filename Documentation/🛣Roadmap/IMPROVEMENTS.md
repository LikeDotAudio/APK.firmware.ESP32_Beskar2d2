# 🛣 Improvements — ESP32_Beskar2d2 (from the 2026-10-30 architecture audit)

What this repo should change to meet the standard, most valuable first. Source: [🔍Audits/ARCHITECTURE-AUDIT.md](../%F0%9F%94%8DAudits/ARCHITECTURE-AUDIT.md).
← [Roadmap](INDEX.md)

Findings 2–14 are fixed, compiled and tested — 11 and 12 by the owner's decisions of 2026-10-31 (see [DELIVERY](../%F0%9F%8C%8DPublishing/DELIVERY.md#delivered-from-the-2026-10-30-audit)). What is left:

Smaller, not yet done: HTTPS or another way to keep the token off the wire; renaming the `/sensors` keys to one style as `v: 2` once a second consumer exists (finding 14). These two are root ROAD items (see APK.audio `Documentation/🛣Roadmap/roadmap.htm`). CI for `./check.sh` runs on every push since 2026-11-05 (`.github/workflows/check.yml`).
Everything else delivered — see [🌍Publishing/DELIVERY.md](../%F0%9F%8C%8DPublishing/DELIVERY.md).
