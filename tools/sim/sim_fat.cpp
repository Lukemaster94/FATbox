// FATbox-Simulator: Testablauf für das FAT / die Zentrale.
// Prüft die BMZ-Logik und speichert Screenshots der FAT-Oberfläche.
#include <string>

#include "LittleFS.h"
#include "Preferences.h"
#include "TFT_eSPI.h"
#include "bmz.h"
#include "vorlagen.h"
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
  bmz.stateJson(d, 0);
  fatAnzeigeJson(d["fat"].to<JsonObject>());
  std::string js;
  serializeJson(d, js);
  FILE* f = fopen((outDir + "/" + name).c_str(), "w");
  if (f) {
    fputs(js.c_str(), f);
    fclose(f);
  }
  JsonDocument st;
  bmz.stammJson(st);
  std::string sj;
  serializeJson(st, sj);
  f = fopen((outDir + "/stamm.json").c_str(), "w");
  if (f) {
    fputs(sj.c_str(), f);
    fclose(f);
  }
  f = fopen((outDir + "/config.json").c_str(), "w");
  if (f) {
    fputs(Bmz::defaultConfig(), f);
    fclose(f);
  }
  JsonDocument pr;
  bmz.profilesJson(pr);
  std::string pj;
  serializeJson(pr, pj);
  f = fopen((outDir + "/profiles.json").c_str(), "w");
  if (f) {
    fputs(pj.c_str(), f);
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
  check(bmz.akustikAb && bmz.hupenAktiv(), "Folgemeldung löst Hupen trotz eingerastetem Schalter neu aus");
  fbfTaste(Proto::CMD_AKUSTIK_AB);
  lauf(50);
  check(!bmz.akustikAb && bmz.hupenAktiv(), "Schalter lösen: Hupen wieder normal");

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

  printf("== Review-Punkte\n");
  bmz.kaltstart();
  {
    const Gruppe& g0 = bmz.gruppen[0];
    String mt = bmz.melderText(g0, g0.melder[0].nr);
    bmz.alarm(g0.mg, g0.melder[0].nr, true, "Sim");
    JsonDocument d;
    fatAnzeigeJson(d["fat"].to<JsonObject>());
    std::string l1 = d["fat"]["lcd"][1].as<std::string>();
    std::string erwartet = std::string(mt.length() ? mt.c_str() : g0.text.c_str()).substr(0, 20);
    check(l1.compare(0, erwartet.size(), erwartet) == 0, "FAT-LCD zeigt Meldertext (Einbauort) in Zeile 2");
    bmz.fatMelderText = false;
    JsonDocument d2;
    fatAnzeigeJson(d2["fat"].to<JsonObject>());
    std::string l2 = d2["fat"]["lcd"][1].as<std::string>();
    std::string gt = std::string(g0.text.c_str()).substr(0, 20);
    check(l2.compare(0, gt.size(), gt) == 0, "fatText=gruppe zeigt Gruppentext");
    bmz.fatMelderText = true;
  }
  bmz.kaltstart();
  fbfTaste(Proto::CMD_UE_PRUEFEN);
  lauf(100);
  check(bmz.ueAusgeloest, "ÜE prüfen: Prüfimpuls ausgelöst");
  lauf(4500);
  check(!bmz.ueAusgeloest, "ÜE prüfen: Impuls endet nach 4 s von selbst");
  bmz.lampentest();
  lauf(100);
  check(bmz.lampentestAktiv() && bmz.ledBits() == 0x03FF, "Lampentest: alle FBF-LEDs an");
  lauf(5500);
  check(!bmz.lampentestAktiv() && bmz.lampentestBis == 0, "Lampentest endet und Zeitgeber ist zurückgesetzt");
  {
    const Gruppe* la = nullptr;
    for (auto& g : bmz.gruppen)
      if (g.typ == MelderTyp::LA) la = &g;
    if (la) {
      uint16_t mg = la->mg;
      bmz.alarm(mg, la->melder[0].nr, true, "Sim");
      check(bmz.loeschanlage, "Löschanlage ausgelöst");
      bmz.rueckstellen("Sim");
      bmz.setAbgeschaltet(mg, true, "Sim");
      lauf(16000);
      check(bmz.feuer.empty(), "Abschalten verwirft geplante Wiederauslösung");
      bmz.kaltstart();
      bmz.alarm(mg, la->melder[0].nr, true, "Sim");
      bmz.setAbgeschaltet(mg, true, "Sim");
      check(!bmz.loeschanlage, "Abschalten der LA-Gruppe nimmt Löschanlage-Anzeige zurück");
      bmz.kaltstart();
    }
  }
  {
    String f;
    check(!bmz.applyConfig("{\"gruppen\":[{\"mg\":1,\"melder\":2}],\"szenarien\":[{\"name\":\"X\",\"schritte\":[{\"t\":0,\"aktion\":\"alram\",\"mg\":1}]}]}", f) &&
              strstr(f.c_str(), "alram"),
          "Szenario mit Tippfehler in 'aktion' wird beim Speichern abgelehnt");
    check(!bmz.applyConfig("{\"gruppen\":[{\"mg\":1,\"melder\":2}],\"szenarien\":[{\"name\":\"X\",\"schritte\":[{\"t\":0,\"aktion\":\"alarm\",\"mg\":9}]}]}", f),
          "Szenario mit unbekannter MG wird abgelehnt");
    check(!bmz.applyConfig("{\"gruppen\":[{\"mg\":1,\"melder\":2}],\"szenarien\":[{\"name\":\"X\",\"schritte\":[{\"t\":0,\"aktion\":\"alarm\",\"mg\":1,\"m\":7}]}]}", f),
          "Szenario mit unbekanntem Melder wird abgelehnt");
    check(!bmz.applyConfig("{\"gruppen\":[{\"mg\":1,\"melder\":2}],\"szenarien\":[{\"name\":\"X\",\"schritte\":[{\"t\":0,\"aktion\":\"melder_aus\",\"mg\":1,\"m\":7}]}]}", f),
          "Szenario mit unbekanntem Melder bei 'melder_aus' wird abgelehnt");
    check(bmz.gruppen.size() > 1, "abgelehnte Konfiguration ändert den Zustand nicht");
  }
  {
    // Szenario 'Schwelbrand Technik 1.3': melder_aus ohne 'm' beruhigt die ganze Gruppe (11/4 und 12/3)
    int szIdx = -1;
    for (size_t i = 0; i < bmz.szenarien.size(); i++)
      if (strstr(bmz.szenarien[i].name.c_str(), "Schwelbrand")) szIdx = (int)i;
    if (szIdx >= 0) {
      bmz.startSzenario(szIdx);
      lauf(310UL * 1000UL);
      fbfTaste(Proto::CMD_BMZ_RESET);
      lauf(15000);
      check(bmz.feuer.empty(), "melder_aus ohne 'm' beruhigt alle Melder der Gruppe (dauerhaft rückstellbar)");
      bmz.kaltstart();
    }
  }
  {
    // Szenario-Pause und 'Nächster Schritt sofort' + FAT-Webtasten
    bmz.startSzenario(0);
    lauf(500);
    check(bmz.feuer.size() == 1 && bmz.szenarioSchritt() == 1, "Szenario Schritt 1 aktiv");
    bmz.pauseSzenario(true);
    lauf(70000);
    check(bmz.szenarioPausiert() && bmz.feuer.size() == 1, "Szenario-Pause hält Zeit und Folgeschritte an");
    bmz.naechsterSzenarioSchritt();
    check(bmz.feuer.size() == 2 && bmz.szenarioSchritt() == 2, "Nächster Schritt sofort ausgelöst");
    bmz.pauseSzenario(false);
    lauf(65000);
    check(bmz.feuer.size() == 3 && bmz.szenarioIndex() == -1, "Fortsetzen führt restliche Schritte zeitgerecht aus");

    void fatWebTaste(const String& t);
    fatWebTaste("ab");
    JsonDocument df;
    fatAnzeigeJson(df.to<JsonObject>());
    check(df["auf"].as<bool>() && !df["ab"].as<bool>(), "FAT-Webtaste 'ab' blättert Meldungen weiter");

    JsonDocument ds1, ds2;
    bmz.stateJson(ds1, 0);
    check(ds1["bleibt"].as<JsonArray>().size() == 3, "bleibt-Liste enthält alle anstehenden Melder");
    bmz.melderBeruhigt(15, 6);
    bmz.stateJson(ds2, 0);
    check(ds2["aktiv"].as<JsonArray>().size() == 3 && ds2["bleibt"].as<JsonArray>().size() == 2,
          "beruhigter Melder verschwindet aus 'bleibt', bleibt bis Rückstellung in 'aktiv'");
    bmz.kaltstart();
  }
  {
    JsonDocument d, st;
    bmz.stateJson(d, 0);
    bmz.stammJson(st);
    check(d["gruppen"].isNull() && !st["gruppen"].isNull(), "Live-Zustand ohne Stammdaten, Stammdaten separat");
    check(!st["szenarien"][0]["liste"].isNull(), "Stammdaten enthalten Szenario-Timeline");
    check(!d["log"][0]["s"].isNull(), "Protokoll enthält Sekunden-Zeitstempel");
    JsonDocument d2;
    bmz.stateJson(d2, bmz.logZaehler());
    check(d2["log"].as<JsonArray>().size() == 0, "Protokoll nur als Ergänzung");
    std::string a1;
    serializeJson(d2, a1);
    check(a1.size() < 3000, "Live-Zustand im Normalfall unter 3 KB");
    printf("     (Sekundentelegramm ohne neue Protokollzeilen: %u Byte)\n", (unsigned)a1.size());
  }
  {
    printf("== FBF per Web & Tagbetrieb (Erkundungszeit)\n");
    bmz.kaltstart();
    bmz.alarm(4, 1, false, "Sim");
    bmz.rueckstellen("FBF per Web");
    check(!(bmz.ledBits() & Proto::LED_RUECKSTELLEN), "Rückstellung 'FBF per Web': LED sofort aus");

    bmz.setErkundungszeit(30, "Sim");
    bmz.alarm(4, 1, false, "Sim");
    check(!bmz.ueAusgeloest && bmz.erkundungsRestSek() > 0, "Tagbetrieb: automatischer Melder verzögert ÜE");
    lauf(31000);
    check(bmz.ueAusgeloest && bmz.erkundungsRestSek() == 0, "Tagbetrieb: ÜE löst nach Erkundungszeit aus");

    bmz.kaltstart();
    bmz.alarm(4, 1, false, "Sim");
    check(!bmz.ueAusgeloest && bmz.erkundungsRestSek() > 0, "Tagbetrieb: Erkundung gestartet");
    lauf(5000);
    bmz.rueckstellen("FBF");
    lauf(35000);
    check(!bmz.ueAusgeloest, "Tagbetrieb: Rückstellung stoppt Erkundungszeit ohne ÜE-Auslösung");

    bmz.kaltstart();
    bmz.alarm(10, 1, false, "Sim");  // MG 10 = HFM
    check(bmz.ueAusgeloest && bmz.erkundungsRestSek() == 0, "Tagbetrieb: Handfeuermelder löst ÜE sofort aus");

    bmz.kaltstart();
    bmz.alarm(4, 1, false, "Sim");
    bmz.alarm(5, 1, false, "Sim");
    check(bmz.ueAusgeloest && bmz.erkundungsRestSek() == 0, "Tagbetrieb: Folgemeldung übersteuert Erkundungszeit");
    bmz.setErkundungszeit(0, "Sim");
    bmz.kaltstart();
  }
  {
    printf("== Vorlagen, Beispielobjekte & Profile\n");
    auto utf8Len = [](const String& s) {
      size_t n = 0;
      const uint8_t* p = (const uint8_t*)s.c_str();
      for (size_t i = 0; i < s.length(); i++)
        if ((p[i] & 0xC0) != 0x80) n++;
      return n;
    };
    String err;
    for (const auto& v : Vorlagen::LISTE) {
      check(bmz.ladeVorlage(v.id, err), (std::string("Vorlage ladbar: ") + v.id).c_str());
      bool lenOk = true;
      for (const auto& g : bmz.gruppen) {
        if (utf8Len(g.text) > 20) lenOk = false;
        for (const auto& m : g.melder)
          if (utf8Len(m.text) > 20) lenOk = false;
      }
      check(lenOk, (std::string("Alle Texte <= 20 Zeichen in Vorlage: ") + v.id).c_str());
      if (strcmp(v.id, "schule") != 0) {
        for (size_t si = 0; si < bmz.szenarien.size(); si++) {
          bmz.startSzenario(si);
          lauf(400UL * 1000UL);
          bool ok = bmz.szenarioIndex() == -1;
          for (const auto& l : bmz.protokoll())
            if (strstr(l.text.c_str(), "unbekannt")) ok = false;
          std::string lbl = std::string(v.id) + " / " + bmz.szenarien[si].name.c_str();
          check(ok, lbl.c_str());
        }
      }
    }
    const char* files[] = {"examples/pflegeheim_st_elisabeth.json",
                           "examples/logistik_rhein_neckar.json",
                           "examples/parkhotel_kurpfalz.json"};
    for (const char* path : files) {
      FILE* fp = fopen(path, "r");
      check(fp != nullptr, (std::string("Beispieldatei vorhanden: ") + path).c_str());
      if (fp) {
        std::string txt;
        char buf[1024];
        size_t nr;
        while ((nr = fread(buf, 1, sizeof buf, fp)) > 0) txt.append(buf, nr);
        fclose(fp);
        check(bmz.applyConfig(String(txt), err), (std::string("Beispieldatei gültig: ") + path).c_str());
      }
    }
    check(bmz.ladeVorlage("pflegeheim", err), "Pflegeheim für Profil-Test laden");
    check(bmz.saveProfile("Test Pflegeheim", err), "Profil im LittleFS gespeichert");
    bmz.restoreDefaultConfig();
    check(strstr(bmz.objekt.c_str(), "Lindenhof") != nullptr, "Zurück auf Standardobjekt");
    JsonDocument pr;
    bmz.profilesJson(pr);
    check(pr["profile"].as<JsonArray>().size() == 1 && pr["vorlagen"].as<JsonArray>().size() == 4,
          "profilesJson liefert 4 Vorlagen und 1 Profil");
    check(bmz.loadProfile("p0", err) && strstr(bmz.objekt.c_str(), "Elisabeth") != nullptr,
          "Gespeichertes Profil wiederhergestellt");
    check(bmz.deleteProfile("p0", err), "Profil gelöscht");
    bmz.restoreDefaultConfig();
  }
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

  printf("== Kalibrierung, Farbtest & Bildlage (180 Grad)\n");
  Preferences::clear();
  g_simRawTaps.clear();
  // 1) Kreuz oben links (24, 24), 2) Kreuz unten rechts (296, 216),
  // 3) Farbtest JA (84, 150), 4) Bildlage DREHEN (236, 150),
  // 5) in gedrehter Lage 3: JA liegt physisch bei (236, 90)
  g_simRawTaps.push_back({462, 596});
  g_simRawTaps.push_back({3437, 3444});
  g_simRawTaps.push_back({1118, 2465});
  g_simRawTaps.push_back({2781, 2465});
  g_simRawTaps.push_back({2781, 1575});
  Screen::calibrate();
  check(Screen::rotation() == 3 && tft.getRotation() == 3,
        "Bildlage im Kalibriermenü auf 180 Grad (3) umgeschaltet");
  Preferences pr;
  pr.begin("fatbox", true);
  check(pr.getUChar("rot", 1) == 3 && pr.getUChar("crot", 1) == 3,
        "Bildlage 3 und Kalibrierungs-Rotation 3 im NVS gespeichert");
  pr.end();
  // Neustart simulieren (ohne Berührung)
  g_simRawTaps.clear();
  g_simTouch = false;
  g_simMs += 300;
  Screen::begin("FAT + Zentrale", "Sim");
  check(Screen::rotation() == 3 && tft.getRotation() == 3,
        "Bildlage 3 bleibt nach Neustart aus NVS aktiv");
  // Touch-Koordinate für logisch (84, 150) in Lage 3 (physisch 2781, 1575) prüfen
  g_simRawTaps.push_back({2781, 1575});
  g_simMs += 20;
  TouchEvent tev = Screen::poll();
  check(tev.type == TouchEvent::DOWN && abs(tev.x - 84) <= 2 && abs(tev.y - 150) <= 2,
        "Touch-Koordinaten bleiben nach Neustart in Lage 3 korrekt gespiegelt");
  g_simRawTaps.clear();
  g_simTouch = false;
  g_simMs += 200;
  Screen::poll();
  Preferences::clear();
  Screen::begin("FAT + Zentrale", "Sim");
  check(Screen::rotation() == 1 && tft.getRotation() == 1,
        "NVS-Reset stellt Standardlage 1 wieder her");

  printf("\n%s (%d Fehler)\n", fehler ? "FEHLGESCHLAGEN" : "ALLE PRÜFUNGEN BESTANDEN", fehler);
  return fehler ? 1 : 0;
}
