# h20-halo Firmware

ESP32-C3 SuperMini sketch. Reads water level from a VL53L0X ToF sensor, drives a
12-LED WS2812B ring, and serves a static Expo web app from LittleFS over a local
WiFi AP, no router needed.

Board: **ESP32-C3 SuperMini**, Core: **esp32 3.3.8**, IDE: **Arduino 2.3.8**
LittleFS upload: [arduino-littlefs-upload](https://github.com/earlephilhower/arduino-littlefs-upload) v1.6.3

---

## How It Works

Water level is read with a 7-sample median filter on VL53L0X single-shot mode.
Distance maps linearly from `JARAK_KOSONG 272 mm` (empty) to `JARAK_PENUH 70 mm`
(full) into a volume of 0 to 700 mL.

The ring shows one solid color for the whole fill band:

| Fill | Color |
|---|---|
| below 50% | red |
| 50% to 99% | orange |
| 100% | green |

The same percentage drives the status text: above 60 is `Optimal`, above 20 is
`Perlu Minum`, otherwise `Dehidrasi`.

The ring also reports connection state when the app is not polling:

- no client connected: a purple segment chases around the ring
- client just connected: full green flash for 1.5 seconds
- connected and idle: ring holds the last fill color

Find-bottle mode runs a rainbow sweep for 3 seconds and fires 6 non-blocking
buzzer beeps.

The web app (Expo static export, gzipped) is served directly from flash via
LittleFS. File transfer uses a manual 1 KB chunked loop to avoid sustained TX
bursts on battery.

## Hardware

| Component | Pin | Notes |
|---|---|---|
| VL53L0X SDA | GPIO 8 | `Wire.begin(8, 9)` |
| VL53L0X SCL | GPIO 9 | |
| WS2812B ring (12 LEDs) | GPIO 4 | |
| Active buzzer | GPIO 2 | |
| Power | 5V 1 to 2 A | Use a short, thick cable. Thin laptop USB cables can brownout under WiFi TX plus LED peaks |

Do not mount the board inside a metal bottle. The PCB antenna needs clearance.
Use the base of the printed case, below the bottle, or a board with an external antenna.

## Repo Layout

```
firmware/
  firmware.ino        # main sketch
  data/               # LittleFS image, 36 gzipped files, ~525 KB
    index.html.gz
    _expo/static/js/web/entry-*.js.gz   # 422 KB bundle
    analisis/setting/streak/modal.html.gz
    assets/
  README.md
```

Arduino requires the sketch folder name to match the `.ino` filename, hence
`firmware/firmware.ino`.

## Requirements

- Arduino IDE 2.2.1 or later (tested on 2.3.8)
- ESP32 Arduino core 3.3.8 (Boards Manager -> esp32 by Espressif)
- Libraries: `VL53L0X` (Pololu), `Adafruit NeoPixel`
- LittleFS plugin: `arduino-littlefs-upload-1.6.3.vsix`

## Setup

### LittleFS Plugin

1. Download `arduino-littlefs-upload-1.6.3.vsix` from [Releases](https://github.com/earlephilhower/arduino-littlefs-upload/releases).
2. Place the `.vsix` file (do not extract) in `C:\Users\<username>\.arduinoIDE\plugins\`.
3. Restart Arduino IDE. Verify `Ctrl+Shift+P` shows `Upload LittleFS to Pico/ESP8266/ESP32`.

### Build Web Assets

```powershell
# inside the Expo project
npx expo export --platform web

# gzip all output files (PowerShell)
Get-ChildItem dist -Recurse -File | ForEach-Object {
  $gz = $_.FullName + ".gz"
  [IO.Compression.GzipStream]::new(
    [IO.File]::Create($gz),
    [IO.Compression.CompressionMode]::Compress
  ).Write([IO.File]::ReadAllBytes($_.FullName), 0, $_.Length)
}
# then copy dist/* to firmware/data/
```

This repo already ships a ready-to-upload `data/` directory. Redo this step
whenever the web app changes.

### Board Settings

| Setting | Value |
|---|---|
| Board | ESP32C3 Dev Module |
| Partition Scheme | Default 4MB with spiffs (1.2MB APP / 1.5MB SPIFFS) |
| USB CDC On Boot | Enabled |
| Upload Speed | 921600 |

## Flashing

```
1. Open firmware/firmware.ino in Arduino IDE
2. Select the ESP32-C3 COM port
3. Sketch -> Verify  (required once to populate board details)
4. Close Serial Monitor
5. Ctrl+Shift+P -> Upload LittleFS to Pico/ESP8266/ESP32
6. Upload the sketch normally
```

`data/` must exist before running the LittleFS upload or the plugin errors with
`No data folder found`.

## Usage

Power on. Serial output at 115200 baud:

```
LittleFS siap. Isi root:
 - /index.html.gz (8465)
 - /_expo ...
softAP status: OK
IP  : 192.168.4.1
Sensor OK!
Server started di http://192.168.4.1
```

1. Connect a phone or laptop to WiFi `SmartBottle`, password `botolpintar`. Turn
   off mobile data when prompted.
2. Open `http://192.168.4.1/` in an incognito tab (HTTP only).
3. Go to `http://192.168.4.1/setting`, enter `192.168.4.1` as the ESP32 IP, save.
4. The main page shows volume, percentage, and status. Find Bottle triggers the
   rainbow animation and buzzer.

## API

| Method | Path | Response |
|---|---|---|
| GET | `/` | `index.html.gz` (SPA entry) |
| GET | `/_expo/static/js/web/entry-*.js` | JS bundle, gzipped |
| GET | `/manifest.json` | PWA manifest, gzipped |
| GET | `/data` | `{"volume":420,"persen":60,"jarak":210,"status":"Perlu Minum"}` |
| GET | `/buzzer` | `{"status":"ok"}`, triggers find-bottle |
| GET | `/kalibrasi` | `{"jarak_mm":272,"info":"..."}`, raw distance for calibration |
| GET | `/list` | LittleFS root listing (debug) |

Unknown paths fall back to `index.html.gz` so Expo client-side routes
(`/analisis`, `/setting`) keep working.

## Key Config

```cpp
#define PIN_LED_RING  4
#define PIN_BUZZER    2
#define JARAK_KOSONG  272   // distance at empty bottle, measure with GET /kalibrasi
#define JARAK_PENUH   70    // distance at full bottle
#define KAPASITAS_ML  700
#define LED_BRIGHTNESS 100  // ~1/3 current, keeps a small cell alive under load

WiFi.setTxPower(WIFI_POWER_8_5dBm); // 8.5 dBm, lower burst current on battery
WiFi.softAP(ap_ssid, ap_password, 1, 0, 4); // channel 1, max 4 clients
dnsServer.start(53, "*", IPAddress(192,168,4,1)); // wildcard DNS for captive portal
Wire.begin(8, 9);
```

## Battery

Power path: LiPo -> TP4056 B/B- -> OUT/OUT- -> ESP32 5V pin.

The ESP32-C3 LDO needs at least about 4.5V on the 5V pin to hold 3.3V under load.
A small LiPo pouch (3.7 to 4.2V) can sag below that during WiFi TX bursts.
Symptom: the SSID is visible, but pages fail to load on battery while USB works.

Mitigations already in firmware: CPU at 80 MHz, LED brightness capped at 100,
single-shot VL53L0X reads, 1 KB chunked file transfer.

If pages still fail on battery:

- Verify the LiPo is fully charged (4.2V)
- Add a 470 to 1000 uF bulk capacitor across ESP32 5V and GND
- Use short, low-resistance wires through the whole power path
- Switch to a larger cell (18650) or add a 3.7V to 5V 2A boost converter

Calibration: call `GET /kalibrasi` with the bottle empty and full, then update
`JARAK_KOSONG` and `JARAK_PENUH` and re-upload the sketch.

## Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| iPhone drops AP immediately | iOS captive detection needs DNS from DHCP | Already fixed: explicit DHCP range, DNS set to gateway, wildcard DNSServer. Forget network, rejoin, tap "Use Without Internet" |
| Black screen, `ERR_CONTENT_DECODING_FAILED` | Duplicate `Content-Encoding: gzip` header | Do not call `sendHeader("Content-Encoding","gzip")` before `streamFile()`. Fixed in current sketch via manual WiFiClient transfer |
| Site unreachable but SSID visible | `server.begin()` blocked by `while(1)` after sensor failure | Fixed: `sensorOK` flag, server always starts, reports `jarak:-1` when the sensor is absent |
| AP appears and disappears | WiFi modem sleep or TX overdrive | `WiFi.setSleep(false)`, TX at 8.5 dBm, 5V 2A supply with short cable |
| Pages fail on battery, USB fine | LiPo voltage sag under WiFi TX load | See Battery section above |
| `Board details not available` | Sketch never verified | Run Sketch -> Verify once before LittleFS upload |
| `Could not open <port>` | Serial Monitor is open | Close Serial Monitor before uploading |
| Black screen, `/list` and `/data` work | IP not set in app | Open `/setting`, enter `192.168.4.1`, save |
| `No data folder` | Wrong directory name | Must be `<sketch>/data`, not `<sketch>_data` |

## License

Sketch: MIT. Web assets follow their respective Expo project licenses.
