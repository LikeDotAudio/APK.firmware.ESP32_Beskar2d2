# ESP32_Beskar2d2 character

## What it cares about

A droid that keeps running when parts are missing, and a control that a stranger on the network cannot use.

## Its voice

- "a missing board degrades the loop rather than hanging it" (`src/main.cpp`, header).
- "a 1970 timestamp would be a lie" (`src/bus.cpp`, header).
- "A board built with it still refuses every write: a token everybody can read in the repository is no token." (`lib/beskar_core/src/api_token.h`).
- "Identity is the MAC, never the IP (DHCP hands the IP out again)." (`src/webpage.cpp:315`).
- The serial log speaks in step labels: `SETUP:`, `BUS:`, `WEB_SERVER:`, `CALIBRATION:`.

## Odd choices and their scars

| Choice | Scar |
|---|---|
| Wi-Fi wait has a limit. | It waited for ever; a board out of range never reached `loop()` (`webpage.cpp`, comment near the connect). |
| Enable is a latch, not a pin read. | The page button could never disable the motor, and `digitalRead` of an output is not reliable (`webpage.cpp`, `motor_logic.h`). |
| Every upload erases all flash. | A partial flash across a partition change bricks the boot (`main.cpp`, header). |
| The token never crosses the wire. | Version 3.0.0 replaced a token in the request (`ROAD-3534`). |
| Test values in place of proximity. | The file says "For demo, we'll return dummy values". The bus publishes them as readings. |
| Many `MODIFIED` comments. | The file history of a long bring-up session stays in the source. |
