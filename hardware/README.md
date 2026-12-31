# h20-halo Hardware

PCB designs for the h20-halo project: ESP32-C3, VL53L0X, WS2812B LED ring, TP4056 charging circuit, and buzzer.

| Version | Board | Status |
|---|---|---|
| [V2](SmartBottle_V2/README.md) | Single board, ESP32-C3-WROOM-02 soldered on | Passed ERC and DRC, not built yet |
| [V1](#v1) | ESP32-C3 SuperMini and TP4056 modules | Previous version |

![SmartBottle V2, ESP32 side](SmartBottle_V2/preview/pcb-3d-bottom.png)

![SmartBottle V2, connector side](SmartBottle_V2/preview/pcb-3d-top.png)

Circuit, connectors, and upload steps for V2 are in [`SmartBottle_V2/README.md`](SmartBottle_V2/README.md). V2 is shown as pictures only.

## V1

![PCB top](SmartBottle/preview/pcb-top.png)

![PCB bottom](SmartBottle/preview/pcb-bottom.png)

![Schematic](SmartBottle/preview/schematic.svg)

Previews generated with `kicad-cli` v10:

```powershell
kicad-cli sch export svg --output hardware/SmartBottle/preview/schematic.svg SmartBottle.kicad_sch
kicad-cli pcb render --output hardware/SmartBottle/preview/pcb-top.png --width 1920 --height 1280 --side top SmartBottle.kicad_pcb
kicad-cli pcb render --output hardware/SmartBottle/preview/pcb-bottom.png --width 1920 --height 1280 --side bottom SmartBottle.kicad_pcb
```

### Files

| File | Description |
|---|---|
| `SmartBottle/SmartBottle.kicad_pro` | KiCad project |
| `SmartBottle/SmartBottle.kicad_sch` | Schematic |
| `SmartBottle/SmartBottle.kicad_pcb` | PCB layout |
| `SmartBottle/fp-lib-table` | Footprint library table |

Open `SmartBottle.kicad_pro` with KiCad 7 or later.

### Notes

- The ESP32-C3 PCB antenna requires copper clearance. Place the board in the base of the printed case, not inside the metal bottle body.
- Power the 5V rail for peak LED and WiFi TX load. See `firmware/README.md` for battery considerations.
- The printed case is in [`cad/`](../cad/README.md). 3D exports of the boards and KiCad auto-backups are not in the repo (see `.gitignore`).
