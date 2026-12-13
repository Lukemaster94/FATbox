// FATbox – CYD 2: Feuerwehr-Bedienfeld (FBF) in Anlehnung an DIN 14661
//
// Anzeigen:  Bedienfeld in Betrieb (grün)
//            Übertragungseinrichtung ausgelöst, Löschanlage ausgelöst (rot)
// Schalter:  ÜE ab, Akustische Signale ab, Brandfallsteuerungen ab
//            (rastend, gelbe LED in der Taste)
// Taster:    ÜE prüfen, BMZ rückstellen (rote LED: Brandmeldezustand,
//            15 min Nachleuchten nach Rückstellung an der BMZ)
// Schließung: Feuerwehrschließung (Bedienfreigabe)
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
// überlaufsicher; hinweisBis == 0 heißt "kein Hinweis"
static bool hinweisAktuell() {
  if (hinweisBis && (int32_t)(hinweisBis - millis()) <= 0) hinweisBis = 0;
  return hinweisBis != 0;
}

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

  // Fester Funkkanal (FATBOX_CHANNEL, Standard 6): keine Kanalsuche mehr. Die Suche hat
  // bei kurzen Funklücken das FBF auf andere Kanäle geschickt und die Verbindung verlängert.
  if (!verbunden() && now - letzterKanalwechsel > 1000) {
    letzterKanalwechsel = now;
    if (Link::channel() != FATBOX_CHANNEL) Link::setChannel(FATBOX_CHANNEL);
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
static const uint16_t C_GEHAEUSE = 0xA8E3;   // RAL 3000 feuerrot
static const uint16_t C_TASTE    = 0xC638;
static const uint16_t C_TASTE_PR = 0x8C51;
static const uint16_t C_SCHATTEN = 0x6841;

struct Taste {
  Rect        r;
  const char* label;
  Cmd         cmd;
  uint16_t    ledBit;      // 0 = keine Anzeige in der Taste
  bool        ledRot;
};

static Taste tasten[6] = {
    {{6, 82, 150, 48},   "Übertragungs-\neinrichtung ab",      CMD_UE_AB,      LED_UE_AB,        false},
    {{164, 82, 150, 48}, "Übertragungs-\neinrichtung prüfen",  CMD_UE_PRUEFEN, 0,                false},
    {{6, 136, 150, 48},  "Akustische\nSignale ab",             CMD_AKUSTIK_AB, LED_AKUSTIK_AB,   false},
    {{164, 136, 150, 48},"Brandfall-\nsteuerungen ab",         CMD_BFS_AB,     LED_BFS_AB,       false},
    {{6, 190, 150, 46},  "BMZ\nrückstellen",                   CMD_BMZ_RESET,  LED_RUECKSTELLEN, true},
    {{164, 190, 150, 46},"Feuerwehr-\nschlüssel",             CMD_NONE,       0,                false},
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
  if (!hinweisBis) hinweisBis = 1;
  titelNeu = true;
}

static void zeichneTitel() {
  tft.fillRect(0, 0, SCREEN_W, 24, C_GEHAEUSE);
  if (hinweisAktuell()) {
    tft.fillRoundRect(4, 2, SCREEN_W - 8, 20, 4, Ui::C_YELLOW);
    Ui::drawText2(hinweis, SCREEN_W / 2, 12, MC_DATUM, TFT_BLACK, Ui::C_YELLOW);
    return;
  }
  Ui::drawText2("Feuerwehr-Bedienfeld", 8, 12, ML_DATUM, TFT_WHITE, C_GEHAEUSE);

  // Betriebsanzeige rechts: rechtsbündig, LED direkt links vom Text, damit auch
  // längere Texte (z. B. zweistelliger Kanal) nicht am Rand abgeschnitten werden
  bool v = verbunden();
  char buf[24];
  if (v) snprintf(buf, sizeof(buf), "in Betrieb");
  else snprintf(buf, sizeof(buf), "Warte auf BMZ K%u", Link::channel());
  int16_t tx = SCREEN_W - 6 - Ui::textWidth2(buf);
  Ui::drawLed(tx - 12, 12, 6, Ui::C_GREEN, Ui::C_GRN_DARK, v || blink);
  Ui::drawText2(buf, tx, 12, ML_DATUM, v ? TFT_WHITE : Ui::C_YELLOW, C_GEHAEUSE);
}

static void zeichneAnzeige(int16_t y, bool an, const char* text) {
  tft.fillRect(0, y, SCREEN_W, 24, C_GEHAEUSE);
  Ui::drawLed(20, y + 12, 8, Ui::C_RED, Ui::C_RED_DARK, an);
  Ui::drawText2(text, 36, y + 12, ML_DATUM, TFT_WHITE, C_GEHAEUSE);
}

static void zeichneAnzeigen() {
  uint16_t l = leds();
  zeichneAnzeige(27, l & LED_UE_AUSGELOEST, "Übertragungseinrichtung ausgelöst");
  zeichneAnzeige(52, l & LED_LOESCHANLAGE, "Löschanlage ausgelöst");
  tft.drawFastHLine(6, 78, SCREEN_W - 12, 0xD69A);
}

static int16_t tasteGez[6] = {-1, -1, -1, -1, -1, -1};

static void zeichneTaste(int i, bool erzwingen = false) {
  const Taste& t = tasten[i];
  bool pressed = gedrueckt == i;
  bool schlNoetig = schluesselNoetig();
  bool aktiv = bedienbar() || i == TASTE_SCHLUESSEL;
  bool ledAn = t.ledBit && (leds() & t.ledBit);
  int16_t zustand = (pressed ? 1 : 0) | (aktiv ? 2 : 0) | (schlNoetig ? 4 : 0) |
                    (aufgeschlossen ? 8 : 0) | (ledAn ? 16 : 0);
  if (!erzwingen && tasteGez[i] == zustand) return;
  tasteGez[i] = zustand;

  uint16_t fg = aktiv ? TFT_BLACK : 0x7BEF;
  uint16_t bg = pressed ? C_TASTE_PR : C_TASTE;

  String label = t.label;
  if (i == TASTE_SCHLUESSEL && !schlNoetig) {
    label = "Bedienung\nfrei";
    fg = 0x7BEF;
  }

  bool schloss = i == TASTE_SCHLUESSEL && schlNoetig;
  bool hatLed = t.ledBit || schloss;
  Rect textR = t.r;
  if (hatLed) {
    textR.x += 26;
    textR.w -= 28;
  }
  tft.fillRoundRect(t.r.x, t.r.y, t.r.w, t.r.h, 6, bg);
  tft.drawRoundRect(t.r.x, t.r.y, t.r.w, t.r.h, 6, 0x4208);
  Ui::drawCentered(textR, label, nullptr, fg, bg);

  int16_t lx = t.r.x + 16, ly = t.r.y + t.r.h / 2;
  if (t.ledBit) {
    if (t.ledRot) Ui::drawLed(lx, ly, 8, Ui::C_RED, Ui::C_RED_DARK, ledAn);
    else Ui::drawLed(lx, ly, 8, Ui::C_YELLOW, Ui::C_YEL_DARK, ledAn);
  } else if (schloss) {
    // Schließzylinder: Schlitz waagerecht = geschlossen, senkrecht = offen
    tft.fillCircle(lx, ly, 10, 0xBDD7);
    tft.drawCircle(lx, ly, 10, 0x4208);
    tft.fillCircle(lx, ly, 7, 0x8410);
    if (aufgeschlossen) tft.fillRect(lx - 1, ly - 6, 3, 13, TFT_BLACK);
    else tft.fillRect(lx - 6, ly - 1, 13, 3, TFT_BLACK);
  }
}

static void zeichneTasten(bool erzwingen = false) {
  for (int i = 0; i < 6; i++) zeichneTaste(i, erzwingen);
}

static void zeichneAlles() {
  tft.fillScreen(C_GEHAEUSE);
  for (const auto& t : tasten)
    tft.fillRoundRect(t.r.x + 2, t.r.y + 3, t.r.w, t.r.h, 6, C_SCHATTEN);
  zeichneTitel();
  zeichneAnzeigen();
  zeichneTasten(true);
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
      zeigeHinweis("Gesperrt - Feuerwehrschlüssel 1 s halten");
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
  bool h = hinweisAktuell();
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

  // RGB-LED auf der Rückseite: Feuerwehr-Blitzleuchte (blitzt bei ausgelöster ÜE)
  bool blitz = !(st.flags & FLAG_LAMPENTEST) &&
               ((millis() % 1000) < 60 || ((millis() % 1000) > 140 && (millis() % 1000) < 200));
  if (!v) RgbLed::set(false, false, blink);
  else if (st.leds & LED_UE_AUSGELOEST) RgbLed::set(blitz, false, blitz);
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
