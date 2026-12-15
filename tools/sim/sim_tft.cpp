// FATbox-Simulator: Software-Renderer (TFT_eSPI-Teilmenge) und globale Attrappen
#include <deque>

#include "Arduino.h"
#include "LittleFS.h"
#include "TFT_eSPI.h"
#include "WiFi.h"
#include "XPT2046_Touchscreen.h"
#include "esp_now.h"
#include "esp_wifi.h"

#include <Fonts/Font16.h>
#include <Fonts/glcdfont.c>

// ---- globale Attrappen ----
uint32_t g_simMs = 0;
uint8_t g_simKanal = 6;
uint32_t g_simTonHz = 0, g_simTonDuty = 0, g_simHelligkeit = 255;
SimSerial Serial;
SimEsp ESP;
SimWiFi WiFi;
SimLittleFS LittleFS;
bool g_simTouch = false;
int16_t g_simTouchX = 0, g_simTouchY = 0;
std::deque<SimRawTap> g_simRawTaps;
esp_now_recv_cb_t g_simRecvCb = nullptr;
std::vector<std::vector<uint8_t>> g_simSent;

uint32_t esp_random() { return 0x1234u * (g_simMs + 7); }

struct SimQueue {
  int itemSize;
  int len;
  std::deque<std::vector<uint8_t>> items;
};
QueueHandle_t xQueueCreate(int len, int itemSize) { return new SimQueue{itemSize, len, {}}; }
int xQueueSend(QueueHandle_t q, const void* item, int) {
  if ((int)q->items.size() >= q->len) return pdFALSE;
  const uint8_t* p = (const uint8_t*)item;
  q->items.emplace_back(p, p + q->itemSize);
  return pdTRUE;
}
int xQueueReceive(QueueHandle_t q, void* out, int) {
  if (q->items.empty()) return pdFALSE;
  memcpy(out, q->items.front().data(), q->itemSize);
  q->items.pop_front();
  return pdTRUE;
}

// ---- Renderer ----
void TFT_eSPI::drawPixel(int32_t x, int32_t y, uint32_t c) {
  if (x < 0 || y < 0 || x >= W || y >= H) return;
  fb[y * W + x] = (uint16_t)c;
}

void TFT_eSPI::fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) {
  for (int32_t j = y; j < y + h; j++)
    for (int32_t i = x; i < x + w; i++) drawPixel(i, j, c);
}

void TFT_eSPI::drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) {
  drawFastHLine(x, y, w, c);
  drawFastHLine(x, y + h - 1, w, c);
  drawFastVLine(x, y, h, c);
  drawFastVLine(x + w - 1, y, h, c);
}

void TFT_eSPI::drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t c) {
  int32_t dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int32_t dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy;
  while (true) {
    drawPixel(x0, y0, c);
    if (x0 == x1 && y0 == y1) break;
    int32_t e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

bool TFT_eSPI::inRoundRect(int32_t px, int32_t py, int32_t x, int32_t y, int32_t w, int32_t h,
                           int32_t r) {
  if (px < x || py < y || px >= x + w || py >= y + h) return false;
  int32_t cx = px < x + r ? x + r : (px >= x + w - r ? x + w - r - 1 : px);
  int32_t cy = py < y + r ? y + r : (py >= y + h - r ? y + h - r - 1 : py);
  int32_t dx = px - cx, dy = py - cy;
  return dx * dx + dy * dy <= r * r;
}

void TFT_eSPI::fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c) {
  for (int32_t j = y; j < y + h; j++)
    for (int32_t i = x; i < x + w; i++)
      if (inRoundRect(i, j, x, y, w, h, r)) drawPixel(i, j, c);
}

void TFT_eSPI::drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c) {
  for (int32_t j = y; j < y + h; j++)
    for (int32_t i = x; i < x + w; i++)
      if (inRoundRect(i, j, x, y, w, h, r) &&
          !inRoundRect(i, j, x + 1, y + 1, w - 2, h - 2, r > 0 ? r - 1 : 0))
        drawPixel(i, j, c);
}

void TFT_eSPI::fillCircle(int32_t x, int32_t y, int32_t r, uint32_t c) {
  for (int32_t j = -r; j <= r; j++)
    for (int32_t i = -r; i <= r; i++)
      if (i * i + j * j <= r * r + r) drawPixel(x + i, y + j, c);
}

void TFT_eSPI::drawCircle(int32_t x, int32_t y, int32_t r, uint32_t c) {
  for (int32_t j = -r; j <= r; j++)
    for (int32_t i = -r; i <= r; i++) {
      int32_t d = i * i + j * j;
      if (d <= r * r + r && d > (r - 1) * (r - 1) + (r - 1)) drawPixel(x + i, y + j, c);
    }
}

void TFT_eSPI::fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                            uint32_t c) {
  int32_t minX = std::min({x0, x1, x2}), maxX = std::max({x0, x1, x2});
  int32_t minY = std::min({y0, y1, y2}), maxY = std::max({y0, y1, y2});
  auto edge = [](int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t px, int32_t py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
  };
  for (int32_t y = minY; y <= maxY; y++)
    for (int32_t x = minX; x <= maxX; x++) {
      int32_t a = edge(x0, y0, x1, y1, x, y), b = edge(x1, y1, x2, y2, x, y),
              d = edge(x2, y2, x0, y0, x, y);
      if ((a >= 0 && b >= 0 && d >= 0) || (a <= 0 && b <= 0 && d <= 0)) drawPixel(x, y, c);
    }
}

void TFT_eSPI::setFreeFont(const GFXfont* f) {
  gfx = f;
  font = 1;
  glyphAb = glyphBb = 0;
  if (!f) return;
  for (uint16_t c = 0; c < f->last - f->first; c++) {
    const GFXglyph& g = f->glyph[c];
    int ab = -g.yOffset;
    if (ab > glyphAb) glyphAb = ab;
    int bb = g.height - ab;
    if (bb > glyphBb) glyphBb = bb;
  }
}

int16_t TFT_eSPI::fontHeight() {
  if (gfx) return gfx->yAdvance;
  return font == 2 ? chr_hgt_f16 : 8;
}

int16_t TFT_eSPI::textWidth(const char* s) {
  int32_t w = 0;
  if (gfx) {
    for (const char* p = s; *p; p++) {
      uint8_t c = *p;
      if (c < gfx->first || c > gfx->last) continue;
      const GFXglyph& g = gfx->glyph[c - gfx->first];
      if (p[1]) w += g.xAdvance;
      else w += g.xOffset + g.width;
    }
  } else if (font == 2) {
    for (const char* p = s; *p; p++) {
      uint8_t c = *p;
      w += (c > 31 && c < 128) ? widtbl_f16[c - 32] : widtbl_f16[0];
    }
  } else {
    w = 6 * strlen(s);
  }
  return w;
}

int16_t TFT_eSPI::drawString(const char* s, int32_t x, int32_t y) {
  int32_t cw = textWidth(s);
  int32_t ch;
  if (gfx) {
    ch = glyphAb;
    y += ch;
    if (datum == BL_DATUM || datum == BC_DATUM || datum == BR_DATUM) ch += glyphBb;
  } else {
    ch = fontHeight();
  }
  switch (datum) {
    case TC_DATUM: x -= cw / 2; break;
    case TR_DATUM: x -= cw; break;
    case ML_DATUM: y -= ch / 2; break;
    case MC_DATUM: x -= cw / 2; y -= ch / 2; break;
    case MR_DATUM: x -= cw; y -= ch / 2; break;
    case BL_DATUM: y -= ch; break;
    case BC_DATUM: x -= cw / 2; y -= ch; break;
    case BR_DATUM: x -= cw; y -= ch; break;
    default: break;
  }

  for (const char* p = s; *p; p++) {
    uint8_t c = *p;
    if (gfx) {
      if (c < gfx->first || c > gfx->last) continue;
      const GFXglyph& g = gfx->glyph[c - gfx->first];
      const uint8_t* bm = gfx->bitmap + g.bitmapOffset;
      uint8_t bits = 0, bit = 0;
      for (int yy = 0; yy < g.height; yy++)
        for (int xx = 0; xx < g.width; xx++) {
          if (!(bit++ & 7)) bits = *bm++;
          if (bits & 0x80) drawPixel(x + g.xOffset + xx, y + g.yOffset + yy, fg);
          bits <<= 1;
        }
      x += g.xAdvance;
    } else if (font == 2) {
      if (c < 32 || c > 127) c = 32;
      int width = widtbl_f16[c - 32];
      const uint8_t* bm = chrtbl_f16[c - 32];
      int wb = (width + 6) / 8;
      if (fg != bg) fillRect(x, y, width, chr_hgt_f16, bg);
      for (int i = 0; i < chr_hgt_f16; i++)
        for (int k = 0; k < wb; k++) {
          uint8_t line = bm[wb * i + k];
          for (int b = 0; b < 8; b++)
            if (line & (0x80 >> b)) drawPixel(x + k * 8 + b, y + i, fg);
        }
      x += width;
    } else {
      for (int i = 0; i < 6; i++) {
        uint8_t line = i < 5 ? ::font[c * 5 + i] : 0;
        for (int j = 0; j < 8; j++) {
          if (line & 1) drawPixel(x + i, y + j, fg);
          else if (fg != bg) drawPixel(x + i, y + j, bg);
          line >>= 1;
        }
      }
      x += 6;
    }
  }
  return cw;
}

bool TFT_eSPI::savePPM(const char* path) const {
  FILE* f = fopen(path, "wb");
  if (!f) return false;
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  for (int i = 0; i < W * H; i++) {
    uint16_t c = fb[i];
    uint8_t rgb[3] = {(uint8_t)(((c >> 11) & 0x1F) * 255 / 31), (uint8_t)(((c >> 5) & 0x3F) * 255 / 63),
                      (uint8_t)((c & 0x1F) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  return true;
}
