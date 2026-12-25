// CUBE16 settings - change these, then upload.
#pragma once
// The cube makes its own Wi-Fi network. Join it and open http://192.168.4.1
#define AP_NAME      "CUBE16"
#define AP_PASSWORD  "ledcube16"      // at least 8 characters
// Optional: also join your home Wi-Fi (leave empty to skip). The address is printed on the serial monitor.
#define WIFI_NAME     ""
#define WIFI_PASSWORD ""
#define UDP_PORT     1616
#define START_BRIGHTNESS 255          // 0-255
#define SECONDS_PER_EFFECT 20         // 0 = stay on one effect until the MODE button is pressed
