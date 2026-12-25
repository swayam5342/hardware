#include "scan.h"

static const pins_t arm_pin[ARMS]   = ARM_PINS;
static const pins_t ring_pin[RINGS] = RING_PINS;
slot_t plane[2][SLOTS];

void scan_build(slot_t *out, const uint8_t level[ARMS * RINGS], uint8_t dim)
{
    for (uint8_t arm = 0; arm < ARMS; arm++) {
        uint8_t duty[RINGS];
        for (uint8_t r = 0; r < RINGS; r++) {
            uint8_t v = ((uint16_t)level[arm * RINGS + r] * (dim + 1u)) >> 8;
            duty[r] = ((uint16_t)v * v) >> 10;          /* gamma 2: 0..255 -> 0..63 */
            if (!duty[r] && v >= 16) duty[r] = 1;       /* keep faint glows alive */
        }
        for (uint8_t bit = 0; bit < BITS; bit++, out++) {
            pins_t p = { DARK_A, DARK_B, DARK_C };
            uint8_t any = 0;
            for (uint8_t r = 0; r < RINGS; r++)
                if (duty[r] & (1u << bit)) {
                    p.a |= ring_pin[r].a; p.b |= ring_pin[r].b; p.c |= ring_pin[r].c;
                    any = 1;
                }
            if (any) {                                  /* pull this arm low */
                p.a &= ~arm_pin[arm].a; p.b &= ~arm_pin[arm].b; p.c &= ~arm_pin[arm].c;
            }
            out->a = p.a; out->b = p.b; out->c = p.c;
            out->next = (LSB_TICKS << (bit + 1 < BITS ? bit + 1 : 0)) - 1;
        }
    }
}
