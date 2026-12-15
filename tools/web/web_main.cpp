// FATbox Web-Version: Schnittstelle zwischen Firmware (als WebAssembly) und Browser.
//
// Dieselbe Datei wird zweimal gebaut: mit FATBOX_WEB_FAT für FAT/Zentrale und ohne für das FBF.
// Die Webseite (tools/web/app.js) taktet loop(), kopiert das Display ins Canvas,
// meldet Berührungen, reicht die ESP-NOW-Pakete zwischen beiden Geräten weiter und spielt den Ton.
#include <emscripten/emscripten.h>

#include <ArduinoJson.h>

#include <string>
#include <sys/time.h>

#include "Arduino.h"
#include "LittleFS.h"
#include "TFT_eSPI.h"
#include "esp_now.h"

extern TFT_eSPI tft;
extern bool g_simTouch;
extern int16_t g_simTouchX, g_simTouchY;

void setup();
void loop();

#ifdef FATBOX_WEB_FAT
#include "WebServer.h"
#include "bmz.h"
WebServer* g_webServer = nullptr;
#endif

static std::string g_out;  // Rückgabepuffer für Zeichenketten an JS

extern "C" {

// Im Browser läuft die Uhr schon richtig: die Zeit vom Ausbilder-Handy wird nicht gebraucht.
int settimeofday(const struct timeval*, const struct timezone*) { return 0; }

EMSCRIPTEN_KEEPALIVE void web_setup() {
  g_simMs = 1000;
  setup();
#ifdef FATBOX_WEB_FAT
  // Die WLAN-/Funk-Zeile am FAT hat im Browser keine Bedeutung (Ausbilder kann sie einschalten)
  bmz.ausbilderZeile = false;
  bmz.revision++;
#endif
}

EMSCRIPTEN_KEEPALIVE uint32_t web_millis() { return g_simMs; }

// Zeit um ms weiterstellen und einmal loop() ausführen
EMSCRIPTEN_KEEPALIVE void web_tick(uint32_t ms) {
  g_simMs += ms;
  loop();
}

EMSCRIPTEN_KEEPALIVE const uint16_t* web_framebuffer() { return tft.buffer(); }

EMSCRIPTEN_KEEPALIVE void web_touch(int down, int x, int y) {
  g_simTouch = down != 0;
  g_simTouchX = (int16_t)x;
  g_simTouchY = (int16_t)y;
}

// ---- ESP-NOW ----
static uint8_t g_rx[256];  // JS legt hier das empfangene Paket ab
EMSCRIPTEN_KEEPALIVE uint8_t* web_rx_buffer() { return g_rx; }
EMSCRIPTEN_KEEPALIVE void web_receive(int len, int sender) {
  const uint8_t mac[6] = {0x24, 0x6F, 0x28, 0x00, 0x00, (uint8_t)sender};
  if (g_simRecvCb && len > 0 && len <= (int)sizeof g_rx) g_simRecvCb(mac, g_rx, len);
}
EMSCRIPTEN_KEEPALIVE int web_sent_count() { return (int)g_simSent.size(); }
EMSCRIPTEN_KEEPALIVE const uint8_t* web_sent_data(int i) { return g_simSent[i].data(); }
EMSCRIPTEN_KEEPALIVE int web_sent_len(int i) { return (int)g_simSent[i].size(); }
EMSCRIPTEN_KEEPALIVE void web_sent_clear() { g_simSent.clear(); }

// ---- Ton / Helligkeit ----
EMSCRIPTEN_KEEPALIVE uint32_t web_ton_hz() { return g_simTonDuty ? g_simTonHz : 0; }
EMSCRIPTEN_KEEPALIVE uint32_t web_ton_duty() { return g_simTonDuty; }      // 10 Bit, max. 512
EMSCRIPTEN_KEEPALIVE uint32_t web_helligkeit() { return g_simHelligkeit; } // 0..255

// ---- Dateisystem (LittleFS) <-> localStorage ----
EMSCRIPTEN_KEEPALIVE const char* web_fs_dump() {
  JsonDocument d;
  for (auto& f : LittleFS.files) d[f.first] = f.second;
  g_out.clear();
  serializeJson(d, g_out);
  return g_out.c_str();
}
EMSCRIPTEN_KEEPALIVE void web_fs_load(const char* json) {
  JsonDocument d;
  if (deserializeJson(d, json)) return;
  for (JsonPair kv : d.as<JsonObject>()) LittleFS.files[kv.key().c_str()] = kv.value().as<std::string>();
}

#ifdef FATBOX_WEB_FAT
// Ausbilder-Seite: eine HTTP-Anfrage an die Handler aus src/fat/web.cpp
EMSCRIPTEN_KEEPALIVE const char* web_http(const char* method, const char* path, const char* query,
                                          const char* body, int form, const char* pin) {
  if (!g_webServer) return "500\ntext/plain\nWeb noch nicht gestartet";
  g_webServer->handle(method, path, query, body, form != 0, pin);
  g_out = std::to_string(g_webServer->status) + "\n" + g_webServer->ctype + "\n" + g_webServer->resp;
  return g_out.c_str();
}
#endif

}  // extern "C"
