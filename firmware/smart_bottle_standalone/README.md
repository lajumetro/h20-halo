# SmartBottle Standalone — ESP32-C3 SuperMini + VL53L0X + WS2812B

Botol pintar standalone: baca ketinggian air pakai VL53L0X, tampilkan status di LED ring 12x WS2812B + buzzer, dan serve aplikasi web React (Expo) langsung dari flash ESP32-C3 via LittleFS tanpa internet. ESP32 jadi Access Point `SmartBottle` → buka `http://192.168.4.1/`.

> Board: **ESP32-C3 SuperMini** · Core **esp32 3.3.8** · Arduino IDE **2.3.8** · LittleFS via plugin [arduino-littlefs-upload](https://github.com/earlephilhower/arduino-littlefs-upload) v1.6.3

---

## Fitur

- **Pengukur volume** — median filter 7 sampel VL53L0X → `hitungVolume()` mapping `JARAK_KOSONG 295mm` – `JARAK_PENUH 118mm` → `KAPASITAS_ML 700`
- **LED ring 12** — hijau >60% / oranye >20% / merah ≤20%, animasi rainbow + breathing saat cari botol
- **Buzzer** — 6 beep non-blocking 250ms
- **Web App** — Expo static export di-gzip, diserve dari LittleFS. Endpoint `/data`, `/buzzer`, `/kalibrasi`, `/list`
- **AP stabil** — `WiFi.setSleep(false)`, TX `13 dBm`, channel 1 fix, `softAPConfig(192.168.4.1)`
- **Fail-safe sensor** — `sensorOK` flag; kalau VL53L0X gagal init web tetap jalan (kirim `jarak:-1`) alih-alih `while(1)` hang

## Hardware

| Komponen | Pin ESP32-C3 | Catatan |
|---|---|---|
| VL53L0X SDA | GPIO 8 | `Wire.begin(8, 9)` |
| VL53L0X SCL | GPIO 9 |  |
| WS2812B Ring (12 LED) | GPIO 4 | `PIN_LED_RING 4` |
| Buzzer aktif | GPIO 2 | `PIN_BUZZER 2` |
| Power | 5V 1–2A charger/kabel pendek | USB laptop tipis sering brownout saat LED+WiFi TX bersamaan |

> ESP32-C3 hanya 2.4 GHz. Jangan pasang board di dalam botol logam (Faraday cage) — letakkan di tutup plastik atas atau pakai board dengan antena eksternal.

## Struktur Repo

```
firmware/
├── smart_bottle_standalone/
│   ├── smart_bottle_standalone.ino   # sketch utama (351 baris)
│   ├── data/                         # filesystem LittleFS — 36 file, ~525 KB
│   │   ├── index.html.gz             # entry SPA
│   │   ├── _expo/static/js/web/entry-*.js.gz  # bundle 422 KB (1.7 MB uncompressed)
│   │   ├── analisis/setting/streak/modal.html.gz
│   │   └── assets/ ...               # icon expo-router
│   └── README.md
└── smart_bottle_littlefs_data/
    └── smart_bottle_standalone_data/ # sumber export Expo (dicopy ke data/)
```

## Prasyarat

- Arduino IDE 2.2.1+ (tested 2.3.8)
- ESP32 Arduino core **3.3.8** (`Boards Manager → esp32 by Espressif`)
- Library: `VL53L0X` (Pololu), `Adafruit NeoPixel`
- Plugin LittleFS: `arduino-littlefs-upload-1.6.3.vsix`

## Instalasi

### 1. Plugin LittleFS (sekali saja)

1. Download `arduino-littlefs-upload-1.6.3.vsix` dari [Releases](https://github.com/earlephilhower/arduino-littlefs-upload/releases).
2. Buat folder `C:\Users\<username>\.arduinoIDE\plugins\` dan copy `.vsix` ke sana (jangan di-extract).
3. Restart IDE. Cek `Ctrl+Shift+P` → muncul `Upload LittleFS to Pico/ESP8266/ESP32` dan `Build LittleFS image…`.

### 2. Build Web → LittleFS `data/`

```powershell
# dari project Expo
npx expo export --platform web   # output static di dist/
# gzip semua file (Windows PowerShell)
Get-ChildItem dist -Recurse -File | ForEach-Object {
  $gz = $_.FullName + ".gz"
  [IO.Compression.GzipStream]::new(
    [IO.File]::Create($gz),
    [IO.Compression.CompressionMode]::Compress
  ).Write([IO.File]::ReadAllBytes($_.FullName),0,$_.Length)
}
# copy isi dist/* → firmware/smart_bottle_standalone/data/
```

> Di repo ini `data/` sudah terisi 36 file siap upload. Jika update web, ulangi langkah di atas.

### 3. Setting Board di IDE

- Board: **ESP32C3 Dev Module**
- Partition Scheme: **Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)** — plugin akan parse `partitions.csv` untuk alamat FS
- USB CDC On Boot: **Enabled**
- Upload Speed: **921600** (turunkan ke 115200 jika gagal)

## Upload

```text
1. Buka smart_bottle_standalone.ino
2. Pilih Port COM ESP32-C3
3. Sketch → Verify (wajib sekali agar boardDetails terisi)
4. Tutup Serial Monitor
5. Ctrl+Shift+P → Upload LittleFS to Pico/ESP8266/ESP32
   → tunggu log: Building LittleFS … esptool --chip esp32c3 … write_flash <fsStart> … Completed upload
6. Upload sketch seperti biasa (tombol Upload)
```

> `data/` harus ada, kalau tidak plugin error `No data folder found at …/data`.

## Cara Pakai

1. Power on → Serial 115200 harus keluar:
   ```
   LittleFS siap. Isi root:
    - /index.html.gz (8465)
    - /_expo … 
   TX Power: 13 dBm
   softAP status: OK
   IP  : 192.168.4.1
   Sensor OK!  (atau VL53L0X GAGAL! tapi lanjut)
   Server started di http://192.168.4.1
   ```
2. HP/laptop konek WiFi **SmartBottle** password `botolpintar` → **matikan mobile data** → pilih *Tetap terhubung* jika ada warning “tidak ada internet”.
3. Buka **incognito** → `http://192.168.4.1/` (wajib `http`, bukan `https`).
4. Buka `http://192.168.4.1/setting` → isi **ESP32 IP** = `192.168.4.1` → Save (disimpan di localStorage, tanpa ini `fetch` di-skip: `if(!q) return`).
5. Kembali ke `/` → data volume/persen/status muncul. Tombol *Cari Botol* → `GET /buzzer` → ring rainbow + buzzer 3 detik.

## API

| Method | Path | Deskripsi | Contoh Response |
|---|---|---|---|
| GET | `/` | SPA (serve `index.html.gz`) | `text/html` + `Content-Encoding: gzip` |
| GET | `/_expo/static/js/web/entry-*.js` | bundle JS | `application/javascript` gzip |
| GET | `/manifest.json` | PWA manifest | `application/json` gzip |
| GET | `/data` | volume & status | `{"volume":420,"persen":60,"jarak":210,"status":"Perlu Minum"}` |
| GET | `/buzzer` | trigger cari botol | `{"status":"ok"}` |
| GET | `/kalibrasi` | jarak mentah | `{"jarak_mm":295,"info":"Ukur BOTOL KOSONG …"}` |
| GET | `/list` | debug isi LittleFS root | `[{"name":"/index.html.gz","size":8465},…]` |

> SPA fallback: request yang tidak ada file-nya → serve `index.html.gz` (agar routing Expo `/analisis`, `/setting` tetap jalan). Asset `_expo/` tetap dilayani via `serveGzipFile()` sebelum fallback.

## Konfigurasi Penting di Sketch

```cpp
#define PIN_LED_RING  4
#define PIN_BUZZER    2
#define JARAK_KOSONG  295   // kalibrasi: ukur botol kosong → ganti via /kalibrasi
#define JARAK_PENUH   118   // kalibrasi: ukur botol penuh
#define KAPASITAS_ML  700

WiFi.setSleep(false);
WiFi.setTxPower(WIFI_POWER_13dBm);  // SuperMini: 13 dBm lebih bersih dari 21 dBm max
WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
WiFi.softAP(ap_ssid, ap_password, 1, 0, 4); // channel 1, max 4 klien
Wire.begin(8, 9);
```

Kalibrasi: `GET /kalibrasi` saat kosong & penuh → update `JARAK_KOSONG` / `JARAK_PENUH` → re-upload sketch.

## Troubleshooting

| Gejala | Penyebab | Fix |
|---|---|---|
| `ERR_CONTENT_DECODING_FAILED 200` / layar hitam | Header `Content-Encoding: gzip` ganda (manual + `streamFile()` auto di core 3.3.8) | Jangan `sendHeader("Content-Encoding","gzip")` sebelum `streamFile()` — sudah difix di sketch ini |
| `Refused to connect` / `Site can't be reached` tapi SSID terlihat | `while(1)` setelah `sensor.init()` gagal → `server.begin()` tidak tercapai | Sudah difix: flag `sensorOK`, web tetap jalan kirim `jarak:-1` |
| AP hilang-muncul | `WiFi.setSleep(true)` / TX 21 dBm overdrive / power drop LED | `setSleep(false)`, TX 13 dBm, kurangi brightness boot (60/80), pakai charger 5V 2A kabel pendek |
| `Board details not available` | Belum Verify | Verify sekali sebelum Upload LittleFS |
| `Could not open <port>` | Serial Monitor masih terbuka | Tutup Serial Monitor sebelum upload |
| `/setting` hitam juga | JS tidak ter-load (transfer kepotong) atau IP belum diisi | Cek `view-source:http://192.168.4.1/` ada `entry-*.js` di akhir; cek `/list` & `curl`-kan `manifest.json.gz` |
| Layar hitam tapi `/list` & `/data` OK | `getEsp32Ip()` kosong → `if(!q) return` | Isi `192.168.4.1` di halaman Setting app |
| `No data folder` | Salah nama folder | Harus `<sketch>/data`, bukan `<sketch>_data` |

## Lisensi

Sketch MIT (mengikuti lisensi plugin LittleFS Earle Philhower). Web asset mengikuti lisensi project Expo masing-masing.
