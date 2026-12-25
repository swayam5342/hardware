// CUBE16 display engine: 4096 LEDs, 64 brightness steps, about 118 full refreshes a second.
//   x: 0 = left  .. 15 = right      (X0..X15 on the board)
//   y: 0 = back  .. 15 = front      (Y0..Y15; the electronics strip is at the front)
//   z: 0 = bottom layer .. 15 = top (L0..L15)
#pragma once
#include <stdint.h>
#include <string.h>
constexpr int N = 16, PLANES = 6;

class Cube {
 public:
  uint8_t v[N][N][N];                       // v[z][y][x], 0-255
  void begin();                             // starts the refresh timer
  bool selfTest();                          // sends a pattern through all 16 drivers and reads it back
  void clear() { memset(v, 0, sizeof v); }
  void set(int x, int y, int z, int b = 255) {
    if ((unsigned)x < N && (unsigned)y < N && (unsigned)z < N) v[z][y][x] = b < 0 ? 0 : b > 255 ? 255 : b;
  }
  void add(int x, int y, int z, int b) {
    if ((unsigned)x < N && (unsigned)y < N && (unsigned)z < N) { int q = v[z][y][x] + b; v[z][y][x] = q > 255 ? 255 : q; }
  }
  void fade(int keep) { uint8_t *p = &v[0][0][0]; for (int i = 0; i < N * N * N; i++) p[i] = p[i] * keep >> 8; }
  void brightness(uint8_t b);               // overall brightness 0-255
  void show();                              // displays v; waits for the end of the current refresh
  void encode(int buffer);                  // v -> bit planes
};
extern Cube cube;
uint32_t cubeRefreshStep();                 // called by the timer; returns microseconds until the next call
