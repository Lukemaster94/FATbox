// FATbox-Simulator: WLAN-Attrappe
#pragma once
#include "Arduino.h"

#define WIFI_STA 1
#define WIFI_AP 2
#define WIFI_AP_STA 3
#define WIFI_POWER_13dBm 52
#define WIFI_POWER_19_5dBm 78

struct IPAddress {
  String toString() const { return "192.168.4.1"; }
};

struct SimWiFi {
  void mode(int) {}
  void disconnect() {}
  void setSleep(bool) {}
  void setTxPower(int) {}
  void persistent(bool) {}
  void setAutoReconnect(bool) {}
  bool softAP(const char*, const char* = nullptr, int = 1) { return true; }
  IPAddress softAPIP() const { return {}; }
  void macAddress(uint8_t* m) const {
    const uint8_t x[6] = {0x24, 0x6F, 0x28, 0x1A, 0x2B, 0x3C};
    memcpy(m, x, 6);
  }
  String macAddress() const { return "24:6F:28:1A:2B:3C"; }
  String softAPmacAddress() const { return "24:6F:28:1A:2B:3D"; }
};
extern SimWiFi WiFi;
