# Ferrite64 rev A

64 bits (8 bytes) of non-volatile memory in hand-woven ferrite cores. An RP2350 (Raspberry Pi Pico 2) reads and writes the cores, one LED beside each core shows its state, and a PC sees a small USB drive whose file `CORE.BIN` is the 8 bytes.

This is a paper design: it passes the electrical and layout rule checks and the circuit simulation listed below, but no board has been built yet. Order a few boards and bring them up in the order given here.

## How it works

| Block | Design |
|---|---|
| Core plane | 8 rows x 8 columns, 5 mm pitch, one sense wire |
| Line drive | 18 half-bridges (AO6604). I = VDRV / 10.4 ohm, 190 to 430 mA per line, set by firmware |
| Selecting | A core flips only where a row and a column current add up. Each line alone carries half |
| Reading | Write 0 to the core. If it held 1 it flips, and the sense wire gives a pulse of about 35 mV for 0.6 us. The firmware then writes the 1 back |
| Sense | Difference amplifier x20, AC-coupled window comparator, threshold 14.9 mV |
| Safety | The drivers are enabled through a hardware one-shot, so line current stops after 20 us at most, even if the firmware hangs |
| LEDs | 8 x 8 matrix, blanked during memory cycles |

The current and pulse figures for real cores come from North and Nash's Core Memory Shield report (corememoryshield.com): 250 to 340 mA half-select, 35 mV peak.

## Order the board

Upload `fab/gerbers` (zipped): 4 layers, 100 x 100 mm, 1.6 mm, minimum track and gap 0.15 mm, minimum drill 0.2 mm. All parts are on the front. `fab/bom.csv` and `fab/placement.csv` are for assembly; check part rotations in the assembler's preview.

The cores are the hard part to find. You need **square-loop memory cores** with a bore of at least 0.76 mm (about 1.27 mm outside), usually sold as surplus (Soviet or Bulgarian stock). Ordinary ferrite beads and toroids do not work: they do not stay magnetised. Buy 80 or more, since some break.

Three wires share each bore, so the wire must be no thicker than 0.15 mm **over the enamel** (0.12 mm copper). Clearance is only about 0.04 mm at the tightest. Measure a few cores before you buy the wire.

Pick white solder mask with black print: the cores are much easier to see.

## Assemble

1. Solder all surface-mount parts and the Pico 2. `docs/assembly-drawing.pdf` shows every part number, including the few with no printed label. Do not weave yet.
2. Check for shorts from +5V, VDRV and 3V3 to GND. Then plug in USB and load `firmware/ferrite64.uf2` (hold BOOTSEL while plugging in).
3. Measure VDRV on its test point: about 3.1 V.
4. Weave with USB unplugged.
   - Thread each **column** wire through 8 cores and solder it from pad C*n* at the top to C*n* at the bottom.
   - Run each **row** wire from left to right, through the core at each crossing. Turn every core so that it lies along its white mark. All 64 tilt the same way.
   - Last, run the **sense** wire along the printed path from S+ to S-. It changes rows at the gap in the middle of the plane. That crossing cancels the noise, so do not skip it.
   - Tin the enamelled wire ends well. Check each wire end to end: well under 1 ohm.
5. Open the serial port and type `cal`. It sweeps the drive voltage, keeps the middle of the range without errors, and saves it.

## Use

- **USB drive:** overwrite `CORE.BIN` with any file. Its first 8 bytes go into the cores.
- **MODE** steps through pictures. **SET** stores the picture on show, or reads the cores again if none is.
- **Serial console:** `read`, `write HEX`, `text ABCDEFGH`, `test`, `cal`, `v 3.2`, `scope ROW COL` (prints the sense pulse as CSV).

Row r is byte r and column c is bit c. LED D1*rc* belongs to the core at row r, column c.

## If a bit fails

| Symptom | Likely cause |
|---|---|
| A whole row or column reads 0 | That wire is open, or its enamel was not burned off |
| One bit fails | Core cracked, or tilted the other way |
| `cal` finds no good level | Sense wire open, or wrong path. Try `scope 0 0` |
| Errors only at high voltage | Half-selected cores flip. Use a lower `v` |

Mains-free, 5 V only. R6 and R7 get warm if you run `test` or `cal` for a long time.

## What was checked

- KiCad 9 ERC: 0 violations. DRC with schematic parity: 0 violations, 0 unrouted.
- `docs/spice`: 187 / 339 / 436 mA at VDRV 1.95 / 3.5 / 4.5 V; one-shot 7.2 to 18.7 us; 35 mV sense pulse gives a 740 ns wide comparator window with the worst-case op amp offset.
- Not checked: real cores, noise on a real board, signal timing at temperature.

## Build the firmware

`PICO_SDK_PATH=... cmake -S firmware -B build && cmake --build build` (Pico SDK 2.1.1).
