/* Snowflake LED earring: ATtiny1616, 30 LEDs as 6 arms x 5 rings, one CR1220.
 *
 * Press           next animation (0 tours all of them)
 * Double press    brightness: full, half, quarter
 * Hold 1 s        off (deep sleep); any press wakes it
 * Left alone      off by itself after AUTO_OFF_MIN minutes
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include "scan.h"
#include "anim.h"

#ifndef AUTO_OFF_MIN
#define AUTO_OFF_MIN 180UL
#endif
#define FRAMES_PER_S 50UL

static volatile uint8_t shown;            /* index of the buffer on display */
static volatile uint8_t swap_ready;       /* the other buffer is complete */
static volatile uint8_t ticks;            /* refresh counter, 100 Hz */

/* One interrupt per slot. Everything urgent comes first: all LEDs dark (so none can ghost while the
 * three ports change), the new pin states, then the length of the NEXT slot, which TCA0 takes over
 * from PERBUF at the next overflow. */
ISR(TCA0_OVF_vect)
{
    static const slot_t *p = plane[0], *end = plane[0] + SLOTS;
    const slot_t *s = p;

    VPORTA.OUT = DARK_A; VPORTB.OUT = DARK_B; VPORTC.OUT = DARK_C;   /* arms high, rings low */
    VPORTA.OUT = s->a;   VPORTB.OUT = s->b;   VPORTC.OUT = s->c;
    TCA0.SINGLE.PERBUF = s->next;
    TCA0.SINGLE.INTFLAGS = TCA_SINGLE_OVF_bm;
    if (++s == end) {                     /* refresh finished */
        uint8_t n = shown;
        if (swap_ready) { shown = n ^= 1; swap_ready = 0; }
        s = n ? plane[1] : plane[0];
        end = s + SLOTS;
        ticks++;
    }
    p = s;
}

ISR(PORTA_PORT_vect) { VPORTA.INTFLAGS = 0xFF; }          /* only has to wake the chip */

static void leds_on(void)
{
    TCA0.SINGLE.PER = LSB_TICKS - 1;
    TCA0.SINGLE.INTCTRL = TCA_SINGLE_OVF_bm;
    TCA0.SINGLE.CTRLA = TCA_SINGLE_CLKSEL_DIV1_gc | TCA_SINGLE_ENABLE_bm;
}

static void deep_sleep(void)
{
    TCA0.SINGLE.CTRLA = 0;
    VPORTA.OUT = 0; VPORTB.OUT = 0; VPORTC.OUT = 0;       /* no voltage across any LED */
    cli();
    VPORTA.INTFLAGS = 0xFF;
    PORTA.PIN6CTRL = PORT_PULLUPEN_bm | PORT_ISC_FALLING_gc;  /* PA6 is fully asynchronous */
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    if (VPORTA.IN & (1 << BTN_bp)) { sei(); sleep_cpu(); }    /* sei takes effect after sleep_cpu */
    sei();
    sleep_disable();
    PORTA.PIN6CTRL = PORT_PULLUPEN_bm;
    leds_on();
}

int main(void)
{
    _PROTECTED_WRITE(CLKCTRL.MCLKCTRLB, CLKCTRL_PDIV_4X_gc | CLKCTRL_PEN_bm);

    static const pins_t arm_pin[ARMS] = ARM_PINS, ring_pin[RINGS] = RING_PINS;
    pins_t out = { 0, 0, 0 };
    for (uint8_t i = 0; i < ARMS; i++)  { out.a |= arm_pin[i].a;  out.b |= arm_pin[i].b;  out.c |= arm_pin[i].c; }
    for (uint8_t i = 0; i < RINGS; i++) { out.a |= ring_pin[i].a; out.b |= ring_pin[i].b; out.c |= ring_pin[i].c; }
    /* spare pins must not float; PA0 is left alone for UPDI */
    for (uint8_t i = 1; i < 8; i++)
        if (!(out.a & (1 << i)) && i != BTN_bp) (&PORTA.PIN0CTRL)[i] = PORT_ISC_INPUT_DISABLE_gc;
    for (uint8_t i = 0; i < 6; i++)
        if (!(out.b & (1 << i))) (&PORTB.PIN0CTRL)[i] = PORT_ISC_INPUT_DISABLE_gc;
    PORTA.PIN6CTRL = PORT_PULLUPEN_bm;
    VPORTA.DIR = out.a; VPORTB.DIR = out.b; VPORTC.DIR = out.c;

    static const uint8_t dims[3] = { 255, 180, 127 };     /* about 1, 1/2 and 1/4 of the light */
    uint8_t mode = 0, dim = 0, last = 0, wait = 0, held = 0, clicks = 0, ignore = 0;
    uint16_t t = 0;
    uint32_t left = AUTO_OFF_MIN * 60 * FRAMES_PER_S;

    for (uint8_t b = 0; b < 2; b++) scan_build(plane[b], level, 0);
    leds_on();
    sei();
    for (;;) {
        /* idle until two refreshes have gone by and the last frame is on display */
        set_sleep_mode(SLEEP_MODE_IDLE);
        while ((uint8_t)(ticks - last) < 100 / FRAMES_PER_S || swap_ready) sleep_mode();
        last = ticks;

        anim_frame(mode, t++);
        scan_build(plane[shown ^ 1], level, dims[dim]);
        swap_ready = 1;

        /* button, sampled every 20 ms, which is slower than its bounce */
        uint8_t off = 0;
        if (!(VPORTA.IN & (1 << BTN_bp))) {
            left = AUTO_OFF_MIN * 60 * FRAMES_PER_S;
            if (held < 255) held++;
            if (held == FRAMES_PER_S && !ignore) off = 1;
        } else {
            if (held && held < FRAMES_PER_S && !ignore) { clicks++; wait = 15; }
            held = 0; ignore = 0;
        }
        if (wait && !--wait) {                            /* 0.3 s after the last click */
            if (clicks == 1) { mode = (mode + 1) % MODES; t = 0; }
            else dim = (dim + 1) % 3;
            clicks = 0;
        }
        if (!--left) off = 1;
        if (off) {
            /* go dark, wait for the finger to leave, then sleep */
            TCA0.SINGLE.CTRLA = 0;
            VPORTA.OUT = 0; VPORTB.OUT = 0; VPORTC.OUT = 0;
            for (uint16_t n = 0; n < 20000; )             /* about 50 ms of released button */
                if (VPORTA.IN & (1 << BTN_bp)) n++; else n = 0;
            deep_sleep();
            held = clicks = wait = 0; ignore = 1;         /* the waking press does nothing else */
            left = AUTO_OFF_MIN * 60 * FRAMES_PER_S;
            last = ticks;
        }
    }
}
