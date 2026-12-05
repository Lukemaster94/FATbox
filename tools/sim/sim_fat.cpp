// FATbox-Simulator: Testablauf für das FAT / die Zentrale.
// Prüft die BMZ-Logik und speichert Screenshots der FAT-Oberfläche.
#include <string>

#include "TFT_eSPI.h"
#include "bmz.h"
#include "XPT2046_Touchscreen.h"
#include "esp_now.h"

void webBegin(const String&, const String&) {}
void webLoop() {}
void setup();
void loop();

static std::string outDir = ".";
static bool fbfOnline = true;
static int fehler = 0;
static uint16_t simCmdSeq = 500;

static void check(bool ok, const char* text) {
  printf("  %s  %s\n", ok ? "OK  " : "FAIL", text);
  if (!ok) fehler++;
}

static void sendePaket(const void* p, size_t n) {
  static const uint8_t mac[6] = {1, 2, 3, 4, 5, 6};
  if (g_simRecvCb) g_simRecvCb(mac, (const uint8_t*)p, (int)n);
}

static void hallo() {
  Proto::HelloPkt h = {};
  Proto::fillHeader(h.h, Proto::PKT_HELLO, 0);
  h.aufgeschlossen = 1;
  sendePaket(&h, sizeof(h));
}

static void fbfTaste(Proto::Cmd c, bool wiederholen = false) {
  if (!wiederholen) simCmdSeq++;
  Proto::CmdPkt p = {};
  Proto::fillHeader(p.h, Proto::PKT_CMD, simCmdSeq);
  p.cmd = c;
  sendePaket(&p, sizeof(p));
}

static void lauf(uint32_t ms) {
  uint32_t ende = g_simMs + ms;
  uint32_t letztesHallo = 0;
  while (g_simMs < ende) {
    g_simMs += 5;
    if (fbfOnline && g_simMs - letztesHallo >= 500) {
      letztesHallo = g_simMs;
      hallo();
    }
    loop();
  }
}

static void tippe(int x, int y) {
  g_simTouchX = x;
  g_simTouchY = y;
  g_simTouch = true;
  lauf(120);
  g_simTouch = false;
  lauf(150);
}

static void bild(const char* name) {
  std::string p = outDir + "/" + name + ".ppm";
  tft.savePPM(p.c_str());
  printf("  -> %s\n", p.c_str());
}

// Zustand für die Vorschau der Web-Oberfläche (tools/sim/web_preview.py)
static void zustandAlsJson(const char* name) {
  JsonDocument d;
  bmz.stateJson(d);
  std::string js;
  serializeJson(d, js);
  FILE* f = fopen((outDir + "/" + name).c_str(), "w");
  if (f) {
    fputs(js.c_str(), f);
    fclose(f);
  }
  f = fopen((outDir + "/config.json").c_str(), "w");
  if (f) {
    fputs(Bmz::defaultConfig(), f);
    fclose(f);
  }
}

// Wartet, bis die blinkende FEUER-Anzeige gerade leuchtet (für gleichmäßige Screenshots)
static void warteAufBlinkAn() {
  for (int i = 0; i < 200 && tft.pixel(40, 6) != 0xF800; i++) lauf(5);
}

int main(int argc, char** argv) {
  if (argc > 1) outDir = argv[1];
  g_simMs = 1000;

  printf("== FAT: Start\n");
  setup();
  lauf(1500);
  check(bmz.gruppen.size() == 12, "Standardkonfiguration geladen (12 Meldergruppen)");
  check(bmz.fbfVerbunden(), "FBF-Lebenszeichen erkannt");
  bild("fat_1_normal");

  printf("== Szenario 'Küchenbrand Mensa'\n");
  bmz.startSzenario(0);
  lauf(1000);
  check(bmz.feuer.size() == 1, "Erstmeldung nach Szenariostart");
  check(bmz.ueAusgeloest, "ÜE ausgelöst");
  check(bmz.hupenAktiv(), "Hupen aktiv");
  lauf(125000);
  check(bmz.feuer.size() == 3, "zwei Folgemeldungen nach 120 s");
  check(bmz.szenarioIndex() == -1, "Szenario abgeschlossen");
  warteAufBlinkAn();
  bild("fat_2_erstmeldung");
  bmz.setStoerung(12, true, "Sim");
  zustandAlsJson("state.json");
  bmz.setStoerung(12, false, "Sim");
  lauf(100);

  tippe(180, 222);  // Summer ab
  check(bmz.summerAb, "Summer ab am FAT");
  bild("fat_3_summer_ab");

  tippe(96, 222);  // blättern
  bild("fat_4_folgemeldung");

  printf("== FBF-Befehle per Funk\n");
  fbfTaste(Proto::CMD_AKUSTIK_AB);
  lauf(50);
  check(bmz.akustikAb && !bmz.hupenAktiv(), "Akustische Signale ab");
  fbfTaste(Proto::CMD_AKUSTIK_AB, true);  // Wiederholung desselben Pakets
  lauf(50);
  check(bmz.akustikAb, "Wiederholtes Paket wird ignoriert");
  bmz.alarm(7, 1, true, "Sim");
  check(!bmz.akustikAb && bmz.hupenAktiv(), "Folgealarm aktiviert akustische Signale erneut");

  printf("== BMZ rückstellen (Melder sehen noch Rauch)\n");
  fbfTaste(Proto::CMD_BMZ_RESET);
  lauf(50);
  check(bmz.feuer.empty() && !bmz.ueAusgeloest, "Meldungen und ÜE zurückgesetzt");
  lauf(16000);
  check(bmz.feuer.size() == 4, "alle 4 Melder lösen erneut aus");

  printf("== Täuschungsalarm (rückstellbar)\n");
  bmz.startSzenario(1);
  lauf(500);
  check(bmz.feuer.size() == 1, "Meldung Kopierraum");
  bmz.rueckstellen("Sim");
  lauf(15000);
  check(bmz.feuer.empty(), "bleibt nach Rückstellung ruhig");

  printf("== ÜE ab / abgeschaltete Gruppe\n");
  bmz.kaltstart();
  fbfTaste(Proto::CMD_UE_AB);
  lauf(50);
  bmz.alarm(4, 1, true, "Sim");
  check(bmz.feuer.size() == 1 && !bmz.ueAusgeloest, "Brand ohne ÜE-Auslösung bei ÜE ab");
  bmz.kaltstart();
  bmz.setAbgeschaltet(7, true, "Sim");
  bmz.alarm(7, 3, true, "Sim");
  check(bmz.feuer.empty(), "Auslösung in abgeschalteter Gruppe ohne Meldung");

  printf("== Störungen\n");
  bmz.setSystemStoerung("Netzausfall – Notstrombetrieb", true, "Sim");
  bmz.setStoerung(12, true, "Sim");
  lauf(500);
  check(bmz.stoerungen.size() == 2, "zwei Störungen");
  bild("fat_5_stoerung");

  bmz.lampentest();
  lauf(200);
  bild("fat_6_lampentest");
  lauf(3500);

  printf("== Verbindung zum FBF\n");
  fbfOnline = false;
  lauf(4000);
  check(!bmz.fbfVerbunden(), "FBF-Ausfall erkannt");

  printf("\n%s (%d Fehler)\n", fehler ? "FEHLGESCHLAGEN" : "ALLE PRÜFUNGEN BESTANDEN", fehler);
  return fehler ? 1 : 0;
}
