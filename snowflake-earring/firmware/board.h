/* Pins and LED positions, matching the board design. */
#ifndef BOARD_H
#define BOARD_H
#include <stdint.h>

#define ARMS 6
#define RINGS 5

/* pin masks per port: A, B, C */
typedef struct { uint8_t a, b, c; } pins_t;
/* arm sinks K1..K6: arm 1 is the top one, then clockwise seen from the front */
#define ARM_PINS  { {0x00, 0x00, 0x04}, {0x00, 0x01, 0x00}, {0x00, 0x08, 0x00}, {0x00, 0x20, 0x00}, {0x10, 0x00, 0x00}, {0x04, 0x00, 0x00} }
/* all arms high, all rings low */
#define ARM_DARK  {0x14, 0x29, 0x04}
#define DARK_A 0x14
#define DARK_B 0x29
#define DARK_C 0x04
/* ring sources DRV1..DRV5: 0805, 0603, 0603, 0402 inner, 0402 tip */
#define RING_PINS { {0x00, 0x00, 0x01}, {0x00, 0x00, 0x02}, {0x00, 0x00, 0x08}, {0x00, 0x04, 0x00}, {0x02, 0x00, 0x00} }
#define BTN_bp 6 /* PA6, to GND when pressed */

/* per LED D1..D30 (arm*5+ring): clockwise angle from the top, 256 = full turn */
#define LED_ANGLE { 0, 8, 248, 0, 0, 43, 34, 51, 43, 43, 85, 94, 77, 85, 85, 128, 120, 136, 128, 128, 171, 162, 179, 171, 171, 213, 222, 205, 213, 213 }

/* distance from the hub centre, 255 = tip */
#define LED_RADIUS { 160, 212, 212, 214, 255, 160, 212, 212, 214, 255, 160, 212, 212, 214, 255, 160, 212, 212, 214, 255, 160, 212, 212, 214, 255, 160, 212, 212, 214, 255 }

/* height, 0 = top of the snowflake, 255 = bottom */
#define LED_DROP { 48, 24, 24, 20, 0, 88, 57, 94, 74, 64, 167, 198, 161, 181, 191, 207, 231, 231, 235, 255, 167, 198, 161, 181, 191, 88, 57, 94, 74, 64 }

#endif
