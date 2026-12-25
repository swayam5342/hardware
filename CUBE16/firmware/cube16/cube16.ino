/*  CUBE16 firmware for the ESP32-S3 on the CUBE16 rev A board.
    Arduino IDE: install "esp32 by Espressif Systems" 3.x, choose board "ESP32S3 Dev Module",
    set "USB CDC On Boot: Enabled" and "Flash Size: 16MB", then upload over the USB-C port.

    Ways to put things on the cube:
      1. Built-in effects - MODE button steps through them. Add your own in effects.cpp.
      2. Web page - join Wi-Fi "CUBE16", open http://192.168.4.1 and write a pattern in the browser.
      3. From a computer - tools/cube_send.py sends frames over Wi-Fi (UDP) or USB.              */
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include "config.h"
#include "cube.h"
#include "effects.h"
#include "hw.h"
#include "web_page.h"

void cubePins();
static WebServer server(80);
static WiFiUDP udp;
static int effect = 0;
static bool firstFrame = true, streaming = false;
static uint32_t effectStart, lastStream;

static void selectEffect(int i) { effect = (i + effectCount()) % effectCount(); effectStart = millis(); firstFrame = true; streaming = false; cube.clear(); }
static void gotStream() { streaming = true; lastStream = millis(); }

// One frame as text: 4096 characters, '0' (off) to 'o' (full), x fastest, then y, then z.
static void handleFrame() {
  const String &s = server.arg("plain");
  if (s.length() != 4096) { server.send(400, "text/plain", "need 4096 characters"); return; }
  uint8_t *p = &cube.v[0][0][0];
  for (int i = 0; i < 4096; i++) { int q = s[i] - '0'; p[i] = q <= 0 ? 0 : q >= 63 ? 255 : q * 4; }
  gotStream(); cube.show(); server.send(204);
}

static void pollUdp() {                     // four packets a frame: 'C' 'U' part flags + 1024 bytes
  static uint8_t buf[1028];
  while (int n = udp.parsePacket()) {
    n = udp.read(buf, sizeof buf);
    if (n != 1028 || buf[0] != 'C' || buf[1] != 'U' || buf[2] > 3) continue;
    memcpy(&cube.v[0][0][0] + buf[2] * 1024, buf + 4, 1024);
    gotStream();
    if (buf[2] == 3) cube.show();
  }
}

static void pollUsb() {                     // "CUBE" then 4096 bytes
  static int got = 0; static const char HEAD[] = "CUBE";
  while (Serial.available()) {
    int c = Serial.read();
    if (got < 4) { got = c == HEAD[got] ? got + 1 : c == 'C'; continue; }
    (&cube.v[0][0][0])[got - 4] = c;
    if (++got == 4100) { got = 0; gotStream(); cube.show(); return; }
  }
}

void setup() {
  cubePins();                               // LEDs off before anything else
  Serial.setRxBufferSize(8192);
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_STATUS, OUTPUT);
  bool ok = cube.selfTest();
  Serial.println(ok ? "Driver chain OK: all 16 chips answered" : "Driver chain FAILED: check U10-U25, U2 and R84");
  cube.brightness(START_BRIGHTNESS);
  cube.clear();
  cube.begin();

  WiFi.mode(strlen(WIFI_NAME) ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(AP_NAME, AP_PASSWORD);
  if (strlen(WIFI_NAME)) WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  server.on("/", [] { server.send_P(200, "text/html", WEB_PAGE); });
  server.on("/frame", HTTP_POST, handleFrame);
  server.on("/effects", [] { String s = "["; for (int i = 0; i < effectCount(); i++) s += String(i ? "," : "") + "\"" + effectName(i) + "\""; server.send(200, "application/json", s + "]"); });
  server.on("/set", [] {
    if (server.hasArg("effect")) selectEffect(server.arg("effect").toInt());
    if (server.hasArg("brightness")) cube.brightness(constrain(server.arg("brightness").toInt(), 0, 255));
    if (server.hasArg("text")) { strlcpy(cubeText, server.arg("text").c_str(), sizeof cubeText); selectEffect(1); }
    server.send(204);
  });
  server.begin();
  udp.begin(UDP_PORT);
  selectEffect(0);
}

void loop() {
  static bool wasDown = false, told = false;
  bool down = !digitalRead(PIN_BUTTON);
  if (down && !wasDown) selectEffect(effect + 1);
  wasDown = down;
  digitalWrite(PIN_STATUS, millis() / 500 & 1);
  if (!told && WiFi.status() == WL_CONNECTED) { told = true; Serial.print("Home Wi-Fi address: http://"); Serial.println(WiFi.localIP()); }

  server.handleClient();
  pollUdp();
  pollUsb();
  if (streaming && millis() - lastStream > 3000) selectEffect(effect);
  if (!streaming) {
    float t = (millis() - effectStart) / 1000.0f;
    if (SECONDS_PER_EFFECT && t > SECONDS_PER_EFFECT) { int next = (effect + 1) % (effectCount() - 1); selectEffect(next); t = 0; }   // skips the solder test
    runEffect(effect, t, firstFrame);
    firstFrame = false;
    cube.show();
    delay(12);
  } else delay(1);
}
