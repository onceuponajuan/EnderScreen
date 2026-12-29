# EnderScreen

Reuse the screen of an **Ender 3 V3 SE** with an ESP32 DevKit (WROOM-32): colour picture, knob, press and beeper.

Only for the V3 SE screen (TJC3224T132, upright, one knob under the picture). The Ender 3, Pro and V2 screens are different.

## The eight wires

| Screen pin | What it is | ESP32 |
|---|---|---|
| 1, 2 | empty | - |
| 3 | TX (the screen transmits) | GPIO 27, the ESP32's RX |
| 4 | RX (the screen receives) | GPIO 26, the ESP32's TX |
| 5 | knob press | GPIO 25 |
| 6 | beeper | GPIO 4 |
| 7 | knob contact | GPIO 33 |
| 8 | knob contact | GPIO 32 |
| 9 | ground | GND |
| 10 | 5 V | VIN |

Power comes from one place only: the ESP32's USB plug. Never feed the screen from the printer's board at the same time.

## Steps

1. Copy this folder into your Arduino `libraries` folder and pick the board "ESP32 Dev Module".
2. `1_FindPin1`: four wires, **no 5 V**. Press the knob; when the Serial Monitor says PRESS you have the right corner of the plug.
3. `2_Hello`: all eight wires. The screen answers OK and shows a counter.
4. `3_KnobBreakout` and `4_KnobSketch`: play.

Knob counts backwards? Swap the wires on GPIO 32 and 33.

## Credit

The screen's serial commands come from [jpcurti](https://github.com/jpcurti/E3V3SE_display_klipper) (GPL-3), who recorded
what the printer sends to it. Their wiring shows which signal is on each pin, drawn from the back of the board. From the
outside the plug is reversed and upside down, so Juanoid worked out the real layout on the bench, wired it to an ESP32, put
the beeper on its own pin, and wrote this Arduino library and its games. The library's code is our own.

## Licence

MIT. See LICENSE.
