# Snowflake LED earring

A six-arm snowflake circuit board, 46.8 mm tip to tip and 50.7 mm tall with its hanging ring. It has 30 LEDs in three sizes, an ATtiny1616 and a CR1220 coin cell. The bare board weighs about 1.1 g.

**Not built or measured yet.** Order a small batch and test one before you rely on it.

| Per arm | Size | Where | Ring |
|---|---|---|---|
| 1 | 0805 | next to the hub | A1 |
| 2 | 0603 | one on each side branch | A2, A3 |
| 2 | 0402 | along the arm, out to the tip | A4, A5 |

## Folders

- `fab/`: Gerbers and drill file (zipped), BOM, pick-and-place
- `kicad/`: KiCad 7 project, schematic (also as PDF), board, rule-check report, STEP model
- `firmware/`: C source and the ready-made `snowflake.hex`
- `images/`: drawings from the board file. The lit one shows the layout, not real brightness.

## Ordering the board

2 layers, 0.8 mm FR-4, white solder mask, black silkscreen, **ENIG (gold)** finish, 1 oz copper. Smallest track and gap are 0.15 mm, vias are 0.5 mm with a 0.3 mm hole. The gold lines on the front are bare copper that connects to nothing.

If the factory assembles it, check every LED and U1 in its placement preview: rotation conventions differ between factories. On every LED, the **cathode faces the hub**, or the base of the side branch.

## Assembly

1. Solder the front with paste and hot air or a hot plate. The 0402 parts and the 3 x 3 mm chip are hard with an iron.
2. Melt a thin layer of solder onto the big round pad on the back, so that the cell touches it firmly.
3. Hand-solder the battery clip on the back, with its **closed end facing away from the hanging ring**, so that the cell slides in from the ring end and hangs against the stop.
4. Program the chip through the three back pads, with **no cell fitted**.
5. Fit the CR1220 with its **+ side facing out**. The board has no protection against a reversed cell.

## Programming

Connect the UPDI, 3V and GND pads to a UPDI programmer set to **3 V**, or to a 3.3 V USB-serial adapter wired for SerialUPDI. Then:

    cd firmware
    avrdude -c serialupdi -P /dev/ttyUSB0 -p t1616 -U flash:w:snowflake.hex:i

The factory fuse settings are fine. To rebuild with `make`, you need an avr-gcc that knows the ATtiny1616. Otherwise unpack Microchip's ATtiny_DFP pack and run `make DFP=/path/to/pack`.

## Using it

| Button | Does |
|---|---|
| Press | next animation: tour of all, ripple, twinkle, comet, snowfall, sizes, crystal, candle |
| Double press | brightness: full, half, quarter |
| Hold 1 second, let go | off |
| Press while off | on |

It turns itself off after 3 hours without a press.

## Pins

| Net | Pin | Port | | Net | Pin | Port |
|---|---|---|---|---|---|---|
| K1 (top arm) | 17 | PC2 | | DRV1, 0805 | 15 | PC0 |
| K2 | 14 | PB0 | | DRV2, 0603 | 16 | PC1 |
| K3 | 11 | PB3 | | DRV3, 0603 | 18 | PC3 |
| K4 (bottom arm) | 9 | PB5 | | DRV4, 0402 inner | 12 | PB2 |
| K5 | 5 | PA4 | | DRV5, 0402 tip | 20 | PA1 |
| K6 | 1 | PA2 | | Button | 7 | PA6 |
| VCC / GND | 4 / 3 | | | UPDI | 19 | PA0 |

Arms run clockwise seen from the front. One arm is pulled low at a time, 100 times a second each, and five 22 ohm resistors feed the rings.

## Brightness and battery (estimates)

A white or blue LED needs about 2.7 to 2.9 V, and a coin cell gives 3.0 V at best. That leaves little to spare:

| Cell voltage | Each of 5 lit LEDs |
|---|---|
| 3.0 V | 0.67 mA |
| 2.85 V | 0.39 mA |
| 2.7 V | 0.15 mA |

So expect an evening twinkle, not a daylight sparkle, fading to about a quarter as the cell runs down. Each arm is lit for a sixth of the time.

Average draw is about 1.4 to 2.9 mA depending on the animation. A 35 mAh cell divided by the average 2.2 mA gives 16 hours on paper. This load is well above what a CR1220 is rated for, so **plan on roughly 6 to 13 hours**.

Red, amber or yellow-green LEDs need only about 1.9 V. They stay bright for much longer, but change R1 to R5 to **330 ohm**.

## What was checked

- KiCad's design rule check: 0 errors, 0 unrouted nets
- KiCad's electrical rule check was not run, as version 7 can't from the command line.

Not checked on hardware: LED brightness, battery life, sleep current, and the fit of the battery clip, whose footprint is KiCad's.

## Coin cell safety

A swallowed coin cell can cause fatal burns within hours. Always wear the earring with its screwed-on back cover, and keep it and spare cells away from children.
