# CUBE16: 16 x 16 x 16 LED cube

One 250 x 300 mm two-layer board drives 4,096 single-colour LEDs. An ESP32-S3 refreshes the cube about 118 times a second with 64 brightness levels per LED.

**Status:** this is a design, not a tested product. The layout passes KiCad's design-rule check. Nobody has built the board yet, and the firmware has not been compiled with the real ESP32 tools. Order the minimum quantity first.

## What is here

| Folder | Contents |
|---|---|
| `kicad/` | Schematic and board. Open `cube16.kicad_pro` in KiCad 7 or newer |
| `fab/gerbers.zip` | Upload this to the board maker |
| `fab/bom.csv`, `fab/positions.csv` | Parts list and placement file, if you want the maker to solder the small parts |
| `docs/` | Schematic PDF, pictures of the board, STEP model |
| `firmware/cube16/` | Arduino sketch |
| `firmware/tools/cube_send.py` | Sends frames from a computer |

## Ordering the board

Two layers, 1.6 mm, 1 oz copper. Smallest track and gap 0.2 mm, smallest drill 0.3 mm. If the maker also assembles it, check the part rotations in their preview: their zero angle often differs from KiCad's.

## Cube parts

- 4,300 LEDs, 3 mm, diffused, legs of 25 mm or more. Blue, white, green or red all work.
- About 12 m of 0.8 mm copper wire.
- A 5 V supply rated 8 A or more. With every LED on, the board draws about 5 A.

LED anodes (long legs) join the layers. Cathodes (short legs) join the columns.

## First power-up

1. Leave the cube off. Measure from the 5 V terminal to GND. It must not be a short.
2. Plug in USB-C only. The red 3V3 OK light comes on.
3. In the Arduino IDE install "esp32 by Espressif Systems" 3.x. Choose "ESP32S3 Dev Module", USB CDC On Boot: Enabled, Flash Size: 16MB. Open `firmware/cube16/cube16.ino` and upload. If the port does not appear, hold BOOT, tap RESET, then release BOOT.
4. The serial monitor must say "Driver chain OK". If it says FAILED, look for a bad joint on U10 to U25, U2 or R84.
5. Connect 5 V. Nothing should get hot.
6. Attach the cube, then press MODE until the solder test runs.

## Programming it

- **Built in:** each effect in `effects.cpp` is a short function that fills `cube.v[z][y][x]` with 0 to 255. Add yours and list it in `EFFECTS`.
- **In a browser:** join the Wi-Fi network CUBE16 (password `ledcube16`, change it in `config.h`), open http://192.168.4.1 and write a pattern. Patterns from the 3D page paste straight in.
- **From a computer:** `cube_send.py`, over Wi-Fi or USB.

x runs left to right, y back to front, z bottom to top, all 0 to 15.

## How it works

Only one layer is lit at a time. The 74HCT154 decoder can only ever select one layer, and the TLC5927 drivers hold each LED at 18.75 mA, below the usual 20 mA limit. So if the program crashes, a stuck layer should not burn out LEDs. To change the current, change R10 to R25: current in mA = 18.75 / resistance in kilohms. Stay below 20 mA.

The board has an 8 A fuse, reverse-polarity protection and an over-voltage clamp. USB power runs the electronics only, never the LEDs.

Component 3D models inside the STEP file come from the KiCad library (CC BY-SA 4.0 with the KiCad design exception).
