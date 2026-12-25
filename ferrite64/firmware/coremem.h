#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct {
    uint32_t magic;
    float    vdrv;        // drive voltage found by calibration
    uint8_t  first, last; // sample window, 110 ns per step
    bool     flip;        // S+ and S- soldered the other way round
    bool     calibrated;
} core_cfg_t;
extern core_cfg_t core_cfg;

void     core_init(void);
void     core_vdrv_set(float volts);
float    core_vdrv_read(void);
bool     core_read_bit(unsigned r, unsigned c, uint32_t *history);  // destructive read + restore
void     core_write_bit(unsigned r, unsigned c, bool v);
uint64_t core_read(void);                                           // bit 8*r + c = core at row r, column c
bool     core_write(uint64_t v);                                    // write, then read back; true if it matches
int      core_test(void);                                           // failing bits over four patterns; destroys the contents
bool     core_calibrate(void (*report)(float v, int errors));       // destroys the contents
void     core_scope(unsigned r, unsigned c, bool one, uint16_t *out, unsigned n);  // read pulse waveform, 50 ns per point
