# h20-halo

ESP32-C3 smart water bottle. Measures water level with a VL53L0X ToF
sensor, shows fill status on a 12-LED WS2812B ring, and serves a web UI over its
own WiFi access point. No router, no internet.

![SmartBottle V2 board, ESP32 side](hardware/SmartBottle_V2/preview/pcb-3d-bottom.png)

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

## Layout

```
firmware/             ESP32-C3 WiFi sketch and LittleFS web assets
hardware/             KiCad schematics and PCBs (V2 and V1), plus preview renders
```

- Firmware details, API, battery notes: [`firmware/README.md`](firmware/README.md)
- Board design: [`hardware/README.md`](hardware/README.md)

## Hardware

![SmartBottle V2 board, connector side](hardware/SmartBottle_V2/preview/pcb-3d-top.png)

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

Mount the board in the base of the printed case, below the bottle. The PCB antenna
needs clearance from the metal bottle body.

## Calibration

Call `GET /kalibrasi` with the bottle empty and again when full, then set
`JARAK_KOSONG` and `JARAK_PENUH` in `firmware/firmware.ino` and re-upload.

## License

Firmware: MIT. Web assets follow their Expo project licenses.
