# H20 Halo Case

3D-printed case for the bottle. The steel bottle slides in from the top, the board and battery sit in the base, and a screw lid closes it from below. The case and lid were modelled by
[SirMirzaa](https://github.com/SirMirzaa).

![Assembly, from separate parts to the finished bottle](preview/assembly.webp)

## Files

| File | Part | Size (mm) |
|---|---|---|
| [`h20-halo-case.stl`](h20-halo-case.stl) | Case with handle, USB-C opening and LED grooves | 96 x 118 x 275 |
| [`h20-halo-lid.stl`](h20-halo-lid.stl) | Screw lid for the base | 96 x 96 x 15 |

Open a file on GitHub to turn the model around in the browser. Both are closed meshes in millimetres, so they can go straight into a slicer. The case is 275 mm tall, so check the height of your printer first.

## Parts

![Exploded view with numbered parts](preview/exploded.png)

| No. | Part | Notes |
|:---:|---|---|
| 1 | Bottle cap | Holds the sensor |
| 2 | VL53L0X sensor | Looks down at the water |
| 3 | Steel bottle, 700 ml | Bought, not printed |
| 4 | Case | Printed |
| 5 | WS2812B LEDs, 12 in total | Two grooves, 8 mm wide |
| 6 | [V2 board](../hardware/SmartBottle_V2/README.md) | ESP32-C3 side towards the lid |
| 7 | LiPo battery | Goes between the board and the lid |
| 8 | Lid | Printed |

The pictures are a simulation, V2 has not been built yet. The case and lid are the
real models. The bottle, cap, sensor, LEDs and battery are drawn to fit them, and the
wires are left out.

## Assembly

1. Press the LED strips into the two grooves and pass the wires through the hole at the end.
2. Slide the bottle in from the top until it rests on the floor of the case.
3. Fix the sensor inside the cap, facing down, and close the bottle.
4. Put the board in the base with its USB-C port at the opening, then connect the LEDs to J2, the sensor to J4 and the battery to J5.
5. Lay the battery behind the board and screw the lid on.

## Dimensions

![Section through the case with the lid on](preview/section.svg)

All sizes are in millimetres. The lid screws on at 4.25 mm per turn.
