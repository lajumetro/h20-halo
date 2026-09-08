# SmartBottle Standalone — ESP32-C3 SuperMini + VL53L0X + WS2812B

Standalone smart bottle: measures water level with a VL53L0X, shows status on a 12x WS2812B LED ring + buzzer, and serves a React (Expo) web app straight from the ESP32-C3 flash via LittleFS — no internet needed. The ESP32 acts as the `SmartBottle` Access Point → open `http://192.168.4.1/`.

> Board: **ESP32-C3 SuperMini** · Core **esp32 3.3.8** · Arduino IDE **2.3.8** · LittleFS via the [arduino-littlefs-upload](https://github.com/earlephilhower/arduino-littlefs-upload) plugin v1.6.3

---

## Features

- **Volume sensing** — 7-sample median filter on VL53L0X → `hitungVolume()` maps `JARAK_KOSONG 295mm` – `JARAK_PENUH 118mm` → `KAPASITAS_ML 700`
- **12-LED ring** — green >60% / orange >20% / red ≤20%, rainbow + breathing animation in find-bottle mode
- **Buzzer** — 6 non-blocking 250ms beeps
- **Web app** — gzipped Expo static export served from LittleFS. Endpoints `/data`, `/buzzer`, `/kalibrasi`, `/list`
- **Stable AP** — `WiFi.setSleep(false)`, `13 dBm` TX power, fixed channel 1, `softAPConfig(192.168.4.1)`
- **Sensor fail-safe** — `sensorOK` flag; if VL53L0X init fails the web server keeps running (reports `jarak:-1`) instead of hanging in `while(1)`

## Hardware

| Component | ESP32-C3 Pin | Notes |
|---|---|---|
| VL53L0X SDA | GPIO 8 | `Wire.begin(8, 9)` |
| VL53L0X SCL | GPIO 9 |  |
| WS2812B ring (12 LEDs) | GPIO 4 | `PIN_LED_RING 4` |
| Active buzzer | GPIO 2 | `PIN_BUZZER 2` |
| Power | 5V 1–2A charger, short cable | Thin laptop USB cables often brown out when LEDs + WiFi TX peak together |

> ESP32-C3 is 2.4 GHz only. Never mount the board inside a metal bottle (Faraday cage) — put it in the plastic top cap or use a board with an external antenna.

## Repo Layout

```
firmware/
├── firmware.ino   # main sketch (351 lines)
├── data/          # LittleFS filesystem — 36 files, ~525 KB
│   ├── index.html.gz             # SPA entry
│   ├── _expo/static/js/web/entry-*.js.gz  # 422 KB bundle (1.7 MB uncompressed)
│   ├── analisis/setting/streak/modal.html.gz
│   └── assets/ ...               # expo-router icons
└── README.md
```

> Arduino requires the sketch folder name to match the `.ino` file, hence `firmware/firmware.ino`.

## Requirements

- Arduino IDE 2.2.1+ (tested on 2.3.8)
- ESP32 Arduino core **3.3.8** (Boards Manager → esp32 by Espressif)
- Libraries: `VL53L0X` (Pololu), `Adafruit NeoPixel`
- LittleFS plugin: `arduino-littlefs-upload-1.6.3.vsix`

## Installation

### 1. LittleFS plugin (one time)

1. Download `arduino-littlefs-upload-1.6.3.vsix` from [Releases](https://github.com/earlephilhower/arduino-littlefs-upload/releases).
2. Create `C:\Users\<username>\.arduinoIDE\plugins\` and copy the `.vsix` there (do not extract).
3. Restart the IDE. Check `Ctrl+Shift+P` → `Upload LittleFS to Pico/ESP8266/ESP32` and `Build LittleFS image…` appear.

### 2. Build web → LittleFS `data/`

```powershell
# inside the Expo project
npx expo export --platform web   # static output in dist/
# gzip every file (Windows PowerShell)
Get-ChildItem dist -Recurse -File | ForEach-Object {
  $gz = $_.FullName + ".gz"
  [IO.Compression.GzipStream]::new(
    [IO.File]::Create($gz),
    [IO.Compression.CompressionMode]::Compress
  ).Write([IO.File]::ReadAllBytes($_.FullName),0,$_.Length)
}
# copy dist/* → firmware/data/
```

> This repo already ships a ready-to-upload `data/` (36 files). Repeat the steps above whenever the web app changes.

### 3. Board settings in the IDE

- Board: **ESP32C3 Dev Module**
- Partition Scheme: **Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)** — the plugin parses `partitions.csv` for the FS address
- USB CDC On Boot: **Enabled**
- Upload Speed: **921600** (drop to 115200 if uploads fail)

## Upload

```text
1. Open firmware/firmware.ino
2. Select the ESP32-C3 COM port
3. Sketch → Verify (required once so boardDetails gets populated)
4. Close Serial Monitor
5. Ctrl+Shift+P → Upload LittleFS to Pico/ESP8266/ESP32
   → wait for: Building LittleFS … esptool --chip esp32c3 … write_flash <fsStart> … Completed upload
6. Upload the sketch as usual (Upload button)
```

> `data/` must exist or the plugin errors with `No data folder found at …/data`.

## Usage

1. Power on → Serial 115200 should print:
   ```
   LittleFS siap. Isi root:
    - /index.html.gz (8465)
    - /_expo …
   TX Power: 13 dBm
   softAP status: OK
   IP  : 192.168.4.1
   Sensor OK!  (or VL53L0X GAGAL! but continues)
   Server started di http://192.168.4.1
   ```
2. Connect phone/laptop to WiFi **SmartBottle**, password `botolpintar` → **turn off mobile data** → tap *Stay connected* if a “no internet” warning appears.
3. Open an **incognito** tab → `http://192.168.4.1/` (must be `http`, not `https`).
4. Open `http://192.168.4.1/setting` → enter **ESP32 IP** = `192.168.4.1` → Save (stored in localStorage; without it fetches are skipped: `if(!q) return`).
5. Back at `/` → volume/percent/status show up. The *Find Bottle* button calls `GET /buzzer` → rainbow ring + 3s buzzer.

## API

| Method | Path | Description | Example response |
|---|---|---|---|
| GET | `/` | SPA (serves `index.html.gz`) | `text/html` + `Content-Encoding: gzip` |
| GET | `/_expo/static/js/web/entry-*.js` | JS bundle | `application/javascript` gzipped |
| GET | `/manifest.json` | PWA manifest | `application/json` gzipped |
| GET | `/data` | volume & status | `{"volume":420,"persen":60,"jarak":210,"status":"Perlu Minum"}` |
| GET | `/buzzer` | trigger find-bottle | `{"status":"ok"}` |
| GET | `/kalibrasi` | raw distance | `{"jarak_mm":295,"info":"Ukur BOTOL KOSONG …"}` |
| GET | `/list` | debug: LittleFS root listing | `[{"name":"/index.html.gz","size":8465},…]` |

> SPA fallback: requests with no matching file serve `index.html.gz` (keeps Expo routes `/analisis`, `/setting` working). `_expo/` assets are served by `serveGzipFile()` before the fallback.

## Key Sketch Config

```cpp
#define PIN_LED_RING  4
#define PIN_BUZZER    2
#define JARAK_KOSONG  295   // calibrate: measure empty bottle → see /kalibrasi
#define JARAK_PENUH   118   // calibrate: measure full bottle
#define KAPASITAS_ML  700

WiFi.setSleep(false);
WiFi.setTxPower(WIFI_POWER_13dBm);  // SuperMini: 13 dBm is cleaner than 21 dBm max
WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0),
                  IPAddress(192,168,4,2), IPAddress(192,168,4,1)); // explicit DHCP range + DNS (iPhone needs DNS)
WiFi.softAP(ap_ssid, ap_password, 1, 0, 4); // channel 1, max 4 clients
dnsServer.start(53, "*", IPAddress(192,168,4,1)); // wildcard captive-portal DNS
Wire.begin(8, 9);
```

## Battery Power (TP4056 path)

Supported path: flat LiPo → TP4056 `B+/B-` → `OUT+/OUT-` → ESP 5V pin. This works for light loads, but this project peaks high (WiFi TX bursts + LEDs + sensor + buzzer). If WiFi dies on battery but works on USB:

1. **Charge the LiPo full first** (4.2V). A half-empty pouch sags below LDO headroom under TX spikes.
2. **Bulk capacitor 470–1000 µF + 100 nF ceramic** directly on ESP 5V–GND — absorbs TX bursts, the cheapest fix for "connects once then disappears".
3. **Short, thick wires** everywhere in the power path; thin long jumpers drop too much voltage at 0.5–1A peaks.
4. **Test with the TP4056 USB plugged in** (charger): if stable, the battery side is confirmed weak — replace with a bigger cell (18650) or add a 3.7V→5V 2A boost module.
5. Firmware already trimmed baseline ~300 mA → ~120 mA (`LED_BRIGHTNESS 100`, CPU 80 MHz, single-shot VL53L0X, progress-bar LEDs). If still failing, lower `LED_BRIGHTNESS` to 50.

Calibration: `GET /kalibrasi` while empty & full → update `JARAK_KOSONG` / `JARAK_PENUH` → re-upload sketch.

## Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| iPhone won't join / drops immediately, laptop fine | No DNS from DHCP + no captive portal → iOS captive-detection fails and leaves the offline AP | Fixed: explicit DHCP range + DNS = gateway, wildcard DNSServer (`*` → 192.168.4.1). On iPhone: Forget network → rejoin → tap *Use Without Internet* when prompted |
| `ERR_CONTENT_DECODING_FAILED 200` / black screen | Duplicate `Content-Encoding: gzip` header (manual + `streamFile()` auto-add in core 3.3.8) | Never `sendHeader("Content-Encoding","gzip")` before `streamFile()` — already fixed in this sketch |
| `Refused to connect` / `Site can't be reached` but SSID visible | `while(1)` after failed `sensor.init()` → `server.begin()` never reached | Fixed: `sensorOK` flag, web keeps running and reports `jarak:-1` |
| AP appears/disappears | `WiFi.setSleep(true)` / 21 dBm TX overdrive / LED power drop | `setSleep(false)`, 13 dBm TX, lower boot brightness (60/80), 5V 2A charger + short cable |
| WiFi dies on LiPo+TP4056 but works on USB | Battery sag + LDO headroom: 1S pouch (3.7–4.2V) dives under TX spikes, 3.3V rail follows | Charge full, 470–1000 µF bulk cap on 5V–GND, short thick wires, test with TP4056 USB plugged in; upgrade cell or add 3.7→5V boost if needed |
| `Board details not available` | Never verified | Verify once before LittleFS upload |
| `Could not open <port>` | Serial Monitor still open | Close Serial Monitor before uploading |
| `/setting` black too | JS never loaded (truncated transfer) or IP unset | Check `view-source:http://192.168.4.1/` ends with `entry-*.js`; check `/list` & curl `manifest.json.gz` |
| Black screen but `/list` & `/data` work | `getEsp32Ip()` empty → `if(!q) return` | Enter `192.168.4.1` on the app's Setting page |
| `No data folder` | Wrong folder name | Must be `<sketch>/data`, not `<sketch>_data` |

## License

Sketch is MIT (following Earle Philhower's LittleFS plugin license). Web assets follow their respective Expo project licenses.
