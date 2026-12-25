# Beskar2D2 body controller manual

This manual uses ASD-STE100 Simplified Technical English.

## Purpose

This firmware runs the body controller of the Beskar2D2 astromech droid. It runs on one ESP32 board (`wemos_d1_mini32`). It reads the sensors, shows values on a small OLED display, drives three motors, and serves a control page on port 80. It can also send telemetry to the APK.audio message bus.

## Before you start

WARNING: The droid can move when you press a control. Put it on a stand so that the wheels do not touch the floor.

WARNING: You cannot stop the motors from the page without the token. Keep a power switch within reach.

CAUTION: Each upload erases the full flash memory of the board.

- You must have PlatformIO and a USB cable.
- You must have the name and the password of a Wi-Fi network.

## Install

1. Copy `include/secrets.h.example` to `include/secrets.h`.
2. Write the Wi-Fi name and password in `include/secrets.h`.
3. Write a secret value in `API_TOKEN`. Do not keep `change-me`.
4. Set `MQTT_HOST` to your broker, or to `""` to keep the bus off.
5. Run `pio run -t upload`.
6. Run `pio device monitor` and read the MAC address and the IP address.

## Control page

1. Open `http://<IP address of the board>/` in a browser.
2. Type the token in the **API token** field. The browser keeps it.
3. Read the sensor values and the charts.
4. Use the motor buttons and sliders.
5. Press **EMERGENCY STOP** to stop all motors.

This picture shows the top of the page. It comes from the files in `web/`, with no board attached. The numbers are the starting text of the page, and the charts are empty.

![The control page with the emergency stop button, token field, sensor values, and charts](../%F0%9F%93%B8Shots/control-page.png)

*The page `web/index.html`, served on a local computer with the embedded Chart.js. The computer had no connected board.*

## Stop without the page

1. Remove the power from the motors.

## Check the source

1. Run `./check.sh`.
2. Read the result. It runs the contract checks, the host tests, and the board build.

## Troubleshooting

| Problem | Cause | Action |
|---|---|---|
| The page gives `401`. | The token is wrong, missing, or `change-me`. | Set the same token in the board and in the page. |
| `POST /action?command=emergency_stop` gives `401`. | The firmware checks the proof two times and the nonce is used up. | Use `POST /emergency_stop`. |
| `POST /action?command=calibrate_imu` gives `401`. | Same cause. | Use `POST /calibrate_imu`. |
| The page does not open. | The board has no Wi-Fi. | Read the serial log. The board tries again in the background. |
| Proximity values change at random. | The firmware sends test values. It does not read the sensors. | Do not use them for decisions. |
| The build stops at `MQTT_HOST`. | `secrets.h` is old. | Copy the bus section from the example. |
| A value shows `null` or `absent`. | The sensor did not answer at start. | Check the wiring and the multiplexer channel. |

## Limits

- The two proximity sensors give random test numbers (`src/sensors/sensor_proximity.cpp`).
- The speed (RPM) calculation assumes 90 Hall changes for one turn.
- The bus labels gyro values `rad/s`, but the firmware gives degrees for each second.
- The traffic is plain HTTP. Persons on the network path can read it.
