# SmartBottle Hardware (KiCad) — REV2

Board for the SmartBottle standalone project (ESP32-C3 SuperMini + VL53L0X + WS2812B ring + buzzer).

> Current revision is **REV2**, which replaces the earlier (incorrect) REV1 upload.

## Preview

![PCB 3D top view](SmartBottle/preview/pcb-top.png)

![PCB 3D bottom view](SmartBottle/preview/pcb-bottom.png)

![Schematic](SmartBottle/preview/schematic.svg)

Previews are generated with `kicad-cli` (v10):
```powershell
kicad-cli sch export svg --output hardware/SmartBottle/preview/schematic.svg SmartBottle.kicad_sch
kicad-cli pcb render --output hardware/SmartBottle/preview/pcb-top.png --width 1920 --height 1280 --side top SmartBottle.kicad_pcb
kicad-cli pcb render --output hardware/SmartBottle/preview/pcb-bottom.png --width 1920 --height 1280 --side bottom SmartBottle.kicad_pcb
```

## Files

| File | Description |
|---|---|
| `SmartBottle/SmartBottle.kicad_pro` | KiCad project |
| `SmartBottle/SmartBottle.kicad_sch` | Schematic |
| `SmartBottle/SmartBottle.kicad_pcb` | PCB layout |
| `SmartBottle/fp-lib-table` | Footprint library table |

Open `SmartBottle.kicad_pro` with KiCad 7+.

## Notes

- ESP32-C3 is 2.4 GHz only with a small PCB antenna — keep copper clear around the antenna area and put the board in the plastic top cap, never inside a metal bottle (Faraday cage).
- Power the board from 5V 1–2A; size the 5V rail for LED + WiFi TX peaks (see `firmware/README.md` troubleshooting).
- 3D models (`.step`/`.stl`) and KiCad auto-backups are intentionally not versioned (see root `.gitignore`).
