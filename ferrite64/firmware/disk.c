// A small FAT12 drive in RAM. Its file CORE.BIN is the 8 bytes held in the cores.
#include "disk.h"
#include <string.h>
#include "tusb.h"
#include "pico/stdlib.h"
#define SEC 512
#define N   128                     // 64 KB volume: boot, 1 FAT, 1 root directory sector, 125 data clusters
static uint8_t d[N][SEC];
static uint64_t shown;
static bool ready, changed;
static absolute_time_t last_write;
static bool dirty;

static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void fat_set(unsigned c, unsigned v) {
    uint8_t *p = &d[1][c * 3 / 2];
    if (c & 1) { p[0] = (uint8_t)((p[0] & 0x0f) | (v << 4)); p[1] = (uint8_t)(v >> 4); }
    else       { p[0] = (uint8_t)v; p[1] = (uint8_t)((p[1] & 0xf0) | ((v >> 8) & 0x0f)); }
}
static void entry(unsigned i, const char *name, uint8_t attr, unsigned cluster, uint32_t size) {
    uint8_t *e = &d[2][32 * i];
    memcpy(e, name, 11); e[11] = attr; put16(e + 22, 0x6000); put16(e + 24, 0x5D98);   // 24 Dec 2026, 12:00
    put16(e + 26, cluster); put16(e + 28, size); put16(e + 30, size >> 16);
}
static void format(uint64_t v) {
    static const char readme[] =
        "CORE.BIN is 8 bytes stored in 64 hand-woven ferrite cores.\r\n"
        "Row r of the LEDs is byte r, column c is bit c. Overwrite the file to change the cores.\r\n";
    memset(d, 0, sizeof d);
    static const uint8_t boot[] = { 0xEB, 0x3C, 0x90, 'M','S','D','O','S','5','.','0', 0x00,0x02, 1, 1,0, 1, 16,0, N,0, 0xF8, 1,0, 1,0, 1,0,
        0,0,0,0, 0,0,0,0, 0x80, 0, 0x29, 0x64,0x64,0x64,0x64, 'F','E','R','R','I','T','E','6','4',' ',' ', 'F','A','T','1','2',' ',' ',' ' };
    memcpy(d[0], boot, sizeof boot); d[0][510] = 0x55; d[0][511] = 0xAA;
    fat_set(0, 0xFF8); fat_set(1, 0xFFF); fat_set(2, 0xFFF); fat_set(3, 0xFFF);
    entry(0, "FERRITE64  ", 0x08, 0, 0);
    entry(1, "CORE    BIN", 0x20, 2, 8);
    entry(2, "README  TXT", 0x21, 3, sizeof readme - 1);
    memcpy(d[3], &v, 8); memcpy(d[4], readme, sizeof readme - 1);
}
void disk_set(uint64_t v) {
    if (ready && v == shown) return;
    format(v); shown = v; dirty = false; changed = ready; ready = true;
}
bool disk_take(uint64_t *v) {
    // Editors save in several steps (new cluster, rename, FAT update), so wait for half a second of quiet
    if (!dirty || absolute_time_diff_us(last_write, get_absolute_time()) < 500000) return false;
    dirty = false;
    for (unsigned i = 0; i < 16; i++) {
        const uint8_t *e = &d[2][32 * i];
        if (memcmp(e, "CORE    BIN", 11) || (e[11] & 0x18)) continue;
        unsigned c = e[26] | e[27] << 8; uint32_t size = e[28] | e[29] << 8 | (uint32_t)e[30] << 16 | (uint32_t)e[31] << 24;
        uint64_t x = 0;
        if (size && (c < 2 || c - 2 + 3 >= N)) return false;
        if (size) memcpy(&x, d[c - 2 + 3], size < 8 ? size : 8);   // short files are padded with zeros
        if (x == shown) return false;
        shown = x; *v = x; return true;
    }
    return false;
}
void tud_msc_inquiry_cb(uint8_t lun, uint8_t v[8], uint8_t p[16], uint8_t r[4]) {
    (void)lun; memcpy(v, "Ferrite ", 8); memcpy(p, "Core memory 64b ", 16); memcpy(r, "1.0 ", 4);
}
bool tud_msc_test_unit_ready_cb(uint8_t lun) {
    if (!ready) { tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x3A, 0); return false; }
    if (changed) { changed = false; tud_msc_set_sense(lun, SCSI_SENSE_UNIT_ATTENTION, 0x28, 0); return false; }
    return true;
}
void tud_msc_capacity_cb(uint8_t lun, uint32_t *n, uint16_t *s) { (void)lun; *n = N; *s = SEC; }
bool tud_msc_start_stop_cb(uint8_t lun, uint8_t p, bool start, bool eject) { (void)lun; (void)p; (void)start; (void)eject; return true; }
int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t off, void *b, uint32_t n) {
    (void)lun; if (lba >= N || lba * SEC + off + n > sizeof d) return -1; memcpy(b, &d[lba][0] + off, n); return (int32_t)n;
}
int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t off, uint8_t *b, uint32_t n) {
    (void)lun; if (lba >= N || lba * SEC + off + n > sizeof d) return -1;
    memcpy(&d[lba][0] + off, b, n); dirty = true; last_write = get_absolute_time(); return (int32_t)n;
}
int32_t tud_msc_scsi_cb(uint8_t lun, uint8_t const c[16], void *b, uint16_t n) {
    (void)b; (void)n; (void)c; tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0); return -1;
}
