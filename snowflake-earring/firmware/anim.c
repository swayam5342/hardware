/* Snowflake animations. Every arm carries five LEDs in three sizes:
 *   ring 0: 0805 near the hub   rings 1,2: 0603 on the side branches   rings 3,4: 0402 out to the tip */
#include "anim.h"

uint8_t level[ARMS * RINGS];
static const uint8_t angle[]  = LED_ANGLE;
static const uint8_t radius[] = LED_RADIUS;
static const uint8_t drop[]   = LED_DROP;
static const uint8_t size_of[RINGS] = { 0, 1, 1, 2, 2 };   /* big, medium, small */

static uint8_t rnd(void)                                   /* 16-bit xorshift */
{
    static uint16_t s = 0xACE1;
    s ^= s << 7; s ^= s >> 9; s ^= s << 8;
    return s >> 3;
}
static uint8_t wave(uint8_t x)                             /* smooth 0..255..0 over 256 steps */
{
    uint8_t t = x < 128 ? x * 2 : (255 - x) * 2;
    uint8_t q = t < 128 ? t : 255 - t;
    uint8_t y = ((uint16_t)q * q) >> 7;
    return t < 128 ? y : 255 - y;
}
static uint8_t tail(uint8_t behind, uint8_t len)           /* comet: 255 at the head, 0 after len */
{
    return behind >= len ? 0 : 255 - (uint16_t)behind * 255 / len;
}

static void ripple(uint16_t t)                             /* rings of light run out to the tips */
{
    for (uint8_t i = 0; i < 30; i++) level[i] = 20 + (((uint16_t)wave(t * 2 - radius[i] / 2) * 235) >> 8);
}
static void twinkle(uint16_t t)                            /* big ones fade slowly, small ones flash */
{
    static const uint8_t fade[3] = { 3, 6, 14 };
    for (uint8_t i = 0; i < 30; i++) {
        uint8_t f = fade[size_of[i % RINGS]];
        level[i] = level[i] > 24 + f ? level[i] - f : 24;
    }
    if (!(t & 3)) { uint8_t i = rnd(); if (i < 240) level[i >> 3] = 255; }
}
static void comet(uint16_t t)                              /* two opposite arms chase round the flake */
{
    for (uint8_t i = 0; i < 30; i++) {
        uint8_t b = (uint8_t)(t * 2) - angle[i];
        level[i] = tail(b & 127, 90);
    }
}
static void snowfall(uint16_t t)                           /* soft bands fall from top to bottom */
{
    for (uint8_t i = 0; i < 30; i++) {
        uint8_t a = tail((uint8_t)(t * 3) - drop[i] / 2 * 2, 110);
        uint8_t s = size_of[i % RINGS] == 2 ? wave(t * 9 + i * 53) / 3 : 0;
        level[i] = a > s ? a : s;
    }
}
static void sizes(uint16_t t)                              /* big, medium, small take turns */
{
    static const uint8_t shift[3] = { 0, 85, 170 };
    for (uint8_t i = 0; i < 30; i++) level[i] = wave(t * 2 - shift[size_of[i % RINGS]]);
}
static void crystal(uint16_t t)                            /* grows from the hub, glitters, melts */
{
    uint16_t p = t % 400;
    for (uint8_t i = 0; i < 30; i++) {
        uint16_t edge = p < 200 ? p * 2 : (400 - p) * 2;   /* 0..400 */
        uint16_t from = radius[i] - 60;
        uint8_t v = edge <= from ? 0 : edge - from > 60 ? 255 : (edge - from) * 4;
        if (v == 255 && size_of[i % RINGS] == 2) v = 120 + wave(t * 7 + i * 91) / 2;
        level[i] = v > 200 ? 200 + (v - 200) / 2 : v;
    }
}
static void candle(uint16_t t)                             /* calm steady glow, easiest on the cell */
{
    static const uint8_t base[3] = { 150, 120, 95 };
    uint8_t b = wave(t) / 6;
    for (uint8_t i = 0; i < 30; i++) level[i] = base[size_of[i % RINGS]] + b;
}

void anim_frame(uint8_t mode, uint16_t t)
{
    if (mode == 0) mode = 1 + (t / 1024) % (MODES - 1);    /* mode 0 tours the others, 20 s each */
    switch (mode) {
    case 1: ripple(t);   break;
    case 2: twinkle(t);  break;
    case 3: comet(t);    break;
    case 4: snowfall(t); break;
    case 5: sizes(t);    break;
    case 6: crystal(t);  break;
    default: candle(t);  break;
    }
}
