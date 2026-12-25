# ESP32_Beskar2d2 development ideas

Directions that the code and history show. Work items are only in the monorepo `roadmap.htm`; the code cites `ROAD-3534`, `ROAD-3748` and `ROAD-3773`.

- **Logic without pins.** `lib/beskar_core` holds all rules that a host test can run: duty clamp, latch, JSON, topics, authorisation.
- **The page is source files.** `web/` holds HTML, CSS and JavaScript. `tools/embed_page.py` puts them into a header, and `check.sh` fails if the header is old.
- **Telemetry and control stay apart.** The bus only reads. A bus message cannot move a motor.
- **Panels from the manifests.** The bus modules match DATA.ESP32 table topics, so a panel can bind without a lookup table.
- **Sensor code that is still a demo.** Proximity returns random values and RPM uses a fixed count. These are the clear next areas.
