// FATbox – gemeinsame Implementierung (Funk, Display, Touch, Ton, LED, UI)
#include "fatbox.h"

#include <Preferences.h>
#include <SPI.h>
#include <WiFi.h>
#include <XPT2046_Touchscreen.h>
#include <esp_now.h>
#include <esp_wifi.h>
#ifndef FATBOX_SIM
#include <esp_timer.h>
#endif
#include <esp_system.h>
#if __has_include(<esp_core_dump.h>)
#include <esp_core_dump.h>
#define FATBOX_COREDUMP 1
#endif

// ===========================================================================
//  Protokoll
// ===========================================================================
namespace Proto {

void fillHeader(Header& h, PktType type, uint16_t seq) {
  h.magic = MAGIC;
  h.version = VERSION;
  h.netId = FATBOX_NET_ID;
  h.type = type;
  h.seq = seq;
}

bool checkHeader(const uint8_t* data, int len, PktType& type) {
  if (len < (int)sizeof(Header)) return false;
  Header h;
  memcpy(&h, data, sizeof(h));
  if (h.magic != MAGIC || h.version != VERSION || h.netId != FATBOX_NET_ID) return false;
  type = (PktType)h.type;
  switch (type) {
    case PKT_STATE: return len == sizeof(StatePkt);
    case PKT_CMD:   return len == sizeof(CmdPkt);
    case PKT_HELLO: return len == sizeof(HelloPkt);
  }
  return false;
}

}  // namespace Proto

// ===========================================================================
//  Funk (ESP-NOW)
// ===========================================================================
namespace Link {

static QueueHandle_t rxQueue = nullptr;
static const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

Stats stats;
static uint8_t aktKanal = FATBOX_CHANNEL;

static void onReceive(const uint8_t* mac, const uint8_t* data, int len) {
  stats.rx++;
  if (!rxQueue || len <= 0 || len > MAX_PKT) return;
  RxItem item;
  memcpy(item.mac, mac, 6);
  item.len = (uint8_t)len;
  memcpy(item.data, data, len);
  xQueueSend(rxQueue, &item, 0);
}

void setChannel(uint8_t ch) {
  aktKanal = ch;
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
}

uint8_t channel() {
  uint8_t ch = 0;
  wifi_second_chan_t sec;
  if (esp_wifi_get_channel(&ch, &sec) == ESP_OK && ch) aktKanal = ch;
  return aktKanal;
}

bool begin(bool zentrale) {
  if (!zentrale) {
    // Station ohne Verbindung: zunächst auf den Standardkanal der Zentrale legen.
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    setChannel(FATBOX_CHANNEL);
  }
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  // Volle Sendeleistung für eine stabile Funkverbindung. Falls ein CYD an einem schwachen
  // USB-Port neu startet (Brownout), mit -DFATBOX_TX_POWER=WIFI_POWER_13dBm bauen.
  WiFi.setTxPower(FATBOX_TX_POWER);

  rxQueue = xQueueCreate(16, sizeof(RxItem));
  if (esp_now_init() != ESP_OK) {
    Serial.println(F("[link] esp_now_init fehlgeschlagen"));
    return false;
  }
  esp_now_register_recv_cb(onReceive);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, 6);
  peer.channel = 0;  // aktueller Kanal
  // Zentrale läuft im Modus AP+STA; gesendet wird über die STA-Schnittstelle auf dem AP-Kanal.
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  esp_err_t e = esp_now_add_peer(&peer);
  if (e != ESP_OK) {
    Serial.printf("[link] esp_now_add_peer fehlgeschlagen (%d)\n", e);
    return false;
  }
  Serial.printf("[link] ESP-NOW bereit, Kanal %d, Netz-ID %d, MAC %s\n", channel(), FATBOX_NET_ID,
                WiFi.macAddress().c_str());
  return true;
}

bool send(const void* data, size_t len) {
  esp_err_t e = esp_now_send(BROADCAST, (const uint8_t*)data, len);
  if (e == ESP_OK) {
    stats.tx++;
    return true;
  }
  if (stats.txFehler++ < 5) Serial.printf("[link] esp_now_send Fehler %d\n", e);
  return false;
}

bool receive(RxItem& out) {
  if (!rxQueue) return false;
  return xQueueReceive(rxQueue, &out, 0) == pdTRUE;
}

}  // namespace Link

// ===========================================================================
//  Display & Touch
// ===========================================================================
TFT_eSPI tft;

namespace Screen {

static SPIClass touchSpi(VSPI);
static XPT2046_Touchscreen ts(PIN_TOUCH_CS, PIN_TOUCH_IRQ);

// Rohwerte des Touch-Controllers an den Bildschirmrändern (Standardwerte für das CYD)
static int16_t calX0 = 200, calX1 = 3700, calY0 = 240, calY1 = 3800;

static constexpr uint8_t BL_CHANNEL = 4;   // eigener LEDC-Timer (Ton nutzt Kanal 0)

static bool     isDown = false;
static constexpr uint32_t TOUCH_LOSLASSEN_MS = 120;
static uint32_t downSince = 0, lastPoll = 0, lastTouch = 0;
static int16_t  lastX = 0, lastY = 0;

// Bildlage: 1 = Standard, 3 = um 180 Grad gedreht (z. B. FBF im Gehäuse, damit die
// USB-Buchse zur Seitenwand zeigt). Der Touch-Controller bleibt immer in Lage 1, die
// Kalibrierung bildet Rohwerte direkt auf Bildschirmkoordinaten ab.
#ifndef FATBOX_ROTATION
#define FATBOX_ROTATION 1
#endif
static_assert(FATBOX_ROTATION == 1 || FATBOX_ROTATION == 3, "FATBOX_ROTATION muss 1 oder 3 sein");
static uint8_t aktRotation = FATBOX_ROTATION;

uint8_t rotation() { return aktRotation; }

static void mirrorCalibration() {
  int16_t t = calX0; calX0 = calX1; calX1 = t;
  t = calY0; calY0 = calY1; calY1 = t;
}

static void loadRotation() {
  Preferences p;
  p.begin("fatbox", true);
  uint8_t r = p.getUChar("rot", FATBOX_ROTATION);
  p.end();
  aktRotation = (r == 1 || r == 3) ? r : FATBOX_ROTATION;
}

static void saveRotation() {
  Preferences p;
  p.begin("fatbox", false);
  p.putUChar("rot", aktRotation);
  p.end();
}

static void loadCalibration() {
  Preferences p;
  p.begin("fatbox", true);
  calX0 = 200; calX1 = 3700; calY0 = 240; calY1 = 3800;
  uint8_t calRot = 1;
  if (p.isKey("cx0")) {
    calX0 = p.getShort("cx0", calX0);
    calX1 = p.getShort("cx1", calX1);
    calY0 = p.getShort("cy0", calY0);
    calY1 = p.getShort("cy1", calY1);
    calRot = p.getUChar("crot", 1);
    Serial.printf("[touch] Kalibrierung geladen: x %d..%d  y %d..%d\n", calX0, calX1, calY0, calY1);
  }
  p.end();
  // Kalibrierung stammt aus der anderen Bildlage (oder von vor dieser Einstellung = Lage 1):
  // um 180 Grad gedreht heißt beide Achsen gespiegelt.
  if (calRot != aktRotation) {
    mirrorCalibration();
    Serial.printf("[touch] Kalibrierung auf Bildlage %d umgerechnet\n", aktRotation);
  }
}

// Farbinvertierung: manche CYD-Panels zeigen die Farben vertauscht (weiß statt schwarz).
#ifdef TFT_INVERSION_ON
static constexpr bool INV_BASIS = true;
#else
static constexpr bool INV_BASIS = false;
#endif
static bool invFlip = false;

static void applyInversion() { tft.invertDisplay(INV_BASIS ^ invFlip); }

// Blasse Farben (rot wirkt rosa, grau wirkt hellblau): Viele CYDs mit ILI9341 zeigen nach der
// Initialisierung eine flache Gammakurve. Gammakurve erneut auswählen (erst 2, dann 1) stellt
// den vollen Kontrast her. Abschaltbar mit -DFATBOX_GAMMA_FIX=0.
#ifndef FATBOX_GAMMA_FIX
#define FATBOX_GAMMA_FIX 1
#endif
static void applyGamma() {
#if FATBOX_GAMMA_FIX && (defined(ILI9341_DRIVER) || defined(ILI9341_2_DRIVER))
  tft.writecommand(0x26);  // ILI9341 GAMSET
  tft.writedata(2);
  delay(120);
  tft.writecommand(0x26);
  tft.writedata(1);
#endif
}

static void loadInversion() {
  Preferences p;
  p.begin("fatbox", true);
  invFlip = p.getBool("inv", false);
  p.end();
}

static void saveInversion() {
  Preferences p;
  p.begin("fatbox", false);
  p.putBool("inv", invFlip);
  p.end();
}

static void saveCalibration() {
  Preferences p;
  p.begin("fatbox", false);
  p.putShort("cx0", calX0);
  p.putShort("cx1", calX1);
  p.putShort("cy0", calY0);
  p.putShort("cy1", calY1);
  p.putUChar("crot", aktRotation);
  p.end();
}

static void mapPoint(const TS_Point& p, int16_t& x, int16_t& y) {
  long mx = map(p.x, calX0, calX1, 0, SCREEN_W);
  long my = map(p.y, calY0, calY1, 0, SCREEN_H);
  x = (int16_t)constrain(mx, 0, SCREEN_W - 1);
  y = (int16_t)constrain(my, 0, SCREEN_H - 1);
}

void setBrightness(uint8_t percent) {
  percent = constrain(percent, 5, 100);
  ledcWrite(BL_CHANNEL, (uint32_t)percent * 255 / 100);
}

uint32_t lastTouchMs() { return lastTouch; }

static void drawCross(int16_t x, int16_t y, uint16_t c) {
  tft.drawLine(x - 12, y, x + 12, y, c);
  tft.drawLine(x, y - 12, x, y + 12, c);
  tft.drawCircle(x, y, 6, c);
}

static bool sampleRaw(int16_t& rx, int16_t& ry) {
  // warten bis berührt, dann mitteln, dann warten bis losgelassen
  while (!ts.touched()) delay(5);
  delay(60);
  long sx = 0, sy = 0;
  int n = 0;
  while (ts.touched() && n < 24) {
    TS_Point p = ts.getPoint();
    sx += p.x;
    sy += p.y;
    n++;
    delay(8);
  }
  uint32_t t = millis();
  while (millis() - t < 150) {
    if (ts.touched()) t = millis();
    delay(5);
  }
  if (n < 4) return false;
  rx = sx / n;
  ry = sy / n;
  return true;
}

void calibrate() {
  const int16_t px[2] = {24, SCREEN_W - 24};
  const int16_t py[2] = {24, SCREEN_H - 24};
  int16_t rx[2], ry[2];

  for (int i = 0; i < 2; i++) {
    bool ok = false;
    while (!ok) {
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.setFreeFont(&FreeSans9pt7b);
      tft.setTextDatum(MC_DATUM);
      tft.drawString("Touch-Kalibrierung", SCREEN_W / 2, SCREEN_H / 2 - 14);
      tft.drawString("Kreuz genau antippen", SCREEN_W / 2, SCREEN_H / 2 + 12);
      drawCross(px[i], py[i], TFT_YELLOW);
      ok = sampleRaw(rx[i], ry[i]);
    }
  }

  // Lineare Extrapolation auf die Bildschirmränder
  float sx = float(rx[1] - rx[0]) / float(px[1] - px[0]);
  float sy = float(ry[1] - ry[0]) / float(py[1] - py[0]);
  calX0 = rx[0] - sx * px[0];
  calX1 = rx[1] + sx * (SCREEN_W - px[1]);
  calY0 = ry[0] - sy * py[0];
  calY1 = ry[1] + sy * (SCREEN_H - py[1]);
  saveCalibration();
  Serial.printf("[touch] Neue Kalibrierung: x %d..%d  y %d..%d\n", calX0, calX1, calY0, calY1);

  tft.fillScreen(TFT_BLACK);
  tft.drawString("Kalibrierung gespeichert", SCREEN_W / 2, SCREEN_H / 2);
  delay(800);

  // Farbtest: Hintergrund muss schwarz, linke Fläche grün, rechte rot sein.
  for (;;) {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setFreeFont(&FreeSans9pt7b);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Farbtest: Ist der Hintergrund", SCREEN_W / 2, 30);
    tft.drawString("SCHWARZ, links GRUEN, rechts ROT?", SCREEN_W / 2, 54);
    tft.fillRoundRect(16, 90, 136, 120, 10, TFT_GREEN);
    tft.fillRoundRect(SCREEN_W - 152, 90, 136, 120, 10, TFT_RED);
    tft.setFreeFont(&FreeSansBold12pt7b);
    tft.setTextColor(TFT_BLACK, TFT_GREEN);
    tft.drawString("JA", 84, 150);
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.drawString("NEIN", SCREEN_W - 84, 150);

    int16_t rx, ry;
    if (!sampleRaw(rx, ry)) continue;
    TS_Point tp;
    tp.x = rx;
    tp.y = ry;
    int16_t x, y;
    mapPoint(tp, x, y);
    if (x < SCREEN_W / 2) break;  // JA
    invFlip = !invFlip;           // NEIN: umschalten und erneut fragen
    applyInversion();
  }
  saveInversion();
  Serial.printf("[tft] Farbinvertierung: %s\n", (INV_BASIS ^ invFlip) ? "an" : "aus");

  // Bildlage: 1 = normal, 3 = um 180 Grad gedreht (z. B. FBF im Gehäuse)
  for (;;) {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setFreeFont(&FreeSans9pt7b);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Bildlage: Steht dieser Text", SCREEN_W / 2, 30);
    tft.drawString("aufrecht und richtig herum?", SCREEN_W / 2, 54);
    tft.fillRoundRect(16, 90, 136, 120, 10, TFT_GREEN);
    tft.fillRoundRect(SCREEN_W - 152, 90, 136, 120, 10, TFT_RED);
    tft.setFreeFont(&FreeSansBold12pt7b);
    tft.setTextColor(TFT_BLACK, TFT_GREEN);
    tft.drawString("JA", 84, 150);
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.drawString("DREHEN", SCREEN_W - 84, 138);
    tft.setFreeFont(&FreeSans9pt7b);
    tft.drawString("180 Grad", SCREEN_W - 84, 168);

    int16_t rx, ry;
    if (!sampleRaw(rx, ry)) continue;
    TS_Point tp;
    tp.x = rx;
    tp.y = ry;
    int16_t x, y;
    mapPoint(tp, x, y);
    if (x < SCREEN_W / 2) break;  // JA
    aktRotation = (aktRotation == 1) ? 3 : 1;
    mirrorCalibration();
    tft.setRotation(aktRotation);
  }
  saveRotation();
  saveCalibration();
  Serial.printf("[tft] Bildlage: %u (%s)\n", aktRotation, aktRotation == 3 ? "180 Grad gedreht" : "normal");
  tft.setFreeFont(&FreeSans9pt7b);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
}

// Nach einem Absturz: gespeicherten Core-Dump auswerten und Adressen anzeigen,
// damit der Fehler ohne PC eingegrenzt werden kann (Foto vom Bildschirm genügt).
static void zeigeAbsturz() {
#ifdef FATBOX_COREDUMP
  if (esp_core_dump_image_check() != ESP_OK) return;
  static esp_core_dump_summary_t sum;
  if (esp_core_dump_get_summary(&sum) != ESP_OK) {
    esp_core_dump_image_erase();
    return;
  }
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString("ABSTURZ-BERICHT  (bitte fotografieren)", 6, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  char z[64];
  snprintf(z, sizeof z, "v%s  Task: %s", FATBOX_VERSION, sum.exc_task);
  tft.drawString(z, 6, 26);
  snprintf(z, sizeof z, "PC %08lX  Cause %lu  Addr %08lX", (unsigned long)sum.exc_pc,
           (unsigned long)sum.ex_info.exc_cause, (unsigned long)sum.ex_info.exc_vaddr);
  tft.drawString(z, 6, 44);
  snprintf(z, sizeof z, "ELF %.16s", (const char*)sum.app_elf_sha256);
  tft.drawString(z, 6, 62);
  tft.drawString("Backtrace:", 6, 84);
  Serial.printf("[crash] Task %s PC 0x%08lX cause %lu vaddr 0x%08lX elf %s\n[crash] Backtrace:",
                sum.exc_task, (unsigned long)sum.exc_pc, (unsigned long)sum.ex_info.exc_cause,
                (unsigned long)sum.ex_info.exc_vaddr, (const char*)sum.app_elf_sha256);
  uint32_t n = sum.exc_bt_info.depth > 16 ? 16 : sum.exc_bt_info.depth;
  for (uint32_t i = 0; i < n; i++) {
    snprintf(z, sizeof z, "%08lX", (unsigned long)sum.exc_bt_info.bt[i]);
    tft.drawString(z, 6 + (i % 4) * 78, 102 + (i / 4) * 18);
    Serial.printf(" 0x%08lX", (unsigned long)sum.exc_bt_info.bt[i]);
  }
  Serial.println();
  tft.setTextColor(Ui::C_DIM, TFT_BLACK);
  tft.drawString("Beruehren = weiter", 6, SCREEN_H - 20);
  esp_core_dump_image_erase();
  uint32_t t0 = millis();
  while (millis() - t0 < 60000 && !ts.touched()) delay(20);
  while (ts.touched()) delay(20);
#endif
}

void begin(const char* title, const char* subtitle) {
  tft.init();
  loadRotation();
  tft.setRotation(aktRotation);
  applyGamma();
  loadInversion();
  applyInversion();
  tft.fillScreen(TFT_BLACK);

  ledcSetup(BL_CHANNEL, 20000, 8);  // 20 kHz: nicht hörbar, koppelt nicht in den Lautsprecher
  ledcAttachPin(TFT_BL, BL_CHANNEL);
  setBrightness(100);

  touchSpi.begin(PIN_TOUCH_CLK, PIN_TOUCH_MISO, PIN_TOUCH_MOSI, PIN_TOUCH_CS);
  ts.begin(touchSpi);
  ts.setRotation(1);  // bewusst fest, siehe FATBOX_ROTATION
  loadCalibration();
  pinMode(PIN_BOOT, INPUT_PULLUP);

  zeigeAbsturz();

  // Startbild
  tft.fillScreen(Ui::C_FBF_RED);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setFreeFont(&FreeSansBold24pt7b);
  tft.drawString("FATbox", SCREEN_W / 2, 70);
  tft.setFreeFont(&FreeSansBold12pt7b);
  tft.drawString(title, SCREEN_W / 2, 125);
  tft.setFreeFont(&FreeSans9pt7b);
  tft.drawString(subtitle, SCREEN_W / 2, 155);
  // Testbuilds zwischen zwei Releases haben eine längere Version
  // (z. B. "1.4.0+3-1a2b3c4") -> dann kürzerer Zusatz, damit die Zeile passt.
  char vz[64];
  snprintf(vz, sizeof vz, "v%s - nur zu Ausbildungszwecken", FATBOX_VERSION);
  if (tft.textWidth(vz) > SCREEN_W - 8) snprintf(vz, sizeof vz, "v%s - nur Ausbildung", FATBOX_VERSION);
  tft.drawString(vz, SCREEN_W / 2, 222);
  tft.setTextFont(1);
  tft.drawString("Beruehren = Kalibrierung / Farben / Drehung", SCREEN_W / 2, 180);

  // Grund des letzten Neustarts (Diagnose ohne PC)
  const char* grund = "?";
  bool problem = true;
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: grund = "Einschalten"; problem = false; break;
    case ESP_RST_SW: grund = "Software-Neustart"; problem = false; break;
    case ESP_RST_EXT: grund = "Reset-Taste"; problem = false; break;
    case ESP_RST_BROWNOUT: grund = "STROM ZU SCHWACH (Brownout)"; break;
    case ESP_RST_PANIC: grund = "ABSTURZ (Panic)"; break;
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: grund = "ABSTURZ (Watchdog)"; break;
    case ESP_RST_DEEPSLEEP: grund = "Deep-Sleep"; problem = false; break;
    default: break;
  }
  tft.setTextColor(problem ? TFT_YELLOW : TFT_WHITE);
  tft.drawString(String("Letzter Start: ") + grund, SCREEN_W / 2, 198);
  tft.setTextColor(TFT_WHITE);
  Serial.printf("[boot] Reset-Grund: %s (%d)\n", grund, (int)esp_reset_reason());

  bool wantCal = false;
  uint32_t t0 = millis();
  while (millis() - t0 < 1800) {
    if (ts.touched() || digitalRead(PIN_BOOT) == LOW) {
      wantCal = true;
      break;
    }
    delay(10);
  }
  if (wantCal) {
    while (ts.touched()) delay(10);
    calibrate();
  }
  tft.fillScreen(TFT_BLACK);
}

TouchEvent poll() {
  TouchEvent ev;
  uint32_t now = millis();
  if (now - lastPoll < 15) return ev;
  lastPoll = now;

  bool kontakt = false;
  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    if (p.z >= 300) {
      kontakt = true;
      mapPoint(p, lastX, lastY);
    }
  }
  if (kontakt) {
    lastTouch = now;
    if (!isDown) {
      isDown = true;
      downSince = now;
      ev.type = TouchEvent::DOWN;
    } else {
      ev.type = TouchEvent::HOLD;
    }
  } else if (isDown && now - lastTouch >= TOUCH_LOSLASSEN_MS) {
    // Loslassen entprellen: der resistive Touch verliert beim Drücken oft kurz den
    // Kontakt. Erst nach TOUCH_LOSLASSEN_MS ohne Kontakt gilt die Taste als losgelassen,
    // sonst flackert sie und ein Druck wird doppelt gezählt.
    isDown = false;
    ev.type = TouchEvent::UP;
  }
  ev.x = lastX;
  ev.y = lastY;
  ev.heldMs = isDown || ev.type == TouchEvent::UP ? now - downSince : 0;
  return ev;
}

}  // namespace Screen

// ===========================================================================
//  Ton
// ===========================================================================
namespace Sound {

static constexpr uint8_t CH = 0;
// Wird vom Ton-Timer (eigener Task) und von loop() benutzt
static volatile Pattern  pattern = OFF;
static volatile uint8_t  volume = 60;
static volatile uint32_t patternStart = 0;
static volatile uint32_t clickUntil = 0;
static volatile bool     neuAusgeben = false;
static uint16_t currentFreq = 0;   // nur im Ton-Takt benutzt

static constexpr uint16_t KLICK_HZ = 1800;

static uint32_t duty() {
  // quadratisch, damit niedrige Lautstärken feiner einstellbar sind (10-Bit, max 50 %)
  uint32_t v = volume;
  uint32_t d = v * v * 512 / 10000;
  return d < 2 ? 2 : d;
}

static void output(uint16_t freq) {
  if (neuAusgeben) {
    neuAusgeben = false;
    currentFreq = 0xFFFF;
  }
  if (freq == currentFreq) return;
  currentFreq = freq;
  if (freq == 0) {
    ledcWrite(CH, 0);
    return;
  }
  // ledcWriteTone würde erst kurz 50 % Duty (Vollpegel) schreiben -> hörbares Knacken.
  ledcChangeFrequency(CH, freq, 10);
  // Der Tastenklick ist nur ein leiser Hinweiston: kleiner Duty, damit der Stromstoß am
  // gemeinsamen 3,3-V-Pfad (Display, Funk) klein bleibt und nicht knackt/flackert.
  ledcWrite(CH, freq == KLICK_HZ ? max<uint32_t>(2, duty() / 6) : duty());
}

// Ein Ton-Takt: berechnet die aktuelle Frequenz aus Muster und Zeit und gibt sie aus.
static void takt() {
  uint32_t now = millis();
  uint32_t t = now - patternStart;
  uint16_t f = 0;

  if ((int32_t)(clickUntil - now) > 0) {
    f = KLICK_HZ;
  } else {
    switch (pattern) {
      case SUMMER_FEUER:    f = (t % 700) < 350 ? 2400 : 0; break;
      case SUMMER_STOERUNG: f = (t % 2000) < 180 ? 2000 : 0; break;
      case HUPE_DIN33404: {
        // fallender Ton 1200 -> 500 Hz innerhalb 1 s, in 25-Hz-Schritten
        uint32_t ph = t % 1000;
        f = 1200 - (700 * ph) / 1000;
        f -= f % 25;
        break;
      }
      default: break;
    }
  }
  if (volume == 0) f = 0;
  output(f);
}

#ifndef FATBOX_SIM
// Eigener Timer (alle 5 ms), damit der Ton-Rhythmus nicht davon abhängt, wie lange
// loop() gerade mit Zeichnen, Web-Anfragen oder Funk beschäftigt ist.
static esp_timer_handle_t tonTimer = nullptr;
static void tonTimerCb(void*) { takt(); }
#endif

void begin() {
  dacDisable(PIN_SPEAKER);
  pinMode(PIN_SPEAKER, OUTPUT);
  digitalWrite(PIN_SPEAKER, LOW);
  ledcSetup(CH, 2000, 10);
  ledcWrite(CH, 0);
  ledcAttachPin(PIN_SPEAKER, CH);
#ifndef FATBOX_SIM
  esp_timer_create_args_t a = {};
  a.callback = tonTimerCb;
  a.name = "ton";
  if (esp_timer_create(&a, &tonTimer) == ESP_OK) esp_timer_start_periodic(tonTimer, 5000);
  else Serial.println(F("[ton] Timer konnte nicht angelegt werden - Ton über loop()"));
#endif
}

void setPattern(Pattern p) {
  if (p == pattern) return;
  patternStart = millis();
  pattern = p;
}

void setVolume(uint8_t percent) {
  percent = min<uint8_t>(percent, 100);
  if (percent == volume) return;
  volume = percent;
  neuAusgeben = true;  // Neuausgabe mit neuer Lautstärke erzwingen
}

void click() { clickUntil = millis() + 25; }

void update() {
#ifndef FATBOX_SIM
  if (tonTimer) return;  // läuft im eigenen Timer
#endif
  takt();
}

}  // namespace Sound

// ===========================================================================
//  RGB-LED
// ===========================================================================
namespace RgbLed {

void begin() {
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);
  set(false, false, false);
}

void set(bool r, bool g, bool b) {
  digitalWrite(PIN_LED_R, r ? LOW : HIGH);
  digitalWrite(PIN_LED_G, g ? LOW : HIGH);
  digitalWrite(PIN_LED_B, b ? LOW : HIGH);
}

}  // namespace RgbLed

// ===========================================================================
//  UI-Hilfen
// ===========================================================================
namespace Ui {

String ascii(const String& in) {
  String out;
  out.reserve(in.length() + 8);
  const uint8_t* s = (const uint8_t*)in.c_str();
  size_t n = in.length();
  for (size_t i = 0; i < n; i++) {
    uint8_t c = s[i];
    if (c < 0x80) {
      out += (char)c;
    } else if (c == 0xC3 && i + 1 < n) {
      uint8_t d = s[++i];
      switch (d) {
        case 0xA4: out += "ae"; break;
        case 0xB6: out += "oe"; break;
        case 0xBC: out += "ue"; break;
        case 0x84: out += "Ae"; break;
        case 0x96: out += "Oe"; break;
        case 0x9C: out += "Ue"; break;
        case 0x9F: out += "ss"; break;
        case 0xA9: case 0xA8: out += 'e'; break;
        case 0xA0: case 0xA1: case 0xA2: out += 'a'; break;
        default: out += '?'; break;
      }
    } else if (c == 0xC2 && i + 1 < n) {
      uint8_t d = s[++i];
      if (d == 0xB0) out += "Grad";
      else if (d == 0xA0) out += ' ';
      else out += '?';
    } else if (c == 0xE2 && i + 2 < n && s[i + 1] == 0x80) {
      uint8_t d = s[i + 2];
      i += 2;
      if (d == 0x93 || d == 0x94) out += '-';
      else if (d == 0x9E || d == 0x9C || d == 0x9D) out += '"';
      else if (d == 0xA6) out += "...";
      else out += '?';
    } else {
      // unbekannte Mehrbyte-Sequenz überspringen
      if ((c & 0xE0) == 0xC0) i += 1;
      else if ((c & 0xF0) == 0xE0) i += 2;
      else if ((c & 0xF8) == 0xF0) i += 3;
      out += '?';
    }
  }
  return out;
}

// Basistext für Schrift 2: Umlaute -> Grundbuchstabe, Positionen merken
struct UmlautPos {
  int16_t idx;
  bool    gross;
};
static String umlautBasis(const String& in, UmlautPos* pos, int& n, int maxPos) {
  String out;
  n = 0;
  const uint8_t* s = (const uint8_t*)in.c_str();
  size_t len = in.length();
  out.reserve(len);
  for (size_t i = 0; i < len; i++) {
    if (s[i] < 0x80) {  // ASCII ohne Umweg über temporäre Strings
      out += (char)s[i];
      continue;
    }
    if (s[i] == 0xC3 && i + 1 < len) {
      char basis = 0;
      bool gross = false;
      switch (s[i + 1]) {
        case 0xA4: basis = 'a'; break;
        case 0xB6: basis = 'o'; break;
        case 0xBC: basis = 'u'; break;
        case 0x84: basis = 'A'; gross = true; break;
        case 0x96: basis = 'O'; gross = true; break;
        case 0x9C: basis = 'U'; gross = true; break;
      }
      if (basis) {
        if (n < maxPos) pos[n++] = {(int16_t)out.length(), gross};
        out += basis;
        i++;
        continue;
      }
    }
    // alles andere wie gehabt transliterieren (ß -> ss, Gedankenstrich -> - ...)
    size_t start = i;
    if ((s[i] & 0xE0) == 0xC0) i += 1;
    else if ((s[i] & 0xF0) == 0xE0) i += 2;
    else if ((s[i] & 0xF8) == 0xF0) i += 3;
    out += ascii(in.substring(start, i + 1));
  }
  return out;
}

int16_t textWidth2(const String& utf8) {
  UmlautPos pos[16];
  int n;
  tft.setTextFont(2);
  return tft.textWidth(umlautBasis(utf8, pos, n, 16));
}

void drawText2(const String& utf8, int16_t x, int16_t y, uint8_t datum, uint16_t fg, uint16_t bg) {
  UmlautPos pos[16];
  int n;
  String basis = umlautBasis(utf8, pos, n, 16);
  tft.setTextFont(2);
  tft.setTextDatum(datum);
  tft.setTextColor(fg, bg);
  tft.drawString(basis, x, y);
  if (!n) return;
  int16_t w = tft.textWidth(basis);
  int16_t left = x, top = y;
  uint8_t spalte = datum % 3, zeile = datum / 3;
  if (spalte == 1) left = x - w / 2;
  else if (spalte == 2) left = x - w;
  if (zeile == 1) top = y - 8;
  else if (zeile == 2) top = y - 16;
  for (int k = 0; k < n; k++) {
    int16_t cx = left + tft.textWidth(basis.substring(0, pos[k].idx));
    int16_t cw = tft.textWidth(basis.substring(pos[k].idx, pos[k].idx + 1));
    // Großbuchstaben: Platz schaffen, Punkte direkt über die Kappe
    int16_t dy = pos[k].gross ? top + 1 : top + 3;
    if (pos[k].gross) tft.fillRect(cx, top + 2, cw, 1, bg);
    int16_t x1 = cx + (cw - 1) / 2 - 2, x2 = cx + (cw - 1) / 2 + 1;
    tft.fillRect(x1, dy, 1, 1, fg);
    tft.fillRect(x2, dy, 1, 1, fg);
  }
}

void drawLed(int16_t cx, int16_t cy, int16_t r, uint16_t onColor, uint16_t offColor, bool on) {
  tft.fillCircle(cx, cy, r, on ? onColor : offColor);
  tft.drawCircle(cx, cy, r, on ? TFT_WHITE : 0x4208);
  if (on) tft.fillCircle(cx - r / 3, cy - r / 3, max<int16_t>(1, r / 4), TFT_WHITE);
}

void drawCentered(const Rect& r, const String& text, const GFXfont* font, uint16_t fg, uint16_t bg) {
  if (font) tft.setFreeFont(font);
  else tft.setTextFont(2);
  tft.setTextColor(fg, bg);
  tft.setTextDatum(MC_DATUM);

  int lines = 1;
  for (size_t i = 0; i < text.length(); i++)
    if (text[i] == '\n') lines++;
  int16_t lh = tft.fontHeight();
  if (font) lh = lh * 9 / 10;
  int16_t y = r.y + (r.h - lh * lines) / 2 + lh / 2;
  int start = 0;
  for (int l = 0; l < lines; l++) {
    int end = text.indexOf('\n', start);
    if (end < 0) end = text.length();
    if (!font) drawText2(text.substring(start, end), r.x + r.w / 2, y, MC_DATUM, fg, bg);
    else tft.drawString(text.substring(start, end), r.x + r.w / 2, y);
    y += lh;
    start = end + 1;
  }
}

void drawButton(const Rect& r, const String& label, uint16_t bg, uint16_t fg, const GFXfont* font,
                bool pressed, uint16_t border) {
  uint16_t fill = pressed ? C_BUTTON_PR : bg;
  tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, fill);
  tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, border);
  if (!pressed) {
    // leichter 3D-Effekt
    tft.drawFastHLine(r.x + 6, r.y + 1, r.w - 12, TFT_WHITE);
    tft.drawFastHLine(r.x + 6, r.y + r.h - 2, r.w - 12, 0x4208);
  }
  drawCentered(r, label, font, fg, fill);
}

String fit(const String& text, int16_t maxW) {
  if (tft.textWidth(text) <= maxW) return text;
  String s = text;
  while (s.length() > 1 && tft.textWidth(s + "...") > maxW) {
    // letztes Zeichen als Ganzes entfernen (UTF-8: Folgebytes sind 10xxxxxx)
    size_t n = s.length() - 1;
    while (n > 0 && ((uint8_t)s[n] & 0xC0) == 0x80) n--;
    s.remove(n);
  }
  return s + "...";
}

}  // namespace Ui
