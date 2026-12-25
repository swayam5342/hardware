<div align="center">

<img src="docs/icon.svg" width="88" height="88" alt="hardware">

# hardware

**Four boards, from KiCad to firmware.**

`hardware` holds four electronics projects: a **4,096-LED cube**, a **64-bit magnetic core memory**, a **jar of fireflies that sync by sight** and a **snowflake earring**. Each folder has the **PCB design**, the **Gerbers** to order it, the **firmware** and its own build guide.

[![KiCad](https://img.shields.io/badge/KiCad-7%20%7C%209-4cb3f0?style=flat-square&logo=kicad&logoColor=white&labelColor=0d3a55)](#prerequisites)
[![Firmware](https://img.shields.io/badge/firmware-C%20%2F%20C%2B%2B-4cb3f0?style=flat-square&logo=cplusplus&logoColor=white&labelColor=0d3a55)](#firmware)
[![Chips](https://img.shields.io/badge/chips-ESP32--S3%20%7C%20RP2350%20%7C%20ATtiny-4cb3f0?style=flat-square&labelColor=0d3a55)](#projects)
[![Status](https://img.shields.io/badge/status-not%20built%20yet-4cb3f0?style=flat-square&labelColor=0d3a55)](#status)
[![License](https://img.shields.io/badge/license-MIT-4cb3f0?style=flat-square&labelColor=0d3a55)](LICENSE)

[**Projects**](#projects) &nbsp;&middot;&nbsp; [Status](#status) &nbsp;&middot;&nbsp; [Ordering a Board](#ordering-a-board) &nbsp;&middot;&nbsp; [Firmware](#firmware)

</div>

<br>

## Table of Contents

| | |
| :--- | :--- |
| **Overview** | [Projects](#projects) &middot; [Status](#status) |
| **Build** | [Prerequisites](#prerequisites) &middot; [Ordering a Board](#ordering-a-board) &middot; [Firmware](#firmware) |
| **Reference** | [Versions](#versions) &middot; [License](#license) |

<br>

## Projects

| Project | What it is | Chip | Board |
| :--- | :--- | :--- | :--- |
| [**ferrite64**](ferrite64/README.md) | 8 bytes of non-volatile memory in hand-woven ferrite cores. A PC sees it as a small USB drive. | RP2350 (Pico 2) | 100 x 100 mm, 4 layers |
| [**firefly-jar-electronics**](firefly-jar-electronics/README.md) | 24 small boards that flash and sync by seeing each other, with no leader and no data wire. | ATtiny412 | Firefly and meadow (power) boards, 2 layers |
| [**snowflake-earring**](snowflake-earring/README.md) | Six-arm earring with 30 LEDs, seven animations and a CR1220 coin cell. | ATtiny1616 | 46.8 mm tip to tip, 2 layers |
| [**CUBE16**](CUBE16/README.md) | 16 x 16 x 16 LED cube, about 118 refreshes a second, 64 brightness levels per LED. Takes patterns over Wi-Fi or USB. | ESP32-S3 | 250 x 300 mm, 2 layers |

| ferrite64 | firefly-jar-electronics | snowflake-earring |
| :---: | :---: | :---: |
| <img src="ferrite64/docs/board-top.png" height="240" alt="ferrite64 board from above: an 8 by 8 grid of core positions, with the Pico 2 at the top right"> | <img src="firefly-jar-electronics/boards.png" height="240" alt="Front and back of the firefly-shaped board and the round meadow board"> | <img src="snowflake-earring/images/front.png" height="240" alt="Front of the white and gold snowflake board with its LEDs, chip and button"> |
|  **CUBE16** | | |
| <img src="CUBE16/docs/board-top.jpg" height="240" alt="CUBE16 board from above: a 16 by 16 grid of LED pads with the driver parts along the bottom edge"> | | |

These are drawings from the board files, not photos.

<br>

## Status

> [!WARNING]
> None of these boards has been built or tested on real hardware yet. Order the smallest quantity first, and follow the first power-up or assembly steps in that project's README.

> [!IMPORTANT]
> The earring uses a coin cell. A swallowed coin cell can cause fatal burns within hours, so keep it and any spares away from children.

<br>

## Prerequisites

| Requirement | When |
| :--- | :--- |
| **KiCad 7 or newer** | To open CUBE16, firefly-jar-electronics or snowflake-earring. |
| **KiCad 9 or newer** | To open ferrite64. |
| **Arduino IDE** | To upload the CUBE16 or firefly firmware. |
| **Pico SDK 2.1.1 and CMake** | To rebuild the ferrite64 firmware. A ready-made `.uf2` is included. |
| **avr-gcc and avrdude** | To rebuild and program the earring. A ready-made `.hex` is included. |

<br>

## Ordering a Board

Upload the Gerbers to a board maker. Layer count, thickness, finish and minimum track sizes are in each project's README.

| Project | Gerbers | Parts list |
| :--- | :--- | :--- |
| **ferrite64** | [`gerbers/`](ferrite64/fab/gerbers) (zip the folder first) | [`bom.csv`](ferrite64/fab/bom.csv) |
| **firefly-jar-electronics** | [`firefly-gerbers.zip`](firefly-jar-electronics/firefly-gerbers.zip) and [`meadow-gerbers.zip`](firefly-jar-electronics/meadow-gerbers.zip) | [`parts.csv`](firefly-jar-electronics/parts.csv) |
| **snowflake-earring** | [`snowflake-earring-gerbers.zip`](snowflake-earring/fab/snowflake-earring-gerbers.zip) | [`bom.csv`](snowflake-earring/fab/bom.csv) |
| **CUBE16** | [`gerbers.zip`](CUBE16/fab/gerbers.zip) | [`bom.csv`](CUBE16/fab/bom.csv) |

> [!TIP]
> If the maker also solders the parts, check every part's rotation in their preview. Their zero angle often differs from KiCad's.

<br>

## Firmware

| Project | Source | How to load it |
| :--- | :--- | :--- |
| **ferrite64** | [`firmware/`](ferrite64/firmware) | Hold BOOTSEL while plugging in, then copy [`ferrite64.uf2`](ferrite64/firmware/ferrite64.uf2) to the drive that appears. |
| **firefly-jar-electronics** | [`firmware/firefly/`](firefly-jar-electronics/firmware/firefly) | Arduino IDE with megaTinyCore, through the UPDI pad. |
| **snowflake-earring** | [`firmware/`](snowflake-earring/firmware) | `avrdude` through the UPDI pad, at 3 V and with no cell fitted. |
| **CUBE16** | [`firmware/cube16/`](CUBE16/firmware/cube16) | Arduino IDE with the esp32 boards package 3.x, over USB-C. |

<br>

## Versions

Each project has its own version tags, named `<folder>/v<version>`.

```bash
git clone https://github.com/swayam5342/hardware.git
cd hardware
git tag --list "CUBE16/*"
git log --oneline -- CUBE16
```

<br>

## License

[MIT](LICENSE), for the board designs, firmware and docs. Symbols, footprints and 3D models that come from the KiCad libraries keep their own license: CC BY-SA 4.0 with the KiCad design exception.
