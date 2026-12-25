# Firefly jar electronics

Nothing here has been built or tested on hardware yet. Build two or three fireflies and check that they work before you order and solder all 24. Have someone who knows electronics look over the boards first.

## What is in this folder

- `firefly-gerbers.zip`: upload to a PCB factory. Start with the smallest order (often 5) to test, then order about 30. 2 layers, 1.6 mm, 1 oz copper, purple if you like.
- `meadow-gerbers.zip`: the power board in the base. Order 5. The spares are soldering jigs.
- `kicad/`: both boards, to open and change in KiCad 7 or later. There is no schematic. The connections are listed below.
- `firmware/firefly/firefly.ino`: the program. Every firefly runs the same one.
- `parts.csv`: what to buy, with spares.
- `planting-map.pdf`: which firefly goes where, on which stem length, and which way round.

## Firefly board

| Net | Connects |
|---|---|
| +5V | chip pin 1, both sensor collectors, 100 nF, + stem, + programming pad |
| Ground | chip pin 8, 22k, 100 nF, LED short leg, - stem, - programming pad |
| Tail | chip pin 2 (PA6) to 330 ohm to the LED's long leg |
| Eyes | both sensor emitters to chip pin 3 (PA7), with 22k to ground |
| Program | chip pin 6 (PA0, UPDI) to the round pad P |

- **The square pad is always +.** Two swapped stems put 5 V in backwards and would probably ruin that firefly.
- The sensor has two small pads at one end and one wide pad at the other. Its shape only fits one way round. Its third contact stays unconnected.
- The LED's long leg goes on the tail pad marked +.

## Meadow board

USB-C 5 V goes through the 0.5 A resettable fuse to the top copper layer and every square pad. The bottom layer is ground. Each CC pin has its own 5.1k to ground, which is what makes a USB-C charger switch on.

## Loading the program

1. In the Arduino IDE, add the megaTinyCore boards package.
2. Choose ATtiny412, 10 MHz internal clock and the SerialUPDI programmer.
3. Join the USB serial adapter's TX to its RX through 1 kohm. RX goes to pad P, 5 V to +, ground to -.
4. Use Upload Using Programmer.

It takes about 2.7 KB of the chip's 4 KB.

## How they sync

Each board waits 1.5 s between flashes. When it sees another flash, it skips ahead by 12% of the wait it has already done. Boards that are nearly due jump further than boards that have just flashed, so the group closes up. No board is in charge.

To tune it, change these at the top of the program:

- `NUDGE` higher: they sync faster. At 0 they never do.
- `RISE` lower: they see dimmer flashes, but a flickering lamp may fool them.
- `PERIOD`: the time between flashes.

