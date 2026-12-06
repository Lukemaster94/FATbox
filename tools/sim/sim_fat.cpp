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

int fatEbeneFuerSim();
void fatAnzeigeJson(JsonObject o);
bool fatAnzeigentestFuerSim();
static int ebeneSim() { return fatEbeneFuerSim(); }
static bool anzeigentestSim() { return fatAnzeigentestFuerSim(); }

static void bild(const char* name) {
  std::string p = outDir + "/" + name + ".ppm";
  tft.savePPM(p.c_str());
  printf("  -> %s\n", p.c_str());
}

// Zustand für die Vorschau der Web-Oberfläche (tools/sim/web_preview.py)
static void zustandAlsJson(const char* name) {
  JsonDocument d;
  bmz.stateJson(d);
  fatAnzeigeJson(d["fat"].to<JsonObject>());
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

static bool blinkAn() { return tft.pixel(218 + 9, 126) == 0xFE60 || tft.pixel(138 + 9, 126) == 0xFE60; }
// Wartet, bis die blinkende FEUER-Anzeige gerade leuchtet (für gleichmäßige Screenshots)
static void warteAufBlinkAn() {
  for (int i = 0; i < 200 && !blinkAn(); i++) lauf(5);
}

int main(int argc, char** argv) {
  if (argc > 1) outDir = argv[1];
  g_simMs = 1000;

  printf("== FAT: Start\n");
  setup();
  lauf(1500);
  check(bmz.gruppen.size() == 50, "Standardkonfiguration geladen (50 Meldergruppen)");
  check(bmz.fbfVerbunden(), "FBF-Lebenszeichen erkannt");
  bild("fat_1_normal");

  printf("== Szenario 'Küchenbrand Küche/Forschung'\n");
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

  tippe(276, 166);  // Summer ab / Test
  check(bmz.summerAb, "Summer ab am FAT");
  bild("fat_3_summer_ab");

  tippe(106, 166);  // weitere Meldungen (ab)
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
  check(bmz.feuer.size() == 1, "Meldung Sekretariat");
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

  printf("== FBF nach DIN 14661\n");
  bmz.kaltstart();
  bmz.alarm(5, 1, true, "Sim");
  check(bmz.ledBits() & Proto::LED_RUECKSTELLEN, "rote LED 'BMZ rückstellen' im Brandmeldezustand");
  fbfTaste(Proto::CMD_BFS_AB);
  lauf(50);
  check(!bmz.bfsAb, "BFS ab im Brandmeldezustand nicht wirksam");
  fbfTaste(Proto::CMD_AKUSTIK_AB);
  lauf(50);
  bmz.melderBeruhigt(5, 0);
  fbfTaste(Proto::CMD_BMZ_RESET);
  lauf(50);
  check(!(bmz.ledBits() & Proto::LED_RUECKSTELLEN), "Rückstellung am FBF: LED sofort aus");
  check(bmz.akustikAb, "Schalter 'Akustische Signale ab' bleibt nach Rückstellung eingerastet");
  lauf(12000);
  check(bmz.feuer.empty(), "beruhigter Melder löst nicht erneut aus");
  fbfTaste(Proto::CMD_BFS_AB);
  lauf(50);
  check(bmz.bfsAb, "BFS ab außerhalb des Brandmeldezustands wirksam");
  bmz.kaltstart();
  bmz.alarm(4, 3, false, "Sim");
  bmz.rueckstellen("Betreiber an der BMZ");
  check(bmz.feuer.empty() && (bmz.ledBits() & Proto::LED_RUECKSTELLEN), "Rückstellung an der BMZ: LED leuchtet nach");
  lauf(16UL * 60UL * 1000UL);
  check(!(bmz.ledBits() & Proto::LED_RUECKSTELLEN), "nach 15 min erloschen");
  fbfTaste(Proto::CMD_UE_AB);
  lauf(50);
  fbfTaste(Proto::CMD_UE_PRUEFEN);
  lauf(50);
  check(!bmz.ueAusgeloest, "ÜE prüfen nur ohne 'ÜE ab' möglich");
  bmz.kaltstart();

  printf("== Szenarien der Standardkonfiguration\n");
  for (size_t i = 0; i < bmz.szenarien.size(); i++) {
    bmz.startSzenario(i);
    lauf(400UL * 1000UL);
    bool ok = bmz.szenarioIndex() == -1;
    for (auto& l : bmz.protokoll())
      if (strstr(l.text.c_str(), "unbekannt")) ok = false;
    std::string t = "Szenario läuft fehlerfrei durch: " + std::string(bmz.szenarien[i].name.c_str());
    check(ok, t.c_str());
  }
  bmz.kaltstart();

  printf("== Störungen\n");
  bmz.setSystemStoerung("Netzausfall – Notstrombetrieb", true, "Sim");
  bmz.setStoerung(12, true, "Sim");
  lauf(500);
  check(bmz.stoerungen.size() == 2, "zwei Störungen");
  check(ebeneSim() == 3, "Störungen nur als blinkende LED, Display bleibt in Normalanzeige");
  tippe(196, 166);  // Anzeigeebene
  check(ebeneSim() == 1, "Taste Anzeigeebene zeigt Störungsebene");
  bild("fat_5_stoerung");
  lauf(31000);
  check(ebeneSim() == 3, "nach 30 s zurück zur Normalanzeige");

  // Summer ab / Test 6 s halten -> Anzeigentest
  g_simTouchX = 276;
  g_simTouchY = 166;
  g_simTouch = true;
  lauf(6000);
  check(anzeigentestSim(), "Summer ab / Test >= 5 s: Anzeigentest");
  bild("fat_6_anzeigentest");
  g_simTouch = false;
  lauf(5500);
  check(!anzeigentestSim(), "Anzeigentest beendet");

  printf("== Verbindung zum FBF\n");
  fbfOnline = false;
  lauf(4000);
  check(!bmz.fbfVerbunden(), "FBF-Ausfall erkannt");

  printf("\n%s (%d Fehler)\n", fehler ? "FEHLGESCHLAGEN" : "ALLE PRÜFUNGEN BESTANDEN", fehler);
  return fehler ? 1 : 0;
}
