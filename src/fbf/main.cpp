// FATbox – CYD 2: Feuerwehr-Bedienfeld (FBF) in Anlehnung an DIN 14661
//
// Anzeigen:  Übertragungseinrichtung ausgelöst, Löschanlage ausgelöst (rot)
//            Übertragungseinrichtung ab, Akustische Signale ab,
//            Brandfallsteuerungen ab (gelb)
// Tasten:    ÜE ab, ÜE prüfen, Akustische Signale ab, Brandfallsteuerungen ab,
//            BMZ rückstellen, Schlüssel (Bedienfreigabe)
//
// Die Logik liegt in der Zentrale (FAT-CYD). Das FBF sendet nur Tastendrücke
// und zeigt den Zustand an. Der Lautsprecher gibt die Hausalarm-Hupen wieder.
#include <WiFi.h>
#include <esp_random.h>

#include "fatbox.h"

using namespace Proto;

// ===========================================================================
//  Funk
// ===========================================================================
static StatePkt st = {};
static bool     zustandDa = false;
static uint32_t letzterZustand = 0;

static uint16_t cmdSeq = 0;
static uint8_t  offenerBefehl = CMD_NONE;
static uint32_t befehlSeit = 0, befehlGesendet = 0;

static bool     aufgeschlossen = false;
static uint32_t letztesHallo = 0;

static uint32_t letzterKanalwechsel = 0;
static uint32_t letzteDiagnose = 0;
static uint32_t fremdePakete = 0;   // empfangen, aber falsches Format / andere Netz-ID

static String   hinweis;            // kurzzeitige Meldung in der Titelzeile
static uint32_t hinweisBis = 0;

// Toleranz gegen einzelne verlorene Funkpakete (ESP-NOW-Broadcast hat keine Wiederholung)
static constexpr uint32_t VERBINDUNG_TIMEOUT = 4000;
static bool verbunden() { return zustandDa && millis() - letzterZustand < VERBINDUNG_TIMEOUT; }

static void sendeHallo() {
  HelloPkt p = {};
  fillHeader(p.h, PKT_HELLO, 0);
  p.aufgeschlossen = aufgeschlossen;
  Link::send(&p, sizeof(p));
  letztesHallo = millis();
}

static void sendeBefehl() {
  CmdPkt p = {};
  fillHeader(p.h, PKT_CMD, cmdSeq);
  p.cmd = offenerBefehl;
  Link::send(&p, sizeof(p));
  befehlGesendet = millis();
}

static void befehl(Cmd c) {
  cmdSeq++;
  offenerBefehl = c;
  befehlSeit = millis();
  sendeBefehl();
}

static void zeigeHinweis(const String& text, uint32_t dauer = 2000);

static void funkVerarbeiten() {
  Link::RxItem it;
  while (Link::receive(it)) {
    PktType t;
    if (!checkHeader(it.data, it.len, t)) {
      fremdePakete++;
      continue;
    }
    if (t != PKT_STATE) continue;
    memcpy(&st, it.data, sizeof(st));
    if (!zustandDa || millis() - letzterZustand > VERBINDUNG_TIMEOUT)
      Serial.printf("[fbf] Zentrale gefunden auf Kanal %u\n", Link::channel());
    zustandDa = true;
    letzterZustand = millis();
    if (offenerBefehl != CMD_NONE && st.ackSeq == cmdSeq) offenerBefehl = CMD_NONE;
  }

  uint32_t now = millis();

  // Ohne Verbindung alle Kanäle nach der Zentrale absuchen
  // Nach einer bestehenden Verbindung erst länger auf dem bekannten Kanal bleiben,
  // sonst führen kurze Funklücken zu langer Suche auf anderen Kanälen.
  uint32_t suchVerzug = zustandDa ? 8000 : 1500;
  if (!verbunden() && now - letzterKanalwechsel > 400 && now - letzterZustand > suchVerzug) {
    letzterKanalwechsel = now;
    uint8_t ch = Link::channel() % 13 + 1;
    Link::setChannel(ch);
    sendeHallo();
  }
  if (now - letzteDiagnose > 5000) {
    letzteDiagnose = now;
    Serial.printf("[fbf] %s, Kanal %u, TX %lu, RX %lu (fremd %lu)\n",
                  verbunden() ? "verbunden" : "SUCHE BMZ", Link::channel(),
                  (unsigned long)Link::stats.tx, (unsigned long)Link::stats.rx,
                  (unsigned long)fremdePakete);
  }
  if (offenerBefehl != CMD_NONE) {
    if (now - befehlSeit > 2500) {
      offenerBefehl = CMD_NONE;
      zeigeHinweis("Keine Quittung von der BMZ");
    } else if (now - befehlGesendet > 120) {
      sendeBefehl();  // wiederholen bis zur Quittung
    }
  }
  if (now - letztesHallo > 500) sendeHallo();
}

// ===========================================================================
//  Oberfläche
// ===========================================================================
static const uint16_t C_GEHAEUSE = 0x6000;   // dunkles Feuerwehrrot

struct Taste {
  Rect        r;
  const char* label;
  Cmd         cmd;
  uint16_t    ledBit;      // 0 = keine Anzeige in der Taste
};

static Taste tasten[6] = {
    {{4, 80, 154, 50},    "Uebertragungs-\neinrichtung ab",      CMD_UE_AB,      LED_UE_AB},
    {{162, 80, 154, 50},  "Uebertragungs-\neinrichtung pruefen", CMD_UE_PRUEFEN, 0},
    {{4, 134, 154, 50},   "Akustische\nSignale ab",              CMD_AKUSTIK_AB, LED_AKUSTIK_AB},
    {{162, 134, 154, 50}, "Brandfall-\nsteuerungen ab",          CMD_BFS_AB,     LED_BFS_AB},
    {{4, 188, 154, 50},   "BMZ\nrueckstellen",                   CMD_BMZ_RESET,  0},
    {{162, 188, 154, 50}, "Schluessel\n(1 s halten)",            CMD_NONE,       0},
};
static constexpr int TASTE_SCHLUESSEL = 5;

static int      gedrueckt = -1;
static bool     schluesselGedreht = false;
static uint16_t gezeigteLeds = 0xFFFF;
static uint8_t  gezeigteFlags = 0xFF;
static bool     gezeigtVerbunden = false;
static bool     gezeigtAuf = false;
static bool     blink = false;
static uint32_t blinkZeit = 0;
static bool     titelNeu = true;

static bool schluesselNoetig() { return st.flags & FLAG_SCHLUESSEL; }
static bool bedienbar() { return verbunden() && (!schluesselNoetig() || aufgeschlossen); }
static uint16_t leds() { return verbunden() ? st.leds : 0; }

static void zeigeHinweis(const String& text, uint32_t dauer) {
  hinweis = text;
  hinweisBis = millis() + dauer;
  titelNeu = true;
}

static void zeichneTitel() {
  tft.fillRect(0, 0, SCREEN_W, 26, Ui::C_FBF_RED);
  tft.setTextDatum(ML_DATUM);
  tft.setFreeFont(&FreeSansBold9pt7b);
  if (millis() < hinweisBis) {
    tft.setTextColor(Ui::C_YELLOW, Ui::C_FBF_RED);
    tft.drawString(Ui::fit(hinweis, SCREEN_W - 12), 6, 13);
    return;
  }
  tft.setTextFont(2);
  tft.setTextColor(TFT_WHITE, Ui::C_FBF_RED);
  tft.drawString("FEUERWEHR-BEDIENFELD", 6, 13);

  // Status als farbiges Abzeichen rechts
  const char* txt;
  uint16_t bg;
  if (!verbunden()) {
    static char suche[24];
    snprintf(suche, sizeof(suche), "SUCHE BMZ K%u", Link::channel());
    txt = suche;
    bg = blink ? Ui::C_YELLOW : Ui::C_YEL_DARK;
  } else if (schluesselNoetig()) {
    txt = aufgeschlossen ? "FREI" : "GESPERRT";
    bg = aufgeschlossen ? Ui::C_GREEN : Ui::C_YELLOW;
  } else {
    txt = "BEREIT";
    bg = Ui::C_GREEN;
  }
  int16_t w = tft.textWidth(txt) + 16;
  Rect r = {(int16_t)(SCREEN_W - 4 - w), 4, w, 19};
  tft.fillRoundRect(r.x, r.y, r.w, r.h, 9, bg);
  Ui::drawCentered(r, txt, nullptr, TFT_BLACK, bg);
}

static void zeichneAnzeige(int16_t y, bool an, const char* text) {
  tft.fillRoundRect(4, y, SCREEN_W - 8, 23, 4, Ui::C_PANEL);
  Ui::drawLed(18, y + 11, 8, Ui::C_RED, Ui::C_RED_DARK, an);
  tft.setTextFont(2);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(an ? TFT_WHITE : Ui::C_DIM, Ui::C_PANEL);
  tft.drawString(text, 34, y + 12);
}

static void zeichneAnzeigen() {
  uint16_t l = leds();
  zeichneAnzeige(29, l & LED_UE_AUSGELOEST, "Uebertragungseinrichtung ausgeloest");
  zeichneAnzeige(54, l & LED_LOESCHANLAGE, "Loeschanlage ausgeloest");
}

static void zeichneTaste(int i) {
  const Taste& t = tasten[i];
  bool pressed = gedrueckt == i;
  bool aktiv = bedienbar() || i == TASTE_SCHLUESSEL;
  uint16_t fg = aktiv ? TFT_BLACK : 0x7BEF;

  String label = t.label;
  if (i == TASTE_SCHLUESSEL && !schluesselNoetig()) {
    label = "Bedienung\nfrei";
    fg = 0x7BEF;
  } else if (i == TASTE_SCHLUESSEL) {
    label = aufgeschlossen ? "Abschliessen\n(1 s halten)" : "Aufschliessen\n(1 s halten)";
  }

  bool hatLed = t.ledBit || (i == TASTE_SCHLUESSEL && schluesselNoetig());
  Rect textR = t.r;
  if (hatLed) {
    textR.x += 26;
    textR.w -= 28;
  }
  Ui::drawButton(t.r, "", Ui::C_BUTTON, fg, nullptr, pressed, TFT_BLACK);
  Ui::drawCentered(textR, label, nullptr, fg, pressed ? Ui::C_BUTTON_PR : Ui::C_BUTTON);

  if (t.ledBit) {
    Ui::drawLed(t.r.x + 16, t.r.y + t.r.h / 2, 8, Ui::C_YELLOW, Ui::C_YEL_DARK, leds() & t.ledBit);
  } else if (hatLed) {
    Ui::drawLed(t.r.x + 16, t.r.y + t.r.h / 2, 8, Ui::C_GREEN, Ui::C_GRN_DARK, aufgeschlossen);
  }
}

static void zeichneTasten() {
  for (int i = 0; i < 6; i++) zeichneTaste(i);
}

static void zeichneAlles() {
  tft.fillScreen(C_GEHAEUSE);
  zeichneTitel();
  zeichneAnzeigen();
  zeichneTasten();
  titelNeu = false;
}

// ---------------------------------------------------------------------------
static void beiBeruehrung(const TouchEvent& ev) {
  if (ev.type == TouchEvent::DOWN) {
    int hit = -1;
    for (int i = 0; i < 6; i++)
      if (tasten[i].r.contains(ev.x, ev.y)) hit = i;
    if (hit < 0) return;
    gedrueckt = hit;
    schluesselGedreht = false;
    Sound::click();
    zeichneTaste(hit);

    if (hit == TASTE_SCHLUESSEL) return;  // reagiert erst nach Halten
    if (!verbunden()) {
      zeigeHinweis("Keine Verbindung zur BMZ");
    } else if (!bedienbar()) {
      zeigeHinweis("Gesperrt - erst aufschliessen");
    } else {
      befehl(tasten[hit].cmd);
    }
  } else if (ev.type == TouchEvent::HOLD && gedrueckt == TASTE_SCHLUESSEL) {
    if (!schluesselGedreht && ev.heldMs >= 1000 && schluesselNoetig()) {
      schluesselGedreht = true;
      aufgeschlossen = !aufgeschlossen;
      Sound::click();
      sendeHallo();
      zeigeHinweis(aufgeschlossen ? "Bedienfeld aufgeschlossen" : "Bedienfeld abgeschlossen", 1500);
      zeichneTasten();
    }
  } else if (ev.type == TouchEvent::UP && gedrueckt >= 0) {
    int i = gedrueckt;
    gedrueckt = -1;
    zeichneTaste(i);
  }
}

static void anzeigeAktualisieren() {
  uint32_t now = millis();
  if (now - blinkZeit >= 500) {
    blinkZeit = now;
    blink = !blink;
    if (!verbunden()) titelNeu = true;
  }
  static bool hinweisAktiv = false;
  bool h = now < hinweisBis;
  if (h != hinweisAktiv) {
    hinweisAktiv = h;
    titelNeu = true;
  }

  bool v = verbunden();
  uint16_t l = leds();
  uint8_t f = v ? st.flags : 0;
  if (v != gezeigtVerbunden || f != gezeigteFlags || aufgeschlossen != gezeigtAuf) {
    gezeigtVerbunden = v;
    gezeigteFlags = f;
    gezeigtAuf = aufgeschlossen;
    titelNeu = true;
    zeichneAnzeigen();
    zeichneTasten();
    gezeigteLeds = l;
  } else if (l != gezeigteLeds) {
    uint16_t diff = l ^ gezeigteLeds;
    gezeigteLeds = l;
    if (diff & (LED_UE_AUSGELOEST | LED_LOESCHANLAGE)) zeichneAnzeigen();
    for (int i = 0; i < 6; i++)
      if (tasten[i].ledBit & diff) zeichneTaste(i);
  }
  if (titelNeu) {
    titelNeu = false;
    zeichneTitel();
  }
}

static void tonUndLed() {
  bool v = verbunden();
  Sound::setVolume(v ? st.volume : 60);
  bool hupen = v && (st.flags & FLAG_HUPEN) && !(st.flags & FLAG_HUPEN_STUMM);
  Sound::setPattern(hupen ? Sound::HUPE_DIN33404 : Sound::OFF);
  Sound::update();

  if (!v) RgbLed::set(false, false, blink);
  else if (st.leds & LED_FEUER) RgbLed::set(true, false, false);
  else if (st.leds & (LED_UE_AB | LED_AKUSTIK_AB | LED_BFS_AB)) RgbLed::set(true, true, false);
  else RgbLed::set(false, true, false);
}

// ===========================================================================
void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println(F("\nFATbox - Feuerwehr-Bedienfeld v" FATBOX_VERSION));

  RgbLed::begin();
  Sound::begin();
  Screen::begin("Feuerwehr-Bedienfeld", "FBF nach DIN 14661");

  Link::begin(false);
  cmdSeq = (uint16_t)esp_random();  // eindeutig nach Neustart
  sendeHallo();

  zeichneAlles();
}

void loop() {
  funkVerarbeiten();
  beiBeruehrung(Screen::poll());
  anzeigeAktualisieren();
  tonUndLed();
}
