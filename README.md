# SmartBottle — ESP32-C3 SuperMini Standalone

Full docs: [`firmware/README.md`](firmware/README.md) · Hardware (KiCad): [`hardware/`](hardware/).

Quick start:
- AP `SmartBottle` / `botolpintar` → `http://192.168.4.1/`
- Upload FS: `Ctrl+Shift+P` → `Upload LittleFS to Pico/ESP8266/ESP32` (plugin 1.6.3 in `.arduinoIDE/plugins/`)
- Web data lives in `firmware/data/` (36 `.gz` files)
- Decoding & refused-connection bugs are already fixed in the latest sketch
