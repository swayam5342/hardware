/* Matrix scan by binary code modulation: 6 arms x 6 bit planes = 36 time slots per refresh.
 * Hardware independent, so this code can also run on a PC. */
#ifndef SCAN_H
#define SCAN_H
#include "board.h"
#define BITS  6
#define SLOTS (ARMS * BITS)
#define F_CPU_HZ   5000000UL       /* 20 MHz oscillator / 4: within spec down to 1.8 V */
#define REFRESH_HZ 100UL
#define LSB_TICKS  (F_CPU_HZ / (REFRESH_HZ * ARMS * ((1 << BITS) - 1)))   /* 132 cycles */
/* port values for one slot, and the timer period of the slot after it */
typedef struct { uint8_t a, b, c; uint16_t next; } slot_t;
extern slot_t plane[2][SLOTS];     /* one buffer is shown while the other is built */
/* level[] is perceived brightness 0..255 per LED; dim scales everything (255 = full) */
void scan_build(slot_t *out, const uint8_t level[ARMS * RINGS], uint8_t dim);
#endif
