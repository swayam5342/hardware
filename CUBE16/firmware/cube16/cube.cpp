#include "cube.h"
#include "cube_map.h"
#include "hw.h"
#include <math.h>

Cube cube;

// Each layer is lit for 8, 16, 32, 64, 128 and 256 us in turn; adding those up gives 64 brightness steps.
static constexpr uint32_t UNIT_US = 8, MIN_SLOT_US = 20;   // a 256-bit transfer needs 16 us at 16 MHz
static FASTDATA uint32_t planes[2][N][PLANES][8];
static volatile uint8_t front = 0;
static volatile bool swapWanted = false;
static uint8_t level[256];
static int layerNow = 0, planeNow = 0;

FAST uint32_t cubeRefreshStep() {
  const int l = layerNow, p = planeNow;
  hwPin(PIN_OE_N, 1);                       // LEDs off while anything changes
  hwSpiWait();
  if (p == 0) {
    hwPin(PIN_LAYER_EN_N, 1);               // all layers off
    hwDelayUs(1);
    for (int i = 0; i < 4; i++) hwPin(PIN_LAYER[i], l >> i & 1);
  }
  hwPin(PIN_LE, 1);                         // move the shifted data to the outputs
  hwPin(PIN_LE, 0);
  if (p == 0) {
    hwPin(PIN_LAYER_EN_N, 0);
    hwDelayUs(2);                           // let the layer transistor turn fully on
  }
  hwPin(PIN_OE_N, 0);

  if (++planeNow == PLANES) {
    planeNow = 0;
    if (++layerNow == N) {
      layerNow = 0;
      if (swapWanted) { front ^= 1; swapWanted = false; }
    }
  }
  hwSpiStart(planes[front][layerNow][planeNow]);   // load the next slot while this one is lit

  const uint32_t lit = UNIT_US << p, setup = p == 0 ? 4 : 1;
  if (lit < MIN_SLOT_US) {
    hwDelayUs(lit);
    hwPin(PIN_OE_N, 1);
    return MIN_SLOT_US + setup;
  }
  return lit + setup;
}

void Cube::brightness(uint8_t b) {
  for (int i = 0; i < 256; i++) {
    float f = powf(i / 255.0f, 2.2f) * b / 255.0f * 63.0f;
    int q = (int)(f + 0.5f);
    level[i] = (i > 20 && b > 40 && q == 0) ? 1 : q;
  }
}

void Cube::encode(int buf) {
  memset(planes[buf], 0, sizeof planes[buf]);
  for (int z = 0; z < N; z++)
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        const uint8_t q = level[v[z][y][x]];
        if (!q) continue;
        const uint8_t pos = COLUMN_POS[y][x];
        for (int p = 0; p < PLANES; p++)
          if (q >> p & 1) reinterpret_cast<uint8_t *>(planes[buf][z][p])[pos >> 3] |= 0x80 >> (pos & 7);
      }
}

#ifndef CUBE_HOST_TEST
static SPIClass bus(FSPI);
static bool IRAM_ATTR onAlarm(gptimer_handle_t t, const gptimer_alarm_event_data_t *e, void *) {
  static gptimer_alarm_config_t next = {};
  next.alarm_count = e->alarm_value + cubeRefreshStep();
  gptimer_set_alarm_action(t, &next);
  return false;
}

bool Cube::selfTest() {                     // call before begin()
  uint8_t out[64] = {0}, in[64];
  for (int i = 0; i < 32; i++) out[i] = 0xA5 ^ (i * 29);
  bus.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  bus.transferBytes(out, in, 64);
  bus.endTransaction();
  return memcmp(out, in + 32, 32) == 0;
}

void Cube::begin() {
  bus.beginTransaction(SPISettings(16000000, MSBFIRST, SPI_MODE0));   // keep the bus for the refresh engine
  uint32_t zero[8] = {0};
  bus.writeBytes((uint8_t *)zero, 32);
  gptimer_handle_t t;
  gptimer_config_t cfg = {};
  cfg.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  cfg.direction = GPTIMER_COUNT_UP;
  cfg.resolution_hz = 1000000;
  ESP_ERROR_CHECK(gptimer_new_timer(&cfg, &t));
  gptimer_event_callbacks_t cb = {};
  cb.on_alarm = onAlarm;
  ESP_ERROR_CHECK(gptimer_register_event_callbacks(t, &cb, nullptr));
  ESP_ERROR_CHECK(gptimer_enable(t));
  gptimer_alarm_config_t first = {};
  first.alarm_count = 1000;
  ESP_ERROR_CHECK(gptimer_set_alarm_action(t, &first));
  ESP_ERROR_CHECK(gptimer_start(t));
}

void cubePins() {                           // call first in setup()
  digitalWrite(PIN_OE_N, 1); pinMode(PIN_OE_N, OUTPUT); digitalWrite(PIN_OE_N, 1);
  pinMode(PIN_LAYER_EN_N, OUTPUT); digitalWrite(PIN_LAYER_EN_N, 1);
  pinMode(PIN_LE, OUTPUT); digitalWrite(PIN_LE, 0);
  for (int p : PIN_LAYER) { pinMode(p, OUTPUT); digitalWrite(p, 0); }
  bus.begin(PIN_SCK, PIN_MISO, PIN_MOSI, -1);
}

void Cube::show() {
  while (swapWanted) delay(1);
  encode(front ^ 1);
  swapWanted = true;
  while (swapWanted) delay(1);
}
#else
void Cube::show() { encode(front ^ 1); swapWanted = true; }
#endif
