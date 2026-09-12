# h20-halo

ESP32-C3 SuperMini smart water bottle — measures water level via VL53L0X, displays status on a WS2812B LED ring, and serves a web UI over a self-hosted WiFi AP. No internet required.

Full firmware docs: [`firmware/README.md`](firmware/README.md)  
Hardware (KiCad REV2): [`hardware/`](hardware/)

## Quick Start

1. Connect to WiFi `SmartBottle` / password `botolpintar`
2. Open `http://192.168.4.1/` in a browser (HTTP, not HTTPS)
3. Go to `/setting`, enter IP `192.168.4.1`, save

To flash the filesystem: `Ctrl+Shift+P` → `Upload LittleFS to Pico/ESP8266/ESP32`  
Web assets live in `firmware/data/` (36 gzipped files, ~525 KB).
