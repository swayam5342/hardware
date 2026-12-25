// Add your own: write a function that fills cube.v, then list it in EFFECTS at the bottom.
#include "effects.h"
#include "font.h"
#include <math.h>
#include <stdlib.h>

char cubeText[64] = "HELLO CUBE16";
static float rnd() { return rand() / (float)RAND_MAX; }

// Shades every LED from a formula. f(x, y, z, t) returns 0..1.
template <class F> static void shade(float t, F f) {
  for (int z = 0; z < N; z++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) cube.set(x, y, z, (int)(f((float)x, (float)y, (float)z, t) * 255));
}

static void wave(float t, bool) {
  shade(t, [](float x, float y, float z, float t) {
    float h = 7.5f + 5 * sinf(hypotf(x - 7.5f, y - 7.5f) * 0.55f - t * 3);
    return fmaxf(0, 1 - fabsf(z - h) * 0.8f);
  });
}
static void plasma(float t, bool) {
  shade(t, [](float x, float y, float z, float t) {
    float s = sinf(x * 0.5f + t) + sinf(y * 0.45f - t * 1.3f) + sinf(z * 0.5f + t * 0.7f) + sinf((x + y + z) * 0.3f + t);
    s = fmaxf(0, s * 0.35f); return fminf(1, s * s);
  });
}
static void ball(float t, bool) {
  float r = 5 + 2 * sinf(t * 2), cx = 7.5f + 2 * sinf(t * 0.9f), cy = 7.5f + 2 * cosf(t * 1.1f);
  shade(t, [=](float x, float y, float z, float) {
    float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy) + (z - 7.5f) * (z - 7.5f));
    return fmaxf(0, 1 - fabsf(d - r));
  });
}
static void rain(float t, bool first) {
  static float px[60], py[60], pz[60], v[60], last;
  if (first) { last = t; for (int i = 0; i < 60; i++) { px[i] = rand() % 16; py[i] = rand() % 16; pz[i] = rnd() * 24; v[i] = 9 + rnd() * 9; } }
  float dt = fminf(0.1f, t - last); last = t;
  cube.clear();
  for (int i = 0; i < 60; i++) {
    pz[i] -= v[i] * dt;
    if (pz[i] < -3) { px[i] = rand() % 16; py[i] = rand() % 16; pz[i] = 16 + rnd() * 6; }
    for (int k = 0; k < 3; k++) cube.add((int)px[i], (int)py[i], (int)floorf(pz[i]) + k, 255 >> k);
  }
}
static void spinCube(float t, bool) {
  cube.clear();
  float a = t * 0.9f, b = t * 0.6f, s = 5.5f;
  auto pt = [&](float x, float y, float z, float *o) {
    float x1 = x * cosf(a) - y * sinf(a), y1 = x * sinf(a) + y * cosf(a);
    o[0] = x1; o[1] = y1 * cosf(b) - z * sinf(b); o[2] = y1 * sinf(b) + z * cosf(b);
  };
  for (int e = 0; e < 12; e++) {
    int ax = e / 4, u = e & 1 ? 1 : -1, w = e & 2 ? 1 : -1;
    for (float k = -1; k <= 1.001f; k += 0.08f) {
      float c[3], o[3]; c[ax] = k * s; c[(ax + 1) % 3] = u * s; c[(ax + 2) % 3] = w * s;
      pt(c[0], c[1], c[2], o);
      cube.set((int)lroundf(o[0] + 7.5f), (int)lroundf(o[1] + 7.5f), (int)lroundf(o[2] + 7.5f), 255);
    }
  }
}
static void fireworks(float t, bool first) {
  struct P { float x, y, z, vx, vy, vz, life; };
  static P p[160]; static float last, nextAt;
  if (first) { memset(p, 0, sizeof p); last = t; nextAt = t; }
  float dt = fminf(0.1f, t - last); last = t;
  if (t >= nextAt) {
    nextAt = t + 0.9f + rnd();
    float x = 4 + rnd() * 8, y = 4 + rnd() * 8, z = 8 + rnd() * 5; int n = 0;
    for (auto &q : p) if (q.life <= 0 && n < 70) {
      float a = rnd() * 6.283f, c = rnd() * 2 - 1, s = sqrtf(1 - c * c), v = 6 + rnd() * 3;
      q = {x, y, z, v * s * cosf(a), v * s * sinf(a), v * c, 1.0f}; n++;
    }
  }
  cube.fade(190);
  for (auto &q : p) if (q.life > 0) {
    q.life -= dt * 0.8f; q.vz -= 9 * dt; q.x += q.vx * dt; q.y += q.vy * dt; q.z += q.vz * dt;
    if (q.life > 0) cube.add((int)lroundf(q.x), (int)lroundf(q.y), (int)lroundf(q.z), (int)(255 * q.life));
  }
}
static void text(float t, bool) {
  cube.clear();
  int len = strlen(cubeText), total = len * 12 + 16, off = (int)(t * 11) % total;
  for (int x = 0; x < N; x++) {
    int c = off + x - 16; if (c < 0 || c >= len * 12) continue;
    char ch = cubeText[c / 12]; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch < 32 || ch > 90) ch = ' ';
    int col = (c % 12) / 2; if (col > 4) continue;
    uint8_t bits = FONT5X7[ch - 32][col];
    for (int r = 0; r < 14; r++) if (bits >> (r / 2) & 1) for (int y = 6; y < 9; y++) cube.set(x, y, 14 - r, y == 8 ? 255 : 90);
  }
}
static void life(float t, bool first) {
  static uint8_t a[N][N][N], b[N][N][N]; static float nextAt; static int age;
  if (first || age > 60) { for (auto &p : a) for (auto &q : p) for (auto &c : q) c = rnd() < 0.18f; age = 0; nextAt = t; }
  if (t >= nextAt) {
    nextAt = t + 0.18f; age++;
    for (int z = 0; z < N; z++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
      int n = 0;
      for (int k = -1; k < 2; k++) for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) n += a[(z + k) & 15][(y + j) & 15][(x + i) & 15];
      n -= a[z][y][x]; b[z][y][x] = a[z][y][x] ? (n == 4 || n == 5) : n == 5;
    }
    memcpy(a, b, sizeof a);
  }
  cube.fade(200);
  for (int z = 0; z < N; z++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (a[z][y][x]) cube.set(x, y, z, 255);
}
// Lights one layer, then one row, then one column at a time: use it to find bad solder joints.
static void solderTest(float t, bool) {
  cube.clear(); int s = (int)(t * 4) % 48, k = s & 15;
  for (int a = 0; a < N; a++) for (int b = 0; b < N; b++) s < 16 ? cube.set(a, b, k) : s < 32 ? cube.set(a, k, b) : cube.set(k, a, b);
}

struct Effect { const char *name; void (*draw)(float, bool); };
static const Effect EFFECTS[] = {{"Wave", wave}, {"Text", text}, {"Rain", rain}, {"Spinning cube", spinCube}, {"Fireworks", fireworks},
                                 {"Plasma", plasma}, {"Ball", ball}, {"Life", life}, {"Solder test", solderTest}};
int effectCount() { return sizeof EFFECTS / sizeof *EFFECTS; }
const char *effectName(int i) { return EFFECTS[i].name; }
void runEffect(int i, float t, bool first) { EFFECTS[i].draw(t, first); }
