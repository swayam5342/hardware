#include "coremem.h"
#include <string.h>
#include "drive_map.h"
#include "pins.h"
#include "leds.h"
#include "core_pulse.pio.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/flash.h"
#include "hardware/pwm.h"
#include "hardware/spi.h"
#include "hardware/sync.h"

#define MAGIC       0x46363431u
#define CFG_OFFSET  (PICO_FLASH_SIZE_BYTES - 2 * FLASH_SECTOR_SIZE)
#define PWM_TOP     1023
#define HOLD_TICKS  90            // 1.76 us of samples + 0.9 us: about 2.7 us of current. The one-shot cuts in after 8 us or more
#define REST_US     15            // recharges the one-shot and keeps R6/R7 far below their rating

core_cfg_t core_cfg;
static PIO  pio = pio0;
static uint sm;

static void spi_word(drv_word_t w) { spi_write_blocking(spi0, w.b, DRV_BYTES); }
static void latch(void) {
    pio_sm_exec_wait_blocking(pio, sm, pio_encode_set(pio_pins, 1) | pio_encode_delay(15));
    pio_sm_exec_wait_blocking(pio, sm, pio_encode_set(pio_pins, 0));
}
// Load the selection, queue the all-off word behind it, then let the state machine time the pulse.
static void arm(drv_word_t w)  { spi_word(w); latch(); spi_word(drv_off()); }
static uint32_t finish(void)   { uint32_t h = pio_sm_get_blocking(pio, sm); busy_wait_us(REST_US); return h; }
static uint32_t pulse(drv_word_t w) { arm(w); pio_sm_put_blocking(pio, sm, HOLD_TICKS); return finish(); }

static bool decide(unsigned r, unsigned c, uint32_t h) {
    unsigned shift = (sense_expect_pos(r, c) ^ core_cfg.flip) ? 0 : 1, hits = 0;   // bit 0 = SA_POS, bit 1 = SA_NEG
    for (unsigned i = core_cfg.first; i <= core_cfg.last; i++) hits += (h >> (2 * i + shift)) & 1u;
    return hits >= 2;
}

static void raw_write(unsigned r, unsigned c, bool v) { pulse(drv_select((int)r, (int)c, v)); }
static bool raw_read(unsigned r, unsigned c, uint32_t *h) {
    uint32_t s = pulse(drv_select((int)r, (int)c, false));
    if (h) *h = s;
    bool one = decide(r, c, s);
    if (one) raw_write(r, c, true);
    return one;
}
void core_write_bit(unsigned r, unsigned c, bool v) { leds_blank(true); raw_write(r, c, v); leds_blank(false); }
bool core_read_bit(unsigned r, unsigned c, uint32_t *h) { leds_blank(true); bool v = raw_read(r, c, h); leds_blank(false); return v; }

uint64_t core_read(void) {
    uint64_t v = 0;
    leds_blank(true);
    for (unsigned i = 0; i < 64; i++) if (raw_read(i / 8, i % 8, NULL)) v |= 1ull << i;
    leds_blank(false);
    return v;
}
bool core_write(uint64_t v) {
    leds_blank(true);
    for (unsigned i = 0; i < 64; i++) raw_write(i / 8, i % 8, (v >> i) & 1u);
    leds_blank(false);
    return core_read() == v;
}

float core_vdrv_read(void) {
    uint32_t s = 0;
    adc_select_input(1);
    for (int i = 0; i < 32; i++) s += adc_read();
    return (float)s / 32.0f * 3.3f / 4096.0f * 2.0f;
}
void core_vdrv_set(float v) {
    if (v < 2.0f) v = 2.0f;
    if (v > 4.5f) v = 4.5f;
    float pwm = (4.532f - v) / 0.783f;                       // R2, R3, R4 + R5 around the 0.55 V reference
    pwm_set_gpio_level(PIN_VSET_PWM, (uint16_t)(pwm / 3.3f * (PWM_TOP + 1)));
    sleep_ms(10);
    // The regulator cannot pull VDRV down, so bleed the 107 uF with half-select pulses, which flip nothing
    leds_blank(true);
    for (int i = 0; i < 4000 && core_vdrv_read() > v * 1.02f; i++) pulse(drv_select(i & 7, -1, (i >> 3) & 1));
    leds_blank(false);
    sleep_ms(5);
}

int core_test(void) {
    static const uint64_t pat[4] = { 0xAA55AA55AA55AA55ull, 0x55AA55AA55AA55AAull, ~0ull, 0ull };
    int bad = 0;
    for (int p = 0; p < 4; p++) {
        leds_blank(true);
        for (unsigned i = 0; i < 64; i++) raw_write(i / 8, i % 8, (pat[p] >> i) & 1u);
        leds_blank(false);
        for (int k = 0; k < 2; k++) bad += __builtin_popcountll(core_read() ^ pat[p]);  // the second pass catches bad restores
    }
    return bad;
}

static void cfg_save(void) {
    static uint8_t page[FLASH_PAGE_SIZE];
    memset(page, 0xff, sizeof page);
    memcpy(page, &core_cfg, sizeof core_cfg);
    uint32_t irq = save_and_disable_interrupts();
    flash_range_erase(CFG_OFFSET, FLASH_SECTOR_SIZE);
    flash_range_program(CFG_OFFSET, page, FLASH_PAGE_SIZE);
    restore_interrupts(irq);
}

bool core_calibrate(void (*report)(float, int)) {
    // Too little current never flips a core, too much lets half-selected cores flip. Use the middle of the good range.
    enum { N = 26 };
    float best_mid = 0; int best_len = 0; bool best_flip = false;
    core_cfg_t old = core_cfg;
    for (int f = 0; f < 2; f++) {
        core_cfg.flip = f;
        int run = 0;
        for (int i = 0; i <= N; i++) {
            float v = 2.0f + 0.1f * (float)i;
            int e = 1;
            if (i < N) { core_vdrv_set(v); e = core_test(); if (report) report(v, e); }
            if (e == 0) run++;
            else {
                if (run > best_len) { best_len = run; best_flip = f; best_mid = v - 0.05f * (float)(run + 1); }
                run = 0;
            }
        }
        if (best_len >= 3) break;                            // clear window found: no need to try the other polarity
    }
    if (best_len == 0) { core_cfg = old; core_vdrv_set(core_cfg.vdrv); return false; }
    core_cfg.vdrv = best_mid; core_cfg.flip = best_flip; core_cfg.calibrated = true;
    core_vdrv_set(core_cfg.vdrv);
    cfg_save();
    return true;
}

void core_scope(unsigned r, unsigned c, bool one, uint16_t *out, unsigned n) {
    uint32_t step = clock_get_hz(clk_sys) / 20000000u;       // 50 ns
    leds_blank(true);
    for (unsigned i = 0; i < n; i++) {
        raw_write(r, c, one);
        adc_select_input(0);
        arm(drv_select((int)r, (int)c, false));
        uint32_t irq = save_and_disable_interrupts();
        pio_sm_put_blocking(pio, sm, HOLD_TICKS);
        busy_wait_at_least_cycles(i * step);
        out[i] = adc_read();
        restore_interrupts(irq);
        finish();
    }
    raw_write(r, c, one);
    leds_blank(false);
}

void core_init(void) {
    const core_cfg_t *f = (const core_cfg_t *)(XIP_BASE + CFG_OFFSET);
    if (f->magic == MAGIC) core_cfg = *f;
    else core_cfg = (core_cfg_t){ .magic = MAGIC, .vdrv = 3.1f, .first = 3, .last = 14 };   // about 300 mA per line

    spi_init(spi0, 10 * 1000 * 1000);
    gpio_set_function(PIN_DRV_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_DRV_MOSI, GPIO_FUNC_SPI);

    sm = pio_claim_unused_sm(pio, true);
    uint off = pio_add_program(pio, &core_pulse_program);
    pio_sm_config c = core_pulse_program_get_default_config(off);
    sm_config_set_set_pins(&c, PIN_DRV_RCLK, 2);
    sm_config_set_in_pins(&c, PIN_SA_POS);
    sm_config_set_in_shift(&c, true, false, 32);             // first sample ends up in bits 0-1
    sm_config_set_clkdiv(&c, (float)clock_get_hz(clk_sys) / 100e6f);
    pio_sm_set_pins_with_mask(pio, sm, 0, 3u << PIN_DRV_RCLK);
    pio_sm_set_consecutive_pindirs(pio, sm, PIN_DRV_RCLK, 2, true);
    pio_sm_set_consecutive_pindirs(pio, sm, PIN_SA_POS, 2, false);
    pio_gpio_init(pio, PIN_DRV_RCLK); pio_gpio_init(pio, PIN_PULSE);
    pio_gpio_init(pio, PIN_SA_POS);   pio_gpio_init(pio, PIN_SA_NEG);
    pio_sm_init(pio, sm, off, &c);
    pio_sm_set_enabled(pio, sm, true);
    spi_word(drv_off()); latch();

    adc_init(); adc_gpio_init(PIN_ADC_SENSE); adc_gpio_init(PIN_ADC_VDRV);
    gpio_set_function(PIN_VSET_PWM, GPIO_FUNC_PWM);
    uint s = pwm_gpio_to_slice_num(PIN_VSET_PWM);
    pwm_set_wrap(s, PWM_TOP); pwm_set_enabled(s, true);
    core_vdrv_set(core_cfg.vdrv);
    sleep_ms(50);
}
