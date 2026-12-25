#include "leds.h"
#include "pins.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/sync.h"

static volatile uint64_t frame;
static volatile bool blank;
static repeating_timer_t timer;

static bool scan(repeating_timer_t *t) {
    static unsigned row;
    (void)t;
    if (blank) return true;
    row = (row + 1) & 7;
    // U9 (rows) sits behind U8 (columns), so the row byte goes first
    uint8_t w[2] = { (uint8_t)(1u << row), (uint8_t)(frame >> (8 * row)) };
    gpio_put(PIN_LED_OE_N, 1);
    spi_write_blocking(spi1, w, 2);
    gpio_put(PIN_LED_RCLK, 1); busy_wait_us(1); gpio_put(PIN_LED_RCLK, 0);
    gpio_put(PIN_LED_OE_N, 0);
    return true;
}
void leds_show(uint64_t bits) { uint32_t s = save_and_disable_interrupts(); frame = bits; restore_interrupts(s); }
void leds_blank(bool on) {
    blank = on;
    if (on) gpio_put(PIN_LED_OE_N, 1);   // the next scan step turns the matrix back on
}
void leds_init(void) {
    gpio_init(PIN_LED_OE_N); gpio_put(PIN_LED_OE_N, 1); gpio_set_dir(PIN_LED_OE_N, GPIO_OUT);
    gpio_init(PIN_LED_RCLK); gpio_set_dir(PIN_LED_RCLK, GPIO_OUT);
    spi_init(spi1, 8 * 1000 * 1000);
    gpio_set_function(PIN_LED_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_LED_MOSI, GPIO_FUNC_SPI);
    add_repeating_timer_us(-1000, scan, NULL, &timer);   // 1 ms per row, 125 Hz refresh
}
