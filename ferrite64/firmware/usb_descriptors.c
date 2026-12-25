#include <string.h>
#include "tusb.h"
#include "pico/unique_id.h"
enum { ITF_CDC, ITF_CDC_DATA, ITF_MSC, ITF_TOTAL };
static const tusb_desc_device_t dev = {
    .bLength = sizeof(tusb_desc_device_t), .bDescriptorType = TUSB_DESC_DEVICE, .bcdUSB = 0x0200,
    .bDeviceClass = TUSB_CLASS_MISC, .bDeviceSubClass = MISC_SUBCLASS_COMMON, .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0xCafe, .idProduct = 0x4064,       // TinyUSB test IDs: fine on your own desk, not for a product you sell
    .bcdDevice = 0x0100, .iManufacturer = 1, .iProduct = 2, .iSerialNumber = 3, .bNumConfigurations = 1 };
uint8_t const *tud_descriptor_device_cb(void) { return (uint8_t const *)&dev; }
#define LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN + TUD_MSC_DESC_LEN)
static const uint8_t cfg[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_TOTAL, 0, LEN, 0, 400),
    TUD_CDC_DESCRIPTOR(ITF_CDC, 4, 0x81, 8, 0x02, 0x82, 64),
    TUD_MSC_DESCRIPTOR(ITF_MSC, 5, 0x03, 0x83, 64) };
uint8_t const *tud_descriptor_configuration_cb(uint8_t i) { (void)i; return cfg; }
uint16_t const *tud_descriptor_string_cb(uint8_t i, uint16_t lang) {
    static uint16_t d[33]; static char sn[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
    static const char *const s[] = { 0, "Ferrite64", "Ferrite64 core memory", sn, "Ferrite64 console", "Ferrite64 drive" };
    (void)lang;
    unsigned n = 0;
    if (i == 0) { d[1] = 0x0409; n = 1; }
    else {
        if (i >= sizeof s / sizeof *s) return NULL;
        if (i == 3) pico_get_unique_board_id_string(sn, sizeof sn);
        for (n = 0; s[i][n] && n < 32; n++) d[1 + n] = (uint8_t)s[i][n];
    }
    d[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * n + 2));
    return d;
}
