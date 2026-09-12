# h20-halo Hardware (KiCad REV2)

PCB design for the h20-halo project. ESP32-C3 SuperMini with VL53L0X, WS2812B LED ring, TP4056 charging circuit, and buzzer.

REV2 replaces an earlier incorrect upload.

## Preview

![PCB top](SmartBottle/preview/pcb-top.png)

![PCB bottom](SmartBottle/preview/pcb-bottom.png)

![Schematic](SmartBottle/preview/schematic.svg)

Previews generated with `kicad-cli` v10:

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

Open `SmartBottle.kicad_pro` with KiCad 7 or later.

## Notes

- The ESP32-C3 PCB antenna requires copper clearance. Place the board in the plastic top cap, not inside the metal bottle body.
- Power the 5V rail for peak LED and WiFi TX load. See `firmware/README.md` for battery considerations.
- 3D models (`.step`, `.stl`) and KiCad auto-backups are excluded from version control (see `.gitignore`).
