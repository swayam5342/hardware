#ifndef ANIM_H
#define ANIM_H
#include "board.h"
#define MODES 8
extern uint8_t level[ARMS * RINGS];
/* draws frame t (50 per second) of a mode into level[] */
void anim_frame(uint8_t mode, uint16_t t);
#endif
