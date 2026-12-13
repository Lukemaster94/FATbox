// FATbox-Simulator: Touch-Attrappe. Der Testablauf setzt g_simTouch* in Bildschirmkoordinaten;
// getPoint() liefert passende Rohwerte für die Standard-Kalibrierung (200..3700 / 240..3800).
#pragma once
#include <deque>
#include "Arduino.h"
#include "SPI.h"

extern bool g_simTouch;
extern int16_t g_simTouchX, g_simTouchY;

struct SimRawTap {
  int16_t rx, ry;
  uint32_t holdStart = 0;
  bool started = false;
};
extern std::deque<SimRawTap> g_simRawTaps;

struct TS_Point {
  int16_t x, y, z;
};

class XPT2046_Touchscreen {
 public:
  XPT2046_Touchscreen(uint8_t, uint8_t = 255) {}
  bool begin(SPIClass&) { return true; }
  bool begin() { return true; }
  void setRotation(uint8_t) {}
  bool touched() {
    while (!g_simRawTaps.empty() && g_simRawTaps.front().started &&
           g_simMs - g_simRawTaps.front().holdStart >= 290) {
      g_simRawTaps.pop_front();
    }
    if (!g_simRawTaps.empty()) {
      auto& t = g_simRawTaps.front();
      if (!t.started) {
        t.started = true;
        t.holdStart = g_simMs;
      }
      return g_simMs - t.holdStart < 120;
    }
    return g_simTouch;
  }
  TS_Point getPoint() {
    if (!g_simRawTaps.empty()) {
      return {g_simRawTaps.front().rx, g_simRawTaps.front().ry, 1000};
    }
    return {(int16_t)(200 + (int32_t)g_simTouchX * 3500 / 320),
            (int16_t)(240 + (int32_t)g_simTouchY * 3560 / 240), 1000};
  }
};
