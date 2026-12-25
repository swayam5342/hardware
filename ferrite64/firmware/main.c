// Ferrite64: 64 bits of core memory that show up as a USB drive and a serial console.
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bsp/board_api.h"
#include "pico/stdlib.h"
#include "tusb.h"
#include "coremem.h"
#include "disk.h"
#include "leds.h"
#include "pins.h"

static uint64_t mem;                 // last known contents of the cores
static int preview = -1;             // picture on show but not stored yet
static const uint64_t pics[] = {     // row 0 is the low byte, column 0 the low bit
    0xAA55AA55AA55AA55ull,           // checkerboard
    0x00183C7EFFFF6600ull,           // heart
    0x3C4299A581A5423Cull,           // smiley
    0x0000000000000000ull, 0xFFFFFFFFFFFFFFFFull };
#define NPICS ((int)(sizeof pics / sizeof *pics))

static void say(const char *f, ...) {
    char b[160]; va_list a; va_start(a, f); int n = vsnprintf(b, sizeof b, f, a); va_end(a);
    if (n > (int)sizeof b - 1) n = sizeof b - 1;
    for (int i = 0; i < n && tud_cdc_connected();) { i += (int)tud_cdc_write(b + i, (uint32_t)(n - i)); tud_cdc_write_flush(); tud_task(); }
}
static void adopt(uint64_t v) { mem = v; preview = -1; leds_show(v); disk_set(v); }
static void store(uint64_t v) {
    bool ok = core_write(v);
    adopt(core_read());
    say(ok ? "stored\r\n" : "verify failed: run 'cal', then 'test'\r\n");
}
static void cal_line(float v, int e) { say("VDRV %.1f V  %3d errors%s\r\n", (double)v, e, e ? "" : "  <- good"); }
static void calibrate(void) {
    uint64_t keep = core_read();
    bool ok = core_calibrate(cal_line);
    if (ok) say("using %.2f V, about %d mA per line\r\n", (double)core_cfg.vdrv, (int)(core_cfg.vdrv / 10.4f * 1000.0f));
    else    say("no working drive level found: check the wires with 'scope'\r\n");
    store(keep);
}
static void show(void) {
    for (int r = 0; r < 8; r++) {
        say("R%d  ", r);
        for (int c = 0; c < 8; c++) say("%c ", (mem >> (8 * r + c)) & 1 ? '1' : '.');
        unsigned b = (unsigned)(mem >> (8 * r)) & 0xff; say("  %02X %c\r\n", b, isprint((int)b) ? (int)b : ' ');
    }
}
static void command(char *s) {
    char *arg = strchr(s, ' '); if (arg) *arg++ = 0; else arg = s + strlen(s);
    if (!strcmp(s, "read")) { adopt(core_read()); show(); }
    else if (!strcmp(s, "write")) {
        char *end; uint64_t v = strtoull(arg, &end, 16);
        if (end == arg) say("write needs up to 16 hex digits; the last two are row 0\r\n"); else store(v);
    }
    else if (!strcmp(s, "text")) { uint64_t v = 0; memcpy(&v, arg, strnlen(arg, 8)); store(v); }
    else if (!strcmp(s, "test")) { uint64_t k = core_read(); int e = core_test(); say("%d errors in 512 bit reads\r\n", e); store(k); }
    else if (!strcmp(s, "cal")) calibrate();
    else if (!strcmp(s, "v")) { if (*arg) core_vdrv_set((float)atof(arg)); say("VDRV %.2f V\r\n", (double)core_vdrv_read()); }
    else if (!strcmp(s, "scope")) {
        int r = 0, c = 0; static uint16_t one[60], zero[60];
        if (sscanf(arg, "%d %d", &r, &c) != 2 || r < 0 || r > 7 || c < 0 || c > 7) { say("scope ROW COL\r\n"); return; }
        core_scope((unsigned)r, (unsigned)c, true, one, 60); core_scope((unsigned)r, (unsigned)c, false, zero, 60);
        say("ns,mV_reading_1,mV_reading_0\r\n");
        for (int i = 0; i < 60; i++) say("%d,%d,%d\r\n", i * 50, one[i] * 3300 / 4096, zero[i] * 3300 / 4096);
        core_write_bit((unsigned)r, (unsigned)c, (mem >> (8 * r + c)) & 1);
    }
    else if (*s) say("read | write HEX | text ABCDEFGH | test | cal | v [VOLTS] | scope ROW COL\r\n");
}
static void console(void) {
    static char line[64]; static unsigned n;
    while (tud_cdc_available()) {
        int ch = tud_cdc_read_char();
        if (ch == '\r' || ch == '\n') { if (n) { say("\r\n"); line[n] = 0; n = 0; command(line); say("> "); } }
        else if ((ch == 8 || ch == 127) && n) { n--; say("\b \b"); }
        else if (ch >= 32 && ch < 127 && n < sizeof line - 1) { line[n++] = (char)ch; say("%c", ch); }
    }
}
static bool pressed(uint pin, uint8_t *st) {           // debounced falling edge, called every 5 ms
    *st = (uint8_t)(*st << 1 | gpio_get(pin)); return *st == 0xF0;
}
int main(void) {
    for (uint p = PIN_BTN_MODE; p <= PIN_BTN_SET; p++) { gpio_init(p); gpio_pull_up(p); }
    leds_init(); core_init();
    sleep_ms(5);
    if (!gpio_get(PIN_BTN_MODE) && !gpio_get(PIN_BTN_SET)) core_calibrate(NULL);   // hold both buttons at power-up
    adopt(core_read());                                // the cores kept their state while the power was off
    board_init(); tud_init(0);
    uint8_t m = 0xff, s = 0xff; absolute_time_t t = get_absolute_time();
    for (;;) {
        tud_task(); console();
        uint64_t v;
        if (disk_take(&v)) { core_write(v); mem = core_read(); preview = -1; leds_show(mem); if (mem != v) disk_set(mem); }
        if (absolute_time_diff_us(t, get_absolute_time()) < 5000) continue;
        t = get_absolute_time();
        if (pressed(PIN_BTN_MODE, &m)) {               // step through pictures; one step past the last shows the memory again
            preview = preview + 1 >= NPICS ? -1 : preview + 1;
            leds_show(preview < 0 ? mem : pics[preview]);
        }
        if (pressed(PIN_BTN_SET, &s)) { if (preview >= 0) store(pics[preview]); else adopt(core_read()); }
    }
}
