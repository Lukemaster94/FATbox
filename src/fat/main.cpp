// FATbox – CYD 1: Feuerwehr-Anzeigetableau (FAT) + simulierte Zentrale
//
// Aufgaben:
//  * BMZ-Logik (bmz.cpp) und Ausbilder-Web-Oberfläche (web.cpp)
//  * WLAN-Access-Point, über den auch das FBF per ESP-NOW angebunden ist
//  * Darstellung als FAT: Erstmeldung, Folgemeldungen blättern, Summer ab, Lampentest
#include <WiFi.h>

#include "bmz.h"
#include "fatbox.h"

void webBegin(const String& ssid, const String& pass);
void webLoop();

using namespace Proto;

// ===========================================================================
//  Funk zum FBF
// ===========================================================================
static uint16_t stateSeq = 0;
static uint16_t ackSeq = 0;
static bool     cmdEmpfangen = false;
static uint32_t lastStateSent = 0;
static uint32_t lastSentRev = 0;
static bool     fbfWarVerbunden = false;

static void sendeZustand() {
  StatePkt p = {};
  fillHeader(p.h, PKT_STATE, ++stateSeq);
  p.leds = bmz.ledBits();
  uint8_t f = 0;
  if (bmz.hupenAktiv()) f |= FLAG_HUPEN;
  if (bmz.hupenStumm) f |= FLAG_HUPEN_STUMM;
  if (bmz.lampentestAktiv()) f |= FLAG_LAMPENTEST;
  if (bmz.schluesselNoetig) f |= FLAG_SCHLUESSEL;
  p.flags = f;
  p.volume = bmz.lautstaerke;
  p.ackSeq = ackSeq;
  p.feuerAnzahl = bmz.feuer.size();
  strncpy(p.objekt, Ui::ascii(bmz.objekt).c_str(), sizeof(p.objekt) - 1);
  Link::send(&p, sizeof(p));
  lastStateSent = millis();
  lastSentRev = bmz.revision;
}

static void funkVerarbeiten() {
  Link::RxItem it;
  while (Link::receive(it)) {
    PktType t;
    if (!checkHeader(it.data, it.len, t)) continue;
    if (t == PKT_CMD) {
      CmdPkt c;
      memcpy(&c, it.data, sizeof(c));
      bmz.fbfLastSeen = millis();
      if (!cmdEmpfangen || c.h.seq != ackSeq) {  // Wiederholungen ignorieren
        cmdEmpfangen = true;
        ackSeq = c.h.seq;
        bmz.fbfBefehl((Cmd)c.cmd, "FBF");
      }
      sendeZustand();  // sofortige Quittung
    } else if (t == PKT_HELLO) {
      HelloPkt h;
      memcpy(&h, it.data, sizeof(h));
      bmz.fbfLastSeen = millis();
      if ((bool)h.aufgeschlossen != bmz.fbfAufgeschlossen)
        bmz.fbfBefehl(h.aufgeschlossen ? CMD_KEY_ON : CMD_KEY_OFF, "FBF");
    }
  }

  bool verbunden = bmz.fbfVerbunden();
  if (verbunden != fbfWarVerbunden) {
    fbfWarVerbunden = verbunden;
    bmz.log(verbunden ? "FBF verbunden" : "Verbindung zum FBF verloren");
    bmz.revision++;
  }

  if (bmz.revision != lastSentRev || millis() - lastStateSent > 250) sendeZustand();

  static uint32_t letzteDiagnose = 0;
  if (millis() - letzteDiagnose > 5000) {
    letzteDiagnose = millis();
    Serial.printf("[fat] FBF %s, Kanal %u, TX %lu (Fehler %lu), RX %lu\n",
                  bmz.fbfVerbunden() ? "verbunden" : "NICHT verbunden", Link::channel(),
                  (unsigned long)Link::stats.tx, (unsigned long)Link::stats.txFehler,
                  (unsigned long)Link::stats.rx);
  }
}

// ===========================================================================
//  FAT-Oberfläche
// ===========================================================================
enum Kat : uint8_t { K_FEUER = 0, K_STOER = 1, K_ABSCH = 2, K_INFO = 3 };

static const Rect PILL[4] = {{2, 2, 76, 32}, {81, 2, 76, 32}, {160, 2, 76, 32}, {239, 2, 79, 32}};
static const Rect CONTENT = {0, 37, SCREEN_W, 150};
static const Rect STATUSZEILE = {0, 188, SCREEN_W, 16};
static const Rect BTN_PREV = {2, 206, 60, 32};
static const Rect BTN_NEXT = {66, 206, 60, 32};
static const Rect BTN_SUMMER = {130, 206, 100, 32};
static const Rect BTN_TEST = {234, 206, 84, 32};

static Kat      kat = K_INFO;
static int      idx = 0;
static uint32_t gezeichnetRev = 0;
static size_t   letzteFeuerAnzahl = 0;
static size_t   letzteStoerAnzahl = 0;
static bool     blink = false;
static uint32_t blinkZeit = 0;
static int      gedrueckt = -1;     // 0..3 Pill, 10..13 Buttons
static int      lampenPhase = -1;
static String   apSsid;
static uint32_t letzteUhr = 0;

static size_t anzahl(Kat k) {
  switch (k) {
    case K_FEUER: return bmz.feuer.size();
    case K_STOER: return bmz.stoerungen.size();
    case K_ABSCH: return bmz.abschaltungen.size();
    default:      return 0;
  }
}

static bool summerLaeuft() {
  return !bmz.summerAb && (!bmz.feuer.empty() || !bmz.stoerungen.empty());
}

// ---------------------------------------------------------------------------
static void zeichnePill(int i) {
  const Rect& r = PILL[i];
  bool lampTest = bmz.lampentestAktiv();
  uint16_t on, off, txtOn;
  const char* label;
  size_t n = 0;
  bool an;
  switch (i) {
    case 0:  label = "FEUER";     on = Ui::C_RED;    off = Ui::C_RED_DARK; txtOn = TFT_WHITE; n = bmz.feuer.size(); an = n > 0; break;
    case 1:  label = "STOERUNG";  on = Ui::C_YELLOW; off = Ui::C_YEL_DARK; txtOn = TFT_BLACK; n = bmz.stoerungen.size(); an = n > 0; break;
    case 2:  label = "ABSCHALT."; on = Ui::C_YELLOW; off = Ui::C_YEL_DARK; txtOn = TFT_BLACK; n = bmz.abschaltungen.size(); an = n > 0; break;
    default: label = "BETRIEB";   on = Ui::C_GREEN;  off = Ui::C_GRN_DARK; txtOn = TFT_BLACK; an = true; break;
  }
  if (lampTest) an = true;
  // Feuer blinkt, solange der Summer nicht quittiert ist
  if (i == 0 && an && !lampTest && !bmz.summerAb && !blink) an = false;

  uint16_t bg = an ? on : Ui::C_PANEL;
  tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, bg);
  bool sel = (int)kat == i;
  tft.drawRoundRect(r.x, r.y, r.w, r.h, 5, sel ? TFT_WHITE : off);
  if (sel) tft.drawRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, 4, TFT_WHITE);

  tft.setTextFont(2);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(an ? txtOn : (n ? on : Ui::C_DIM), bg);
  if (i < 3) {
    tft.drawString(label, r.x + r.w / 2, r.y + 10);
    tft.setTextFont(2);
    tft.drawString(String(n), r.x + r.w / 2, r.y + 24);
  } else {
    tft.drawString(label, r.x + r.w / 2, r.y + 10);
    tft.drawString(Bmz::zeitText(millis(), false), r.x + r.w / 2, r.y + 24);
  }
}

static void zeichneKopf() {
  for (int i = 0; i < 4; i++) zeichnePill(i);
}

// ---------------------------------------------------------------------------
static void streifen(const String& links, const String& rechts, uint16_t bg, uint16_t fg) {
  tft.fillRect(CONTENT.x, CONTENT.y, CONTENT.w, 24, bg);
  tft.setFreeFont(&FreeSansBold9pt7b);
  tft.setTextColor(fg, bg);
  tft.setTextDatum(ML_DATUM);
  tft.drawString(links, 8, CONTENT.y + 12);
  tft.setTextDatum(MR_DATUM);
  tft.drawString(rechts, SCREEN_W - 8, CONTENT.y + 12);
}

static void zeichneMeldung(const Meldung& m, int i, int n) {
  tft.fillRect(CONTENT.x, CONTENT.y, CONTENT.w, CONTENT.h, TFT_BLACK);

  String titel;
  uint16_t bg, fg;
  if (m.art == Art::FEUER) {
    titel = i == 0 ? "ERSTMELDUNG" : (i == n - 1 ? "LETZTE MELDUNG" : "FOLGEMELDUNG");
    bg = Ui::C_RED;
    fg = TFT_WHITE;
  } else if (m.art == Art::STOERUNG) {
    titel = "STOERUNG";
    bg = Ui::C_YELLOW;
    fg = TFT_BLACK;
  } else {
    titel = "ABSCHALTUNG";
    bg = Ui::C_YELLOW;
    fg = TFT_BLACK;
  }
  streifen(titel, String(i + 1) + " / " + String(n), bg, fg);

  const int16_t W = SCREEN_W - 16;
  tft.setTextDatum(TL_DATUM);

  // Meldergruppe / Melder
  char mgBuf[24];
  if (m.mg == 0) snprintf(mgBuf, sizeof(mgBuf), "SYSTEM");
  else if (m.melder) snprintf(mgBuf, sizeof(mgBuf), "MG %03u / %02u", m.mg, m.melder);
  else snprintf(mgBuf, sizeof(mgBuf), "MG %03u", m.mg);
  tft.setFreeFont(&FreeSansBold18pt7b);
  tft.setTextColor(m.art == Art::FEUER ? Ui::C_RED : Ui::C_YELLOW, TFT_BLACK);
  tft.drawString(mgBuf, 8, CONTENT.y + 29);

  tft.setFreeFont(&FreeSansBold12pt7b);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(TR_DATUM);
  tft.drawString(Bmz::zeitText(m.ms, false), SCREEN_W - 8, CONTENT.y + 34);
  tft.setTextDatum(TL_DATUM);

  // Art des Melders
  tft.setFreeFont(&FreeSans9pt7b);
  tft.setTextColor(Ui::C_DIM, TFT_BLACK);
  String art;
  if (m.art == Art::FEUER) art = Ui::ascii(typLang(m.typ));
  else if (m.art == Art::STOERUNG) art = m.mg ? "Stoerung Meldergruppe" : "Stoerung Zentrale";
  else art = "Meldergruppe abgeschaltet";
  tft.drawString(art, 8, CONTENT.y + 62);

  // Texte
  tft.setFreeFont(&FreeSansBold12pt7b);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(Ui::fit(Ui::ascii(m.text1), W), 8, CONTENT.y + 82);
  if (m.text2.length()) {
    tft.setFreeFont(&FreeSans12pt7b);
    tft.drawString(Ui::fit(Ui::ascii(m.text2), W), 8, CONTENT.y + 106);
  }

  // Laufkarte
  if (m.laufkarte) {
    tft.setFreeFont(&FreeSansBold9pt7b);
    tft.setTextColor(Ui::C_YELLOW, TFT_BLACK);
    tft.drawString("Laufkarte Nr. " + String(m.laufkarte), 8, CONTENT.y + 132);
  }
}

static const int16_t UHR_Y = 37 + 92;

static void zeichneUhr() {
  tft.fillRect(0, UHR_Y, SCREEN_W, 28, TFT_BLACK);
  tft.setFreeFont(&FreeSansBold18pt7b);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(TC_DATUM);
  tft.drawString(Bmz::zeitText(millis()), SCREEN_W / 2, UHR_Y);
  letzteUhr = millis() / 1000;
}

// Verbindungsstatus + Funk-Diagnose (wird im Normalbetrieb jede Sekunde aktualisiert)
static void zeichneFunk() {
  char buf[64];
  snprintf(buf, sizeof(buf), "%s | Kanal %u | TX %lu RX %lu",
           bmz.fbfVerbunden() ? "FBF verbunden" : "FBF NICHT verbunden", Link::channel(),
           (unsigned long)Link::stats.tx, (unsigned long)Link::stats.rx);
  tft.fillRect(0, CONTENT.y + 139, SCREEN_W, 10, TFT_BLACK);
  tft.setTextFont(1);
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(bmz.fbfVerbunden() ? Ui::C_GREEN : Ui::C_YELLOW, TFT_BLACK);
  tft.drawString(buf, SCREEN_W / 2, CONTENT.y + 140);
}

static void zeichneInfo() {
  tft.fillRect(CONTENT.x, CONTENT.y, CONTENT.w, CONTENT.h, TFT_BLACK);
  bool normal = bmz.feuer.empty() && bmz.stoerungen.empty() && bmz.abschaltungen.empty();
  streifen(normal ? "NORMALBETRIEB" : "UEBERSICHT", "FAT", Ui::C_GREEN, TFT_BLACK);

  tft.setTextDatum(TC_DATUM);
  String obj = Ui::ascii(bmz.objekt);
  tft.setFreeFont(&FreeSansBold12pt7b);
  if (tft.textWidth(obj) > SCREEN_W - 16) tft.setFreeFont(&FreeSansBold9pt7b);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(Ui::fit(obj, SCREEN_W - 16), SCREEN_W / 2, CONTENT.y + 34);
  tft.setFreeFont(&FreeSans9pt7b);
  tft.setTextColor(Ui::C_DIM, TFT_BLACK);
  tft.drawString(Ui::fit(Ui::ascii(bmz.adresse), SCREEN_W - 16), SCREEN_W / 2, CONTENT.y + 60);

  zeichneUhr();

  tft.setTextFont(1);
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(Ui::C_DIM, TFT_BLACK);
  tft.drawString("WLAN " + apSsid + "  -  http://" + WiFi.softAPIP().toString(), SCREEN_W / 2,
                 CONTENT.y + 128);
  zeichneFunk();
}

static void zeichneInhalt() {
  if (bmz.lampentestAktiv()) return;
  size_t n = anzahl(kat);
  if (kat == K_INFO || n == 0) {
    zeichneInfo();
    return;
  }
  if (idx >= (int)n) idx = n - 1;
  zeichneMeldung(bmz.liste((Art)kat)[idx], idx, n);
}

static void zeichneStatus() {
  tft.fillRect(STATUSZEILE.x, STATUSZEILE.y, STATUSZEILE.w, STATUSZEILE.h, TFT_BLACK);
  struct Teil {
    const char* text;
    uint16_t farbe;
    bool an;
  } teile[] = {
      {"UE AUSGELOEST", Ui::C_RED, bmz.ueAusgeloest},
      {"LOESCHANLAGE", Ui::C_RED, bmz.loeschanlage},
      {"UE AB", Ui::C_YELLOW, bmz.ueAb},
      {"AKUSTIK AB", Ui::C_YELLOW, bmz.akustikAb},
      {"BFS AB", Ui::C_YELLOW, bmz.bfsAb},
      {"SUMMER AB", Ui::C_DIM, bmz.summerAb && (!bmz.feuer.empty() || !bmz.stoerungen.empty())},
      {"FBF OFFLINE", Ui::C_BLUE, !bmz.fbfVerbunden()},
  };
  tft.setTextFont(2);
  tft.setTextDatum(TL_DATUM);
  int16_t x = 4;
  for (auto& t : teile) {
    if (!t.an) continue;
    int16_t w = tft.textWidth(t.text);
    if (x + w > SCREEN_W) break;
    tft.setTextColor(t.farbe, TFT_BLACK);
    tft.drawString(t.text, x, STATUSZEILE.y);
    x += w + 10;
  }
}

static void pfeil(const Rect& r, bool links, bool aktiv, bool pressed) {
  Ui::drawButton(r, "", Ui::C_BUTTON, TFT_BLACK, nullptr, pressed, 0x4208);
  uint16_t c = aktiv ? TFT_BLACK : 0x9CD3;
  int16_t cx = r.x + r.w / 2, cy = r.y + r.h / 2;
  if (links) tft.fillTriangle(cx + 8, cy - 9, cx + 8, cy + 9, cx - 9, cy, c);
  else tft.fillTriangle(cx - 8, cy - 9, cx - 8, cy + 9, cx + 9, cy, c);
}

static void zeichneTasten() {
  bool blaettern = kat != K_INFO && anzahl(kat) > 1;
  pfeil(BTN_PREV, true, blaettern, gedrueckt == 10);
  pfeil(BTN_NEXT, false, blaettern, gedrueckt == 11);
  bool s = summerLaeuft();
  Ui::drawButton(BTN_SUMMER, "Summer ab", s ? Ui::C_YELLOW : Ui::C_BUTTON, TFT_BLACK,
                 &FreeSansBold9pt7b, gedrueckt == 12, 0x4208);
  Ui::drawButton(BTN_TEST, "Lampen-\ntest", Ui::C_BUTTON, TFT_BLACK, nullptr, gedrueckt == 13, 0x4208);
}

static void zeichneAlles() {
  tft.fillScreen(TFT_BLACK);
  zeichneKopf();
  zeichneInhalt();
  zeichneStatus();
  zeichneTasten();
  gezeichnetRev = bmz.revision;
}

static void zeichneLampentest() {
  uint32_t rest = bmz.lampentestBis - millis();
  int phase = 2 - (int)(rest / 1000);  // 0,1,2
  if (phase == lampenPhase) return;
  lampenPhase = phase;
  const uint16_t farben[3] = {TFT_WHITE, Ui::C_RED, Ui::C_YELLOW};
  zeichneKopf();
  tft.fillRect(CONTENT.x, CONTENT.y, CONTENT.w, CONTENT.h + STATUSZEILE.h + 1, farben[phase]);
  Ui::drawCentered(CONTENT, "LAMPENTEST", &FreeSansBold18pt7b, phase == 1 ? TFT_WHITE : TFT_BLACK,
                   farben[phase]);
}

// ---------------------------------------------------------------------------
static void kategorieAnpassen() {
  // neue Brandmeldung -> zur Erstmeldung springen
  size_t nf = bmz.feuer.size();
  if (nf > letzteFeuerAnzahl) {
    kat = K_FEUER;
    idx = 0;
  }
  letzteFeuerAnzahl = nf;

  // neue Störung (ohne Brand) -> Störungsanzeige
  size_t ns = bmz.stoerungen.size();
  if (ns > letzteStoerAnzahl && nf == 0) {
    kat = K_STOER;
    idx = ns - 1;
  }
  letzteStoerAnzahl = ns;

  // leere Kategorie verlassen
  if (kat != K_INFO && anzahl(kat) == 0) {
    idx = 0;
    if (!bmz.feuer.empty()) kat = K_FEUER;
    else if (!bmz.stoerungen.empty()) kat = K_STOER;
    else if (!bmz.abschaltungen.empty()) kat = K_ABSCH;
    else kat = K_INFO;
  }
  if (kat == K_INFO && !bmz.feuer.empty() && millis() - Screen::lastTouchMs() > 30000) {
    kat = K_FEUER;
    idx = 0;
  }
  // nach 30 s ohne Bedienung zurück zur Erstmeldung
  if (!bmz.feuer.empty() && (kat != K_FEUER || idx != 0) &&
      millis() - Screen::lastTouchMs() > 30000) {
    kat = K_FEUER;
    idx = 0;
  }
}

static void beiBeruehrung(const TouchEvent& ev) {
  if (ev.type == TouchEvent::DOWN) {
    int hit = -1;
    for (int i = 0; i < 4; i++)
      if (PILL[i].contains(ev.x, ev.y)) hit = i;
    if (BTN_PREV.contains(ev.x, ev.y)) hit = 10;
    if (BTN_NEXT.contains(ev.x, ev.y)) hit = 11;
    if (BTN_SUMMER.contains(ev.x, ev.y)) hit = 12;
    if (BTN_TEST.contains(ev.x, ev.y)) hit = 13;
    if (hit < 0) return;
    Sound::click();
    gedrueckt = hit;

    Kat altKat = kat;
    int altIdx = idx;
    size_t n = anzahl(kat);
    switch (hit) {
      case 0: case 1: case 2:
        if (anzahl((Kat)hit) > 0) {
          kat = (Kat)hit;
          idx = 0;
        }
        break;
      case 3:  kat = K_INFO; break;
      case 10: if (n > 1) idx = (idx + n - 1) % n; break;
      case 11: if (n > 1) idx = (idx + 1) % n; break;
      case 12: bmz.summerQuittieren("FAT"); break;
      case 13: bmz.lampentest(); lampenPhase = -1; break;
    }
    if (kat != altKat || idx != altIdx) {
      zeichneKopf();
      zeichneInhalt();
    }
    zeichneTasten();
  } else if (ev.type == TouchEvent::UP && gedrueckt >= 0) {
    gedrueckt = -1;
    zeichneTasten();
  }
}

static void tonUndLed() {
  Sound::setVolume(bmz.lautstaerke);
  Sound::Pattern p = Sound::OFF;
  if (bmz.lampentestAktiv()) p = Sound::SUMMER_FEUER;
  else if (bmz.summerStumm) p = Sound::OFF;
  else if (!bmz.summerAb && !bmz.feuer.empty()) p = Sound::SUMMER_FEUER;
  else if (!bmz.summerAb && !bmz.stoerungen.empty()) p = Sound::SUMMER_STOERUNG;
  Sound::setPattern(p);
  Sound::update();

  if (!bmz.feuer.empty()) RgbLed::set(blink, false, false);
  else if (!bmz.stoerungen.empty()) RgbLed::set(true, true, false);
  else RgbLed::set(false, blink && !bmz.fbfVerbunden() ? false : true, false);
}

// ===========================================================================
void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println(F("\nFATbox - FAT / Zentrale v" FATBOX_VERSION));

  RgbLed::begin();
  Sound::begin();
  Screen::begin("FAT + Zentrale", "Feuerwehr-Anzeigetableau");

  bmz.begin();

  // WLAN-Access-Point für Ausbilder-Handy + ESP-NOW zum FBF
  apSsid = bmz.wlanSsid;
  if (!apSsid.length()) {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char buf[16];
    snprintf(buf, sizeof(buf), "FATbox-%02X%02X", mac[4], mac[5]);
    apSsid = buf;
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // schon vor dem AP-Start drosseln
  const char* pass = bmz.wlanPass.length() >= 8 ? bmz.wlanPass.c_str() : nullptr;
  WiFi.softAP(apSsid.c_str(), pass, FATBOX_CHANNEL);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // kleinere Stromspitze, reicht fuer einen Raum
  delay(100);
  bmz.log("WLAN " + apSsid + " aktiv, http://" + WiFi.softAPIP().toString());

  Link::begin(true);
  webBegin(apSsid, bmz.wlanPass);

  zeichneAlles();
}

void loop() {
  uint32_t now = millis();

  webLoop();
  funkVerarbeiten();
  bmz.update();

  if (now - blinkZeit >= 500) {
    blinkZeit = now;
    blink = !blink;
    if (!bmz.lampentestAktiv()) {
      if (!bmz.feuer.empty() && !bmz.summerAb) zeichnePill(0);
    }
  }

  beiBeruehrung(Screen::poll());

  if (bmz.lampentestAktiv()) {
    zeichneLampentest();
  } else {
    if (lampenPhase >= 0) {
      lampenPhase = -1;
      zeichneAlles();
    }
    if (bmz.revision != gezeichnetRev) {
      kategorieAnpassen();
      zeichneKopf();
      zeichneInhalt();
      zeichneStatus();
      zeichneTasten();
      gezeichnetRev = bmz.revision;
    } else {
      Kat k = kat;
      int i = idx;
      kategorieAnpassen();
      if (k != kat || i != idx) {
        zeichneKopf();
        zeichneInhalt();
        zeichneTasten();
      }
    }
    // Uhr im Normalbetrieb / Pill "Betrieb" jede Sekunde bzw. Minute aktualisieren
    if (now / 1000 != letzteUhr) {
      letzteUhr = now / 1000;
      if (kat == K_INFO || anzahl(kat) == 0) {
        zeichneUhr();
        zeichneFunk();
      }
      if (letzteUhr % 60 == 0 || letzteUhr % 5 == 0) zeichnePill(3);
    }
  }

  tonUndLed();
}
