# H20 Halo

A water bottle that knows how full it is. An ESP32-C3 measures the water with a
VL53L0X distance sensor, shows the level on 12 LEDs, and serves its own app over
WiFi. No router, no internet.

![Assembly: bottle, board, battery and lid go into the printed case, then the LEDs light up](cad/preview/assembly.webp)

| Folder | What is in it |
|---|---|
| [`firmware/`](firmware/README.md) | ESP32-C3 sketch, web app files, API and battery notes |
| [`hardware/`](hardware/README.md) | V2 board pictures, V1 KiCad schematic and PCB |
| [`cad/`](cad/README.md) | Case and lid for 3D printing, exploded view, dimensions |

## How it works

The sensor looks down into the bottle and reports distance. Distance maps
linearly to volume between the empty and full calibration points. The LED ring
turns red below 50 percent, orange from 50 to 99, and green at full. A Find
Bottle button on the web UI runs a rainbow sweep for 3 seconds and beeps the
buzzer six times.

The web app is an Expo static export, gzipped and served straight from flash
through LittleFS.

## App

| Home | Analysis | Streak | Settings |
|:---:|:---:|:---:|:---:|
| <img src="docs/screenshots/01-home.jpg" width="200"> | <img src="docs/screenshots/03-analysis-profile.jpg" width="200"> | <img src="docs/screenshots/05-streak.jpg" width="200"> | <img src="docs/screenshots/07-settings-device.jpg" width="200"> |
| Daily intake and live bottle volume | Daily water target from body profile | Weekly streak and badges | Reminders, device IP, Find My Bottle |
| <img src="docs/screenshots/02-home-intake.jpg" width="200"> | <img src="docs/screenshots/04-analysis-result.jpg" width="200"> | <img src="docs/screenshots/06-streak-badges.jpg" width="200"> | <img src="docs/screenshots/08-settings-connection.jpg" width="200"> |

## Quick start

1. Connect to WiFi `SmartBottle`, password `botolpintar`.
2. Open `http://192.168.4.1/` (HTTP, not HTTPS).
3. Open `/setting`, enter `192.168.4.1` as the device IP, save.

## Case

![Exploded view of the bottle with numbered parts](cad/preview/exploded.png)

The steel bottle slides into a printed case. The board and battery sit in the
base, behind a screw lid. The part list, assembly steps and STL files are in
[`cad/`](cad/README.md).

## Hardware

| ESP32 side | Connector side |
|:---:|:---:|
| ![V2 board, ESP32 side](hardware/SmartBottle_V2/preview/pcb-3d-bottom.png) | ![V2 board, connector side](hardware/SmartBottle_V2/preview/pcb-3d-top.png) |

V2 is one round, single-layer board with a bottle-cap edge. The ESP32-C3 and
charger modules of V1 are now parts soldered straight onto it.

| Part | Role |
|---|---|
| ESP32-C3-WROOM-02 | MCU with WiFi soft AP |
| VL53L0X | Time-of-flight distance sensor |
| WS2812B ring, 12 LEDs | Fill status and find-me animation |
| Active buzzer | Audible find-me cue |
| TP4056, DW01A, FS8205 | LiPo charging and protection |
| MT3608, AMS1117-3.3 | 5 V and 3.3 V rails |

V2 has passed ERC and DRC but has not been built yet. It keeps the pins of V1, so
the firmware is the same. V1, with the ESP32-C3 SuperMini and TP4056 modules, is
still in [`hardware/SmartBottle`](hardware/SmartBottle).

The board goes in the base of the case, below the bottle, because the antenna needs
clearance from the metal.

## Calibration

Call `GET /kalibrasi` with the bottle empty and again when full, then set
`JARAK_KOSONG` and `JARAK_PENUH` in `firmware/firmware.ino` and re-upload.

## License

Firmware: MIT. Web assets follow their Expo project licenses.
