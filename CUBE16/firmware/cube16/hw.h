// Everything that touches the chip lives here. Pin numbers match the CUBE16 rev A board.
#pragma once
#include <stdint.h>
constexpr int PIN_MOSI = 11, PIN_SCK = 12, PIN_MISO = 13, PIN_LE = 14, PIN_OE_N = 21;
constexpr int PIN_LAYER[4] = {38, 39, 40, 41};
constexpr int PIN_LAYER_EN_N = 42, PIN_BUTTON = 4, PIN_STATUS = 15;

#ifndef CUBE_HOST_TEST
#include <Arduino.h>
#include <SPI.h>
#include "driver/gptimer.h"
#include "esp_rom_sys.h"
#include "hal/gpio_ll.h"
#include "soc/spi_struct.h"
#define FAST IRAM_ATTR
#define FASTDATA DRAM_ATTR
static inline __attribute__((always_inline)) void hwPin(int pin, int level) { gpio_ll_set_level(&GPIO, (gpio_num_t)pin, level); }
static inline __attribute__((always_inline)) void hwDelayUs(uint32_t us) { esp_rom_delay_us(us); }
// Start a 256-bit transfer from the SPI FIFO and return at once.
static inline __attribute__((always_inline)) void hwSpiStart(const uint32_t *w) {
  for (int i = 0; i < 8; i++) GPSPI2.data_buf[i] = w[i];
  GPSPI2.ms_dlen.ms_data_bitlen = 255;
  GPSPI2.cmd.update = 1;
  while (GPSPI2.cmd.update) {}
  GPSPI2.cmd.usr = 1;
}
static inline __attribute__((always_inline)) void hwSpiWait() { while (GPSPI2.cmd.usr) {} }
#else
#define FAST
#define FASTDATA
void hwPin(int pin, int level);
void hwDelayUs(uint32_t us);
void hwSpiStart(const uint32_t *w);
void hwSpiWait();
#endif
