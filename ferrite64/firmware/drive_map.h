// Pure logic: which FETs to switch, and which way the sense pulse goes. No hardware access,
// so this can also be compiled on a PC.
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define DRV_BYTES 5
// dir = true  writes a 1: row current left -> right, column current bottom -> top
// dir = false writes a 0 (also the read pulse)
typedef struct { uint8_t b[DRV_BYTES]; } drv_word_t;   // b[0] = U6 (sent first) ... b[4] = U2

// Every P gate high, every N gate low: all 36 FETs off
static inline drv_word_t drv_off(void) { return (drv_word_t){{0x05, 0x55, 0x55, 0x55, 0x55}}; }

// Registers U2..U5 carry four half-bridges each. QH,QG = N,P gate of the first one ... QB,QA = of the fourth.
static inline void drv_line(drv_word_t *w, unsigned line, bool high) {   // line 0-7 rows, 8-15 columns
    uint8_t *b = &w->b[4 - line / 4];
    unsigned n = 7 - 2 * (line % 4), p = n - 1;
    if (high) *b &= (uint8_t)~(1u << p);   // P gate low : line to VDRV
    else      *b |= (uint8_t)(1u << n);    // N gate high: line to GND
}
// U6: QA/QB = P/N gate of the column common, QC/QD = of the row common
static inline void drv_common(drv_word_t *w, bool row, bool high) {
    unsigned p = row ? 2 : 0, n = p + 1;
    if (high) w->b[0] &= (uint8_t)~(1u << p); else w->b[0] |= (uint8_t)(1u << n);
}
static inline drv_word_t drv_select(int row, int col, bool dir) {        // row or col = -1: leave that axis off
    drv_word_t w = drv_off();
    if (row >= 0) { drv_line(&w, (unsigned)row, dir);     drv_common(&w, true, !dir); }
    if (col >= 0) { drv_line(&w, 8u + (unsigned)col, dir); drv_common(&w, false, !dir); }
    return w;
}
// The bow-tie sense wire runs S+ -> S- left to right on half of the cores and right to left on the others.
// When a 1 is read, cores on left-to-right stretches push SA_NEG, the others SA_POS.
static inline bool sense_expect_pos(unsigned row, unsigned col) { return !((col < 4) ^ (row & 1)); }
