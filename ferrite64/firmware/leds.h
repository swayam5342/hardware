#pragma once
#include <stdint.h>
#include <stdbool.h>
void leds_init(void);
void leds_show(uint64_t bits);   // same bit order as the cores
void leds_blank(bool on);        // on during memory cycles, so LED noise stays out of the sense amplifier
