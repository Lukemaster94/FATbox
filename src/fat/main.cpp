// FATbox – CYD 1: Feuerwehr-Anzeigetableau (FAT) + simulierte Zentrale
//
// Aufgaben:
//  * BMZ-Logik (bmz.cpp) und Ausbilder-Web-Oberfläche (web.cpp)
//  * WLAN-Access-Point, über den auch das FBF per ESP-NOW angebunden ist
//  * Darstellung als FAT nach DIN 14662 (erste/letzte Meldung, Anzeigeebene, Summer ab/Test)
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
static uint32_t gezeichnetRev = 0;   // zuletzt auf dem FAT gezeichnete Revision

static void sendeZustand() {
  StatePkt p = {};
  fillHeader(p.h, PKT_STATE, ++stateSeq);
  p.leds = bmz.ledBits();
  uint8_t f = 0;
  if (bmz.hupenAktiv()) f |= FLAG_HUPEN;
  if (bmz.hupenStumm) f |= FLAG_HUPEN_STUMM;
  if (bmz.schluesselNoetig) f |= FLAG_SCHLUESSEL;
  if (bmz.lampentestAktiv()) f |= FLAG_LAMPENTEST;
  p.flags = f;
  p.volume = bmz.lautstaerke;
  p.ackSeq = ackSeq;
  p.feuerAnzahl = bmz.feuer.size();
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
    // Web-Oberfläche aktualisieren. Das FAT selbst zeigt den Funkstatus nur in der
    // Ausbilderzeile (wird jede Sekunde gezeichnet): kein Neuzeichnen und kein
    // Einschalten der LCD-Beleuchtung bei jedem Verbindungswechsel.
    bool fatAktuell = gezeichnetRev == bmz.revision;
    bmz.revision++;
    if (fatAktuell) gezeichnetRev = bmz.revision;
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
//  FAT-Oberfläche nach DIN 14662
//
//  * LCD-Punktmatrix 4 x 20 Zeichen: oben die zeitlich erste, unten die letzte
//    Meldung der angezeigten Ebene (je 2 Zeilen)
//  * Sammel-LEDs Betrieb / Alarm / Störung / Abschaltung
//    (an = Ebene wird angezeigt, blinkend = Meldungen vorhanden, aber nicht angezeigt)
//  * Tasten: "weitere Meldungen" (auf/ab, mit LED), "Anzeigeebene",
//    "Summer ab / Test" (>= 5 s halten = Anzeigentest)
//  * Rückschaltung auf erste/letzte Meldung bzw. Alarmebene nach 30 s
//  * LCD-Beleuchtung 10 s nach Bedienung/Ereignis, bei Alarm dauerhaft
// ===========================================================================
#ifdef FATBOX_SIM
#include <Fonts/glcdfont.c>
#endif

enum Ebene : uint8_t { E_ALARM = 0, E_STOER = 1, E_ABSCH = 2, E_NORMAL = 3 };

// Gehäuse / Farben
static constexpr uint16_t C_HAUS      = 0xA8E3;  // RAL 3000 feuerrot
static constexpr uint16_t C_HAUS_DUN  = 0x6841;
static constexpr uint16_t C_LCD_HELL  = 0x9E25;  // gelbgrün beleuchtet
static constexpr uint16_t C_ZELL_HELL = 0x95C5;
static constexpr uint16_t C_PKT_HELL  = 0x1943;
static constexpr uint16_t C_LCD_DUNK  = 0x6BE9;  // unbeleuchtet
static constexpr uint16_t C_ZELL_DUNK = 0x63A9;
static constexpr uint16_t C_PKT_DUNK  = 0x1923;
static constexpr uint16_t C_TASTE     = 0xC638;
static constexpr uint16_t C_TASTE_PR  = 0x8C51;

// LCD-Geometrie: Punkt 2 px, Zeichen 5x8 Punkte, Raster 12 x 19 px
static constexpr int16_t LCD_X = 69, LCD_Y = 31;
static constexpr int16_t ZCH_W = 12, ZEILE_H = 19;
static const Rect LCD_RAHMEN = {60, 22, 256, 91};

// Tasten
static const Rect T_AUF   = {8, 140, 62, 54};
static const Rect T_AB    = {76, 140, 62, 54};
static const Rect T_EBENE = {160, 140, 74, 54};
static const Rect T_SUMMER = {240, 140, 74, 54};
enum { TK_AUF = 0, TK_AB, TK_EBENE, TK_SUMMER };

static Ebene    gewaehlt = E_NORMAL;   // per Taste gewählte Ebene (E_NORMAL = automatisch)
static int      idx = 0;               // oben angezeigte Meldung
static uint32_t letzteBedienung = 0;
static uint32_t letztesEreignis = 0;
static size_t   letzteFeuerAnzahl = 0;
static bool     blink = false;
static uint32_t blinkZeit = 0;
static int      gedrueckt = -1;
static bool     testLaeuft = false;     // Anzeigentest
static uint32_t testBis = 0;
static bool     summerTasteLang = false;
static String   apSsid;
static String   lcdIst[4];             // aktuell gezeichneter LCD-Inhalt
static bool     lcdHellIst = false;
static uint8_t  lebenszeichen = 0;

static std::vector<Meldung>* listeVon(Ebene e) {
  switch (e) {
    case E_ALARM: return &bmz.feuer;
    case E_STOER: return &bmz.stoerungen;
    case E_ABSCH: return &bmz.abschaltungen;
    default:      return nullptr;
  }
}

static size_t anzahl(Ebene e) {
  auto* l = listeVon(e);
  return l ? l->size() : 0;
}

// Angezeigte Ebene: gewählte (falls noch Meldungen), sonst Alarm bzw. Normalanzeige
static Ebene ebene() {
  if (gewaehlt != E_NORMAL && anzahl(gewaehlt)) return gewaehlt;
  return bmz.feuer.empty() ? E_NORMAL : E_ALARM;
}

static bool anzeigentest() { return testLaeuft || bmz.lampentestAktiv(); }

// ---------------------------------------------------------------------------
//  LCD-Punktmatrix
// ---------------------------------------------------------------------------
// UTF-8 -> Zeichensatz des LCD (CP437: Umlaute vorhanden)
static String lcdText(const String& in) {
  String out;
  const uint8_t* s = (const uint8_t*)in.c_str();
  size_t n = in.length();
  for (size_t i = 0; i < n; i++) {
    uint8_t c = s[i];
    if (c < 0x80) {
      out += (char)c;
    } else if (c == 0xC3 && i + 1 < n) {
      switch (s[++i]) {
        case 0xA4: out += (char)0x84; break;  // ä
        case 0xB6: out += (char)0x94; break;  // ö
        case 0xBC: out += (char)0x81; break;  // ü
        case 0x84: out += (char)0x8E; break;  // Ä
        case 0x96: out += (char)0x99; break;  // Ö
        case 0x9C: out += (char)0x9A; break;  // Ü
        case 0x9F: out += (char)0xE0; break;  // ß (Adafruit-Zeichensatz um 1 verschoben)
        case 0xA9: out += (char)0x82; break;  // é
        default:   out += '?'; break;
      }
    } else if (c == 0xC2 && i + 1 < n) {
      out += s[++i] == 0xB0 ? (char)0xF7 : ' ';  // ° (verschoben)
    } else if (c == 0xE2 && i + 2 < n) {
      i += 2;
      out += '-';
    } else {
      if ((c & 0xE0) == 0xC0) i += 1;
      else if ((c & 0xF0) == 0xE0) i += 2;
      else if ((c & 0xF8) == 0xF0) i += 3;
      out += '?';
    }
  }
  return out;
}

static String fest(const String& lcd, size_t breite = 20) {
  String s = lcd.substring(0, breite);
  while (s.length() < breite) s += ' ';
  return s;
}

static void lcdZeichen(int16_t x, int16_t y, uint8_t c, bool alle, bool hell) {
  uint16_t zelle = hell ? C_ZELL_HELL : C_ZELL_DUNK;
  uint16_t punkt = hell ? C_PKT_HELL : C_PKT_DUNK;
  tft.fillRect(x, y, 10, 16, alle ? punkt : zelle);
  if (alle || c == ' ') return;
  for (int col = 0; col < 5; col++) {
    uint8_t bits = font[c * 5 + col];
    int row = 0;
    while (row < 8) {
      if (!(bits & (1 << row))) {
        row++;
        continue;
      }
      int start = row;
      while (row < 8 && (bits & (1 << row))) row++;
      tft.fillRect(x + col * 2, y + start * 2, 2, (row - start) * 2, punkt);
    }
  }
}

static void lcdZeile(int z, const String& lcd, bool alle, bool hell, bool erzwingen) {
  String t = fest(lcd);
  if (!erzwingen && t == lcdIst[z]) return;
  for (int i = 0; i < 20; i++) {
    if (!erzwingen && lcdIst[z].length() == 20 && lcdIst[z][i] == t[i]) continue;
    lcdZeichen(LCD_X + i * ZCH_W, LCD_Y + z * ZEILE_H, (uint8_t)t[i], alle, hell);
  }
  lcdIst[z] = t;
}

static String rechtsbuendig(const String& links, const String& rechts) {
  String l = links.substring(0, 20);
  int frei = 20 - (int)l.length() - (int)rechts.length();
  if (frei < 1) return (l.substring(0, 19 - rechts.length()) + " " + rechts).substring(0, 20);
  String s = l;
  for (int i = 0; i < frei; i++) s += ' ';
  return s + rechts;
}

// Erste Zeile einer Meldung: Gruppe/Melder im Format GGGGG/MM, Art, Zustand
static String kopfzeile(const Meldung& m) {
  const char* zustand = m.art == Art::FEUER ? "Feuer" : (m.art == Art::STOERUNG ? "St\x94rung" : "Abschalt.");
  char buf[24];
  if (m.mg == 0) snprintf(buf, sizeof(buf), "Zentrale");
  else if (m.melder) snprintf(buf, sizeof(buf), "%5u/%02u %s", m.mg, m.melder,
                              m.art == Art::FEUER ? typKurz(m.typ) : "");
  else snprintf(buf, sizeof(buf), "%5u", m.mg);
  return rechtsbuendig(buf, zustand);
}

// Zweite Zeile einer Meldung: Meldertext (Einbauort), sonst Gruppentext.
// Mit einstellungen.fatText = "gruppe" immer der Gruppentext.
static String zusatzText(const Meldung& m) {
  if (bmz.fatMelderText && m.text2.length()) return lcdText(m.text2);
  return lcdText(m.text1);
}

static void lcdMeldungen(String z[4]) {
  Ebene e = ebene();
  if (e == E_NORMAL) {
    // Normalanzeige: Objektname (umbrochen), Datum/Uhrzeit, Lebenszeichen
    String obj = lcdText(bmz.objekt);
    z[0] = obj;
    z[1] = "";
    if (obj.length() > 20) {
      int cut = obj.lastIndexOf(' ', 20);
      if (cut <= 0) cut = 20;
      z[0] = obj.substring(0, cut);
      z[1] = obj.substring(cut + (obj[cut] == ' ' ? 1 : 0));
    }
    z[2] = "";
    if (Bmz::uhrzeitGesetzt()) {
      time_t t = time(nullptr);
      struct tm lt;
      localtime_r(&t, &lt);
      char d[12], u[8];
      strftime(d, sizeof d, "%d.%m.%Y", &lt);
      strftime(u, sizeof u, "%H:%M", &lt);
      z[2] = rechtsbuendig(d, u);
    }
    String l;
    for (int i = 0; i < 20; i++) l += (i == lebenszeichen) ? '_' : ' ';
    z[3] = l;
    return;
  }
  auto& v = *listeVon(e);
  size_t n = v.size();
  if (idx > (int)n - 2) idx = max(0, (int)n - 2);
  const Meldung& oben = v[n == 1 ? 0 : idx];
  z[0] = kopfzeile(oben);
  z[1] = zusatzText(oben);
  if (n >= 2) {
    z[2] = kopfzeile(v[n - 1]);
    z[3] = zusatzText(v[n - 1]);
  } else {
    z[2] = "";
    z[3] = "";
  }
}

static bool lcdHell() {
  return anzeigentest() || !bmz.feuer.empty() || millis() - letzteBedienung < 10000 ||
         millis() - letztesEreignis < 10000;
}

static void zeichneLcd(bool erzwingen = false) {
  bool alle = anzeigentest();
  bool hell = lcdHell();
  if (hell != lcdHellIst) {
    lcdHellIst = hell;
    erzwingen = true;
  }
  if (erzwingen) {
    tft.fillRect(LCD_RAHMEN.x + 3, LCD_RAHMEN.y + 3, LCD_RAHMEN.w - 6, LCD_RAHMEN.h - 6,
                 hell ? C_LCD_HELL : C_LCD_DUNK);
    for (auto& z : lcdIst) z = "";
  }
  String z[4];
  if (alle) {
    for (auto& t : z) t = "                    ";
    if (erzwingen || lcdIst[0] != "~ALLE~")
      for (int i = 0; i < 4; i++) lcdZeile(i, z[i], true, hell, true);
    lcdIst[0] = "~ALLE~";
    return;
  }
  lcdMeldungen(z);
  bool neu = erzwingen || lcdIst[0] == "~ALLE~";
  for (int i = 0; i < 4; i++) lcdZeile(i, z[i], false, hell, neu);
}

// ---------------------------------------------------------------------------
//  Sammel-LEDs und Tasten
// ---------------------------------------------------------------------------
struct LedPos {
  int16_t x, w;
  const char* text;
};
static const LedPos LEDS[4] = {{4, 70, "Betrieb"}, {74, 64, "Alarm"}, {138, 80, "Störung"},
                               {218, 100, "Abschaltung"}};
static constexpr int16_t LED_Y = 126;

static void zeichneLeds() {
  bool test = anzeigentest();
  Ebene e = ebene();
  const uint16_t an[4] = {Ui::C_GREEN, Ui::C_RED, Ui::C_YELLOW, Ui::C_YELLOW};
  const uint16_t aus[4] = {Ui::C_GRN_DARK, Ui::C_RED_DARK, Ui::C_YEL_DARK, Ui::C_YEL_DARK};
  for (int i = 0; i < 4; i++) {
    bool ein;
    if (test) ein = true;
    else if (i == 0) ein = millis() > 4000 || blink;  // Betrieb (blinkt beim Systemanlauf)
    else {
      Ebene le = (Ebene)(i - 1);
      size_t n = anzahl(le);
      ein = n && (e == le || blink);  // angezeigt = Dauerlicht, sonst blinkend
    }
    Ui::drawLed(LEDS[i].x + 9, LED_Y, 6, an[i], aus[i], ein);
  }
}

static void zeichneLedBeschriftung() {
  for (auto& l : LEDS) Ui::drawText2(l.text, l.x + 19, LED_Y, ML_DATUM, TFT_WHITE, C_HAUS);
}

static void taste(const Rect& r, bool pressed) {
  tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, pressed ? C_TASTE_PR : C_TASTE);
  tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, 0x4208);
}

static void pfeilTaste(const Rect& r, bool auf, bool ledAn, bool pressed) {
  taste(r, pressed);
  int16_t cx = r.x + r.w / 2, cy = r.y + r.h / 2 + 6;
  if (auf) tft.fillTriangle(cx - 12, cy + 7, cx + 12, cy + 7, cx, cy - 9, TFT_BLACK);
  else tft.fillTriangle(cx - 12, cy - 9, cx + 12, cy - 9, cx, cy + 7, TFT_BLACK);
  // integrierte LED: leuchtet, wenn in dieser Richtung weitere Meldungen abrufbar sind
  tft.fillRoundRect(cx - 9, r.y + 6, 18, 6, 2, ledAn ? Ui::C_YELLOW : Ui::C_YEL_DARK);
}

// Zeichnet eine einzelne Taste (beim Drücken/Loslassen nur diese, sonst flackert die Anzeige)
// Zuletzt gezeichneter Zustand je Taste (gedrückt, LED). Unveränderte Tasten werden nicht
// neu gezeichnet, sonst blitzen sie bei jeder Zustandsänderung der Anlage kurz auf.
static int8_t tasteGezDruck[4] = {-1, -1, -1, -1};
static int8_t tasteGezLed[4] = {-1, -1, -1, -1};

static void zeichneTaste(int k, bool erzwingen = false) {
  Ebene e = ebene();
  size_t n = anzahl(e);
  bool test = anzeigentest();
  bool druck = gedrueckt == k;
  bool led = false;
  if (k == TK_AUF) led = test || (n > 2 && idx > 0);
  if (k == TK_AB) led = test || (n > 2 && idx < (int)n - 2);
  if (!erzwingen && tasteGezDruck[k] == druck && tasteGezLed[k] == led) return;
  tasteGezDruck[k] = druck;
  tasteGezLed[k] = led;
  switch (k) {
    case TK_AUF:
      pfeilTaste(T_AUF, true, led, druck);
      break;
    case TK_AB:
      pfeilTaste(T_AB, false, led, druck);
      break;
    case TK_EBENE: {
      taste(T_EBENE, gedrueckt == TK_EBENE);
      uint16_t bg = gedrueckt == TK_EBENE ? C_TASTE_PR : C_TASTE;
      Ui::drawCentered(T_EBENE, "Anzeige-\nebene", nullptr, TFT_BLACK, bg);
      break;
    }
    case TK_SUMMER: {
      taste(T_SUMMER, gedrueckt == TK_SUMMER);
      uint16_t bg = gedrueckt == TK_SUMMER ? C_TASTE_PR : C_TASTE;
      Ui::drawCentered(T_SUMMER, "Summer ab\nTest", nullptr, TFT_BLACK, bg);
      break;
    }
  }
}

static void zeichneTasten(bool erzwingen = false) {
  zeichneTaste(TK_AUF, erzwingen);
  zeichneTaste(TK_AB, erzwingen);
  zeichneTaste(TK_EBENE, erzwingen);
  zeichneTaste(TK_SUMMER, erzwingen);
}

// Ausbilder-Zeile ganz unten (nicht Teil eines echten FAT)
static void zeichneAusbilderZeile() {
  static bool warSichtbar = true;
  if (!bmz.ausbilderZeile) {
    if (warSichtbar) tft.fillRect(0, 214, SCREEN_W, 26, C_HAUS);
    warSichtbar = false;
    return;
  }
  warSichtbar = true;
  tft.fillRect(0, 214, SCREEN_W, 26, TFT_BLACK);
  tft.setTextFont(1);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(Ui::C_DIM, TFT_BLACK);
  tft.drawString("WLAN " + apSsid + "  http://" + WiFi.softAPIP().toString(), 4, 217);
  char buf[64];
  snprintf(buf, sizeof(buf), "%s  Kanal %u  TX %lu RX %lu",
           bmz.fbfVerbunden() ? "FBF verbunden" : "FBF NICHT verbunden", Link::channel(),
           (unsigned long)Link::stats.tx, (unsigned long)Link::stats.rx);
  tft.setTextColor(bmz.fbfVerbunden() ? Ui::C_GREEN : Ui::C_YELLOW, TFT_BLACK);
  tft.drawString(buf, 4, 229);
}

static void zeichneGehaeuse() {
  tft.fillScreen(C_HAUS);
  Ui::drawText2("Feuerwehr-Anzeigetableau", SCREEN_W / 2, 10, MC_DATUM, TFT_WHITE, C_HAUS);
  // LCD-Rahmen
  tft.fillRoundRect(LCD_RAHMEN.x, LCD_RAHMEN.y, LCD_RAHMEN.w, LCD_RAHMEN.h, 4, 0x2104);
  // Beschriftung links neben dem Display
  tft.setTextFont(1);
  tft.setTextColor(TFT_WHITE, C_HAUS);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("erste", 30, LCD_Y + 14);
  tft.drawString("Meldung", 30, LCD_Y + 24);
  tft.drawString("letzte", 30, LCD_Y + 2 * ZEILE_H + 14);
  tft.drawString("Meldung", 30, LCD_Y + 2 * ZEILE_H + 24);
  tft.drawFastHLine(8, LCD_Y + ZEILE_H * 2 - 2, 44, TFT_WHITE);
  zeichneLedBeschriftung();
  tft.setTextFont(1);
  tft.setTextColor(TFT_WHITE, C_HAUS);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("weitere Meldungen", (T_AUF.x + T_AB.x + T_AB.w) / 2, 200);
  for (const Rect* r : {&T_AUF, &T_AB, &T_EBENE, &T_SUMMER})
    tft.fillRoundRect(r->x + 2, r->y + 3, r->w, r->h, 6, C_HAUS_DUN);
}

static void zeichneAlles() {
  zeichneGehaeuse();
  zeichneLcd(true);
  zeichneLeds();
  zeichneTasten(true);
  zeichneAusbilderZeile();
  gezeichnetRev = bmz.revision;
}

// ---------------------------------------------------------------------------
//  Bedienung
// ---------------------------------------------------------------------------
static void naechsteEbene() {
  // nur aktiv, wenn Störungs- oder Abschaltmeldungen anliegen
  if (bmz.stoerungen.empty() && bmz.abschaltungen.empty()) return;
  Ebene e = ebene();
  for (int i = 1; i <= 4; i++) {
    Ebene k = (Ebene)((e + i) % 4);
    if (k == E_NORMAL) {
      if (bmz.feuer.empty()) {  // Normalanzeige nur ohne Brandmeldung
        gewaehlt = E_NORMAL;
        break;
      }
      continue;
    }
    if (anzahl(k)) {
      gewaehlt = k;
      break;
    }
  }
  idx = 0;
}

static void beiBeruehrung(const TouchEvent& ev) {
  if (ev.type == TouchEvent::DOWN) {
    int hit = -1;
    if (T_AUF.contains(ev.x, ev.y)) hit = TK_AUF;
    if (T_AB.contains(ev.x, ev.y)) hit = TK_AB;
    if (T_EBENE.contains(ev.x, ev.y)) hit = TK_EBENE;
    if (T_SUMMER.contains(ev.x, ev.y)) hit = TK_SUMMER;
    letzteBedienung = millis();
    if (hit < 0) {
      zeichneLcd();  // Berührung schaltet die Beleuchtung ein
      return;
    }
    Sound::click();
    gedrueckt = hit;
    summerTasteLang = false;
    Ebene e = ebene();
    size_t n = anzahl(e);
    switch (hit) {
      case TK_AUF: if (n > 2 && idx > 0) idx--; break;
      case TK_AB:  if (n > 2 && idx < (int)n - 2) idx++; break;
      case TK_EBENE: naechsteEbene(); break;
      case TK_SUMMER: bmz.summerQuittieren("FAT"); break;
    }
    // Nur die gedrückte Taste neu zeichnen. Ändert sich dadurch die Anzeige (Blättern,
    // Ebene, Summer), zeichnet loop() Display, LEDs und Tasten einmal komplett neu.
    zeichneTaste(hit);
  } else if (ev.type == TouchEvent::HOLD && gedrueckt == TK_SUMMER) {
    // >= 5 s halten: Anzeigentest, solange gehalten (mindestens 5 s)
    if (ev.heldMs >= 5000 && !summerTasteLang) {
      summerTasteLang = true;
      testLaeuft = true;
      bmz.log("Anzeigentest (FAT)");
    }
    if (testLaeuft) testBis = millis() + 5000;
    letzteBedienung = millis();
  } else if (ev.type == TouchEvent::UP && gedrueckt >= 0) {
    int k = gedrueckt;
    gedrueckt = -1;
    zeichneTaste(k);
  }
}

static void zustandAnpassen() {
  // neue Brandmeldung: zurück zur Alarmebene, erste/letzte Meldung
  size_t nf = bmz.feuer.size();
  if (nf > letzteFeuerAnzahl) {
    gewaehlt = E_NORMAL;
    idx = 0;
  }
  letzteFeuerAnzahl = nf;
  // 30 s ohne Bedienung: Rückschaltung
  if (millis() - letzteBedienung > 30000 && (gewaehlt != E_NORMAL || idx != 0)) {
    gewaehlt = E_NORMAL;
    idx = 0;
  }
  if (gewaehlt != E_NORMAL && !anzahl(gewaehlt)) gewaehlt = E_NORMAL;
}

// Für die Ausbilder-Web-Oberfläche: Spiegel des FAT
static String lcdZuUtf8(const String& lcd) {
  String out;
  for (size_t i = 0; i < lcd.length(); i++) {
    uint8_t c = lcd[i];
    switch (c) {
      case 0x84: out += "ä"; break;
      case 0x94: out += "ö"; break;
      case 0x81: out += "ü"; break;
      case 0x8E: out += "Ä"; break;
      case 0x99: out += "Ö"; break;
      case 0x9A: out += "Ü"; break;
      case 0xE0: out += "ß"; break;
      case 0x82: out += "é"; break;
      case 0xF7: out += "°"; break;
      default:   out += (char)(c < 0x80 ? c : '?');
    }
  }
  return out;
}

void fatAnzeigeJson(JsonObject o) {
  String z[4];
  bool test = anzeigentest();
  if (!test) lcdMeldungen(z);
  JsonArray a = o["lcd"].to<JsonArray>();
  for (int i = 0; i < 4; i++) a.add(test ? String("####################") : lcdZuUtf8(fest(z[i])));
  o["hell"] = lcdHell();
  o["test"] = test;
  Ebene e = ebene();
  o["ebene"] = (int)e;
  // LED-Zustände: 0 aus, 1 an, 2 blinkt
  JsonArray l = o["leds"].to<JsonArray>();
  l.add(1);
  for (int i = 0; i < 3; i++) {
    size_t n = anzahl((Ebene)i);
    l.add(test ? 1 : (n ? (e == i ? 1 : 2) : 0));
  }
  size_t n = anzahl(e);
  o["auf"] = test || (n > 2 && idx > 0);
  o["ab"] = test || (n > 2 && idx < (int)n - 2);
  o["ebeneAktiv"] = !bmz.stoerungen.empty() || !bmz.abschaltungen.empty();
  o["summer"] = !bmz.summerAb && !bmz.feuer.empty();
}

void fatWebTaste(const String& t) {
  letzteBedienung = millis();
  Ebene e = ebene();
  size_t n = anzahl(e);
  if (t == "auf" && n > 2 && idx > 0) idx--;
  else if (t == "ab" && n > 2 && idx < (int)n - 2) idx++;
  else if (t == "ebene") naechsteEbene();
  bmz.revision++;
}

#ifdef FATBOX_SIM
int fatEbeneFuerSim() { return ebene(); }
bool fatAnzeigentestFuerSim() { return anzeigentest(); }
#endif

static void tonUndLed() {
  Sound::setVolume(bmz.lautstaerke);
  Sound::Pattern p = Sound::OFF;
  // DIN 14662: intermittierender Summer bei jedem Brandmeldezustand bis zur Quittierung
  if (anzeigentest()) p = Sound::SUMMER_FEUER;
  else if (bmz.summerStumm) p = Sound::OFF;
  else if (!bmz.summerAb && !bmz.feuer.empty()) p = Sound::SUMMER_FEUER;
  Sound::setPattern(p);
  Sound::update();

  if (!bmz.feuer.empty()) RgbLed::set(blink, false, false);
  else if (!bmz.stoerungen.empty()) RgbLed::set(blink, blink, false);
  else RgbLed::set(false, true, false);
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
  WiFi.persistent(false);             // keine gespeicherten STA-Zugangsdaten (sonst Kanalsuche)
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);
  const char* pass = bmz.wlanPass.length() >= 8 ? bmz.wlanPass.c_str() : nullptr;
  WiFi.softAP(apSsid.c_str(), pass, FATBOX_CHANNEL);
  WiFi.setTxPower(FATBOX_TX_POWER);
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
  beiBeruehrung(Screen::poll());

  if (testLaeuft && (int32_t)(now - testBis) > 0 && gedrueckt != TK_SUMMER) testLaeuft = false;

  bool aenderung = false;
  if (bmz.revision != gezeichnetRev) {
    gezeichnetRev = bmz.revision;
    letztesEreignis = now;
    aenderung = true;
  }
  zustandAnpassen();

  static bool testWar = false;
  bool test = anzeigentest();
  if (test != testWar) {
    testWar = test;
    aenderung = true;
  }

  if (now - blinkZeit >= 500) {
    blinkZeit = now;
    blink = !blink;
    zeichneLeds();
  }
  static uint32_t sekunde = 0;
  if (now / 1000 != sekunde) {
    sekunde = now / 1000;
    lebenszeichen = (lebenszeichen + 1) % 20;  // laufender Unterstrich = Lebenszeichen
    zeichneLcd();
    zeichneAusbilderZeile();
  }
  if (aenderung) {
    zeichneLcd();
    zeichneLeds();
    zeichneTasten();
    zeichneAusbilderZeile();
  } else {
    static Ebene eIst = E_NORMAL;
    static int iIst = 0;
    if (ebene() != eIst || idx != iIst) {
      zeichneLcd();
      zeichneLeds();
      zeichneTasten();
    }
    if (lcdHell() != lcdHellIst) zeichneLcd();
    eIst = ebene();
    iIst = idx;
  }

  tonUndLed();
}
