// FATbox-Simulator: Testablauf für das Feuerwehr-Bedienfeld.
// Eine Mini-Zentrale beantwortet die Befehle; Screenshots der FBF-Oberfläche.
#include <string>

#include "TFT_eSPI.h"
#include "XPT2046_Touchscreen.h"
#include "esp_now.h"
#include "fatbox.h"

void setup();
void loop();

using namespace Proto;

static std::string outDir = ".";
static int fehler = 0;
static bool zentraleOnline = true;
static StatePkt st = {};
static uint16_t ack = 0;
static bool ackGueltig = false;

static void check(bool ok, const char* text) {
  printf("  %s  %s\n", ok ? "OK  " : "FAIL", text);
  if (!ok) fehler++;
}

// Mini-Zentrale: wertet gesendete Befehle aus
static void zentrale() {
  for (auto& p : g_simSent) {
    PktType t;
    if (!checkHeader(p.data(), p.size(), t) || t != PKT_CMD) continue;
    CmdPkt c;
    memcpy(&c, p.data(), sizeof(c));
    if (ackGueltig && c.h.seq == ack) continue;
    ack = c.h.seq;
    ackGueltig = true;
    printf("  Zentrale empfängt Befehl %d\n", c.cmd);
    switch (c.cmd) {
      case CMD_UE_AB:      st.leds ^= LED_UE_AB; break;
      case CMD_AKUSTIK_AB: st.leds ^= LED_AKUSTIK_AB; st.flags &= ~FLAG_HUPEN; break;
      case CMD_BFS_AB:     st.leds ^= LED_BFS_AB; break;
      case CMD_UE_PRUEFEN: st.leds |= LED_UE_AUSGELOEST; break;
      case CMD_BMZ_RESET:  st.leds &= ~(LED_FEUER | LED_UE_AUSGELOEST | LED_LOESCHANLAGE); break;
    }
  }
  g_simSent.clear();
}

static void sendeZustand() {
  static uint16_t seq = 0;
  fillHeader(st.h, PKT_STATE, ++seq);
  st.ackSeq = ack;
  static const uint8_t mac[6] = {1, 2, 3, 4, 5, 7};
  if (g_simRecvCb) g_simRecvCb(mac, (const uint8_t*)&st, sizeof(st));
}

static void lauf(uint32_t ms) {
  uint32_t ende = g_simMs + ms;
  uint32_t letzter = 0;
  while (g_simMs < ende) {
    g_simMs += 5;
    zentrale();
    if (zentraleOnline && g_simMs - letzter >= 100) {
      letzter = g_simMs;
      sendeZustand();
    }
    loop();
  }
}

static void halte(int x, int y, uint32_t ms) {
  g_simTouchX = x;
  g_simTouchY = y;
  g_simTouch = true;
  lauf(ms);
  g_simTouch = false;
  lauf(200);
}

static void bild(const char* name) {
  std::string p = outDir + "/" + name + ".ppm";
  tft.savePPM(p.c_str());
  printf("  -> %s\n", p.c_str());
}

int main(int argc, char** argv) {
  if (argc > 1) outDir = argv[1];
  g_simMs = 1000;
  st.leds = LED_BETRIEB;
  st.flags = FLAG_SCHLUESSEL;
  st.volume = 60;
  strncpy(st.objekt, "Gesamtschule Am Stadtpark", sizeof(st.objekt) - 1);

  printf("== FBF: Start, gesperrt\n");
  setup();
  lauf(1000);
  bild("fbf_1_gesperrt");

  halte(81, 213, 150);  // BMZ rückstellen ohne Schlüssel
  check(!ackGueltig, "gesperrtes FBF sendet keinen Befehl");

  printf("== Brand, Schlüssel drehen, Akustik ab\n");
  st.leds |= LED_FEUER | LED_UE_AUSGELOEST | LED_RUECKSTELLEN;
  st.flags |= FLAG_HUPEN;
  halte(239, 213, 1300);  // Schlüssel 1,3 s halten
  halte(81, 159, 150);    // Akustische Signale ab
  lauf(300);
  check(st.leds & LED_AKUSTIK_AB, "Befehl 'Akustische Signale ab' quittiert");
  bild("fbf_2_feuer_akustik_ab");

  printf("== Verbindung zur Zentrale verloren\n");
  zentraleOnline = false;
  lauf(4500);
  bild("fbf_3_offline");

  printf("\n%s (%d Fehler)\n", fehler ? "FEHLGESCHLAGEN" : "ALLE PRÜFUNGEN BESTANDEN", fehler);
  return fehler ? 1 : 0;
}
