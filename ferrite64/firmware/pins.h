// GPIO assignment, matches the Ferrite64 rev A schematic
#pragma once
#define PIN_DRV_SCK   2   // SPI0, 40-bit half-bridge word
#define PIN_DRV_MOSI  3
#define PIN_DRV_RCLK  4   // PIO: latches the word (keep next to PULSE)
#define PIN_PULSE     5   // PIO: rising edge enables the drivers through the hardware one-shot
#define PIN_LED_SCK   10  // SPI1, row byte then column byte
#define PIN_LED_MOSI  11
#define PIN_LED_RCLK  12
#define PIN_LED_OE_N  13
#define PIN_SA_POS    14  // window comparator outputs (keep adjacent)
#define PIN_SA_NEG    15
#define PIN_VSET_PWM  16
#define PIN_BTN_MODE  17
#define PIN_BTN_SET   18
#define PIN_ADC_SENSE 26  // ADC0
#define PIN_ADC_VDRV  27  // ADC1, VDRV / 2
