# SmartBottle V2 Hardware (KiCad)

Single-board version of the SmartBottle PCB. The ESP32-C3 SuperMini and TP4056 modules of V1 are replaced by parts soldered directly on a single-layer board. The outer diameter, centre hole and mounting holes are the same as V1.

## Preview

![PCB top, 3D](preview/pcb-3d-top.png)

![PCB bottom, 3D](preview/pcb-3d-bottom.png)

| Top | Bottom |
|---|---|
| ![PCB top](preview/pcb-top.png) | ![PCB bottom](preview/pcb-bottom.png) |

![Schematic](preview/schematic.svg)

## Board

| Item | Value |
|---|---|
| Outline | 90.55 mm diameter, 30.59 mm centre hole |
| Edge | 16 bottle-cap notches, 2 mm deep, cut inward |
| Copper | 1 layer (`B.Cu`), curved tracks (Round Tracks plugin, radius 2.0) |
| Jumper wires | 6, drawn as straight lines on `F.Cu` |
| SMD parts, including the CHG, FULL and PWR LEDs (1206) | Bottom side |
| Through-hole parts | Top side |

## Circuit

| Block | Parts |
|---|---|
| Charger | USB-C (charge only) or J3, TP4056, 580 mA (R3 = 2k; use 1k2 for 1 A) |
| Battery protection | DW01A + FS8205 |
| 5 V rail | MT3608 boost |
| 3.3 V rail | AMS1117-3.3 |
| MCU | ESP32-C3-WROOM-02 |

## Connectors

Pin 1 is the square pad.

| Ref | Function | Pins |
|---|---|---|
| J2 | WS2812B LED ring | 1 = 5V, 2 = GND, 3 = DIN |
| J3 | Charging input | 1 = 5V, 2 = GND |
| J4 | VL53L0X sensor | 1 = 3V3, 2 = GND, 3 = SCL, 4 = SDA |
| J5 | Battery | 1 = +, 2 = - |
| J6 | Power switch | 1 = boost input, 2 = battery + |
| J7 | USB-TTL | 1 = 5V, 2 = TX, 3 = RX, 4 = GND |

The J7 names are the pins of the USB-TTL adapter, so connect them straight: adapter TX to TX, RX to RX.

## Firmware

The pins are the same as V1: IO2 buzzer, IO4 LED data, IO8 SDA, IO9 SCL.

To upload through J7, hold BOOT, press and release RESET, then release BOOT. The USB-C port has no data lines. To see `Serial` output on J7, set **USB CDC On Boot** to **Disabled** in the Arduino IDE.

## Notes

- This board has passed ERC and DRC but has not been built or tested yet.
- Keep metal away from the ESP32 antenna. Place the board in the base of the printed case, not inside the metal bottle body.
- R11 holds IO2 high during boot, so the buzzer can beep briefly at power-on.
- When etching at home, use only `B.Cu` and solder wires in place of the `F.Cu` lines.
