// FATbox-Simulator: Software-Display mit der TFT_eSPI-Schnittstelle (Teilmenge).
// Zeichnet in einen 320x240-Framebuffer und nutzt die echten Schriftdaten aus TFT_eSPI.
#pragma once

#include "Arduino.h"

#ifndef LOAD_GFXFF
#define LOAD_GFXFF 1
#endif
#include <Fonts/GFXFF/gfxfont.h>

#define TFT_BL 21

#define TFT_BLACK  0x0000
#define TFT_WHITE  0xFFFF
#define TFT_RED    0xF800
#define TFT_GREEN  0x07E0
#define TFT_BLUE   0x001F
#define TFT_YELLOW 0xFFE0

#define TL_DATUM 0
#define TC_DATUM 1
#define TR_DATUM 2
#define ML_DATUM 3
#define MC_DATUM 4
#define MR_DATUM 5
#define BL_DATUM 6
#define BC_DATUM 7
#define BR_DATUM 8

class TFT_eSPI {
 public:
  static constexpr int W = 320, H = 240;

  void init() {}
  void setRotation(uint8_t r) { rot = r; }
  uint8_t getRotation() const { return rot; }
  void invertDisplay(bool) {}

  void drawPixel(int32_t x, int32_t y, uint32_t c);
  void fillScreen(uint32_t c) { fillRect(0, 0, W, H, c); }
  void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c);
  void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c);
  void drawFastHLine(int32_t x, int32_t y, int32_t w, uint32_t c) { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int32_t x, int32_t y, int32_t h, uint32_t c) { fillRect(x, y, 1, h, c); }
  void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t c);
  void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c);
  void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c);
  void fillCircle(int32_t x, int32_t y, int32_t r, uint32_t c);
  void drawCircle(int32_t x, int32_t y, int32_t r, uint32_t c);
  void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                    uint32_t c);

  void setTextColor(uint16_t c) { fg = bg = c; }
  void setTextColor(uint16_t c, uint16_t b, bool = false) { fg = c; bg = b; }
  void setTextDatum(uint8_t d) { datum = d; }
  void setFreeFont(const GFXfont* f);
  void setTextFont(uint8_t f) { gfx = nullptr; font = f; }

  int16_t drawString(const char* s, int32_t x, int32_t y);
  int16_t drawString(const String& s, int32_t x, int32_t y) { return drawString(s.c_str(), x, y); }
  int16_t textWidth(const char* s);
  int16_t textWidth(const String& s) { return textWidth(s.c_str()); }
  int16_t fontHeight();

  bool savePPM(const char* path) const;
  uint16_t pixel(int x, int y) const { return fb[y * W + x]; }
  const uint16_t* buffer() const { return fb; }  // Web-Version: Bild ins Canvas kopieren

 private:
  uint16_t fb[W * H] = {};
  uint16_t fg = TFT_WHITE, bg = TFT_BLACK;
  uint8_t datum = TL_DATUM;
  uint8_t font = 1;
  const GFXfont* gfx = nullptr;
  int glyphAb = 0, glyphBb = 0;
  uint8_t rot = 1;
  bool inRoundRect(int32_t px, int32_t py, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r);
};
