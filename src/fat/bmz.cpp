// FATbox – simulierte Brandmelderzentrale (BMZ)
#include "bmz.h"

#include <LittleFS.h>
#if __has_include(<esp_partition.h>)
#include <esp_partition.h>
#define FATBOX_PARTITION 1
#endif
#include <sys/time.h>

#include <algorithm>
#include <time.h>

Bmz bmz;

static const char* CONFIG_PATH = "/config.json";

// ===========================================================================
//  Melder-Typen
// ===========================================================================
const char* typKurz(MelderTyp t) {
  switch (t) {
    case MelderTyp::RM:  return "RM";
    case MelderTyp::WM:  return "WM";
    case MelderTyp::FM:  return "FM";
    case MelderTyp::HFM: return "HFM";
    case MelderTyp::LA:  return "LA";
    default:             return "SO";
  }
}

const char* typLang(MelderTyp t) {
  switch (t) {
    case MelderTyp::RM:  return "Rauchmelder (automatisch)";
    case MelderTyp::WM:  return "Wärmemelder (automatisch)";
    case MelderTyp::FM:  return "Flammenmelder (automatisch)";
    case MelderTyp::HFM: return "Handfeuermelder (nichtautom.)";
    case MelderTyp::LA:  return "Löschanlage ausgelöst";
    default:             return "Sondermelder";
  }
}

static bool parseTyp(const String& s, MelderTyp& out) {
  String u = s;
  u.toUpperCase();
  if (u == "RM" || u == "ORM" || u == "ANS") out = MelderTyp::RM;
  else if (u == "WM" || u == "TDM") out = MelderTyp::WM;
  else if (u == "FM") out = MelderTyp::FM;
  else if (u == "HFM" || u == "DKM" || u == "HM") out = MelderTyp::HFM;
  else if (u == "LA" || u == "SPR" || u == "SPRINKLER") out = MelderTyp::LA;
  else if (u == "SO" || u == "SONST") out = MelderTyp::SONST;
  else return false;
  return true;
}

static String mgText(uint16_t mg, uint8_t m) {
  char buf[16];
  if (m) snprintf(buf, sizeof(buf), "MG %u/%u", mg, m);
  else snprintf(buf, sizeof(buf), "MG %u", mg);
  return buf;
}

// ===========================================================================
//  Standard-Konfiguration (fiktives Übungsobjekt)
// ===========================================================================
const char* Bmz::defaultConfig() {
  return R"json({
  "objekt": "Gesamtschule Am Stadtpark",
  "adresse": "Parkallee 12, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true },
  "gruppen": [
    { "mg": 1,  "text": "UG Heizungsraum",      "typ": "RM",  "lk": 1, "melder": ["Brenner", "Speicher", "Zugang"] },
    { "mg": 2,  "text": "UG Flur / Lager",      "typ": "RM",  "lk": 1, "melder": ["Flur Ost", "Flur West", "Lager Sport", "Lager Hausmeister", "Elektroverteilung"] },
    { "mg": 3,  "text": "EG Treppenhaus Nord",  "typ": "HFM", "lk": 2, "melder": ["Haupteingang", "Ausgang Schulhof"] },
    { "mg": 4,  "text": "EG Verwaltung",        "typ": "RM",  "lk": 2, "melder": ["Sekretariat", "Schulleitung", "Kopierraum", "Archiv"] },
    { "mg": 5,  "text": "EG Mensa Küche",       "typ": "WM",  "lk": 3, "melder": ["Kochbereich", "Spülküche", "Kühlraum Vorraum"] },
    { "mg": 6,  "text": "EG Mensa Speisesaal",  "typ": "RM",  "lk": 3, "melder": 6 },
    { "mg": 7,  "text": "1.OG Klassen West",    "typ": "RM",  "lk": 4, "melder": ["R 1.01", "R 1.02", "R 1.03", "R 1.04", "R 1.05", "R 1.06", "Flur", "Teeküche"] },
    { "mg": 8,  "text": "1.OG Chemie/Physik",   "typ": "RM",  "lk": 5, "melder": ["Chemie Hörsaal", "Chemie Vorbereitung", "Physik", "Sammlung Gefahrstoffe"] },
    { "mg": 9,  "text": "1.OG Treppenh. Süd",   "typ": "HFM", "lk": 4, "melder": ["Flur Chemie", "Ausgang Süd"] },
    { "mg": 10, "text": "2.OG Aula Zw.-Decke",  "typ": "RM",  "lk": 6, "melder": 6 },
    { "mg": 11, "text": "UG TG Sprinkler",      "typ": "LA",  "lk": 7, "melder": ["Alarmventilstation"] },
    { "mg": 12, "text": "DG Aufzugsmaschinen",  "typ": "RM",  "lk": 8, "melder": 1 }
  ],
  "szenarien": [
    { "name": "Küchenbrand Mensa",
      "beschreibung": "Wärmemelder Küche, Ausbreitung in den Speisesaal. Lernziel: erste/letzte Meldung lesen, weitere Meldungen blättern.",
      "schritte": [
        { "t": 0,   "aktion": "alarm", "mg": 5, "m": 1 },
        { "t": 60,  "aktion": "alarm", "mg": 6, "m": 2 },
        { "t": 120, "aktion": "alarm", "mg": 6, "m": 4 }
      ] },
    { "name": "Täuschungsalarm Kopierraum",
      "beschreibung": "Einzelner Rauchmelder (Staub aus dem Kopierer). Nach Erkundung über das FBF rückstellbar.",
      "schritte": [
        { "t": 0, "aktion": "alarm", "mg": 4, "m": 3, "bleibt": false }
      ] },
    { "name": "Handfeuermelder Treppenhaus",
      "beschreibung": "Druckknopfmelder eingeschlagen. Löst nach dem Rückstellen erneut aus, bis der Melder vor Ort zurückgesetzt ist (Ausbilder: Melder zurücksetzen).",
      "schritte": [
        { "t": 0, "aktion": "alarm", "mg": 3, "m": 2 }
      ] },
    { "name": "Brand Zwischendecke Aula",
      "beschreibung": "Verdeckter Brand, Folgemeldungen in kurzen Abständen. Lernziel: Brandausbreitung am FAT erkennen.",
      "schritte": [
        { "t": 0,  "aktion": "alarm", "mg": 10, "m": 2 },
        { "t": 45, "aktion": "alarm", "mg": 10, "m": 3 },
        { "t": 90, "aktion": "alarm", "mg": 10, "m": 5 }
      ] },
    { "name": "Brandausbreitung Chemie",
      "beschreibung": "Brand in der Gefahrstoffsammlung, Ausbreitung über den Flur, Person betätigt Handfeuermelder. Viele Meldungen zum Blättern.",
      "schritte": [
        { "t": 0,   "aktion": "alarm", "mg": 8, "m": 4 },
        { "t": 40,  "aktion": "alarm", "mg": 8, "m": 2 },
        { "t": 75,  "aktion": "alarm", "mg": 9, "m": 1 },
        { "t": 110, "aktion": "alarm", "mg": 7, "m": 7 },
        { "t": 150, "aktion": "alarm", "mg": 8, "m": 1 }
      ] },
    { "name": "Betreiber hat schon zurückgestellt",
      "beschreibung": "Hausmeister stellt die BMZ vor Eintreffen zurück. FAT ist leer, aber die rote LED 'BMZ rückstellen' am FBF leuchtet 15 min nach. Lernziel: trotzdem erkunden!",
      "schritte": [
        { "t": 0,  "aktion": "alarm", "mg": 2, "m": 5, "bleibt": false },
        { "t": 45, "aktion": "rueckstellen" }
      ] },
    { "name": "ÜE ab wegen Bauarbeiten",
      "beschreibung": "Betreiber hat die ÜE wegen Bauarbeiten abgeschaltet (gelbe LED 'ÜE ab' am FBF). Brand im Lager - keine Weiterleitung an die Leitstelle.",
      "schritte": [
        { "t": 0,  "aktion": "ue_ab" },
        { "t": 20, "aktion": "alarm", "mg": 2, "m": 3 },
        { "t": 70, "aktion": "alarm", "mg": 2, "m": 4 }
      ] },
    { "name": "Revision: abgeschaltete Gruppe",
      "beschreibung": "MG 7 abgeschaltet, Störung MG 12. Melder in MG 7 löst ohne Meldung aus, danach Handfeuermelder. Lernziel: Anzeigeebene Störung/Abschaltung abrufen.",
      "schritte": [
        { "t": 0,  "aktion": "abschalten", "mg": 7 },
        { "t": 0,  "aktion": "stoerung", "mg": 12 },
        { "t": 20, "aktion": "alarm", "mg": 7, "m": 3 },
        { "t": 40, "aktion": "alarm", "mg": 9, "m": 1 }
      ] },
    { "name": "Sprinkler Tiefgarage",
      "beschreibung": "Löschanlage ausgelöst (rote LED am FBF), Folgemeldung Rauchmelder UG.",
      "schritte": [
        { "t": 0,  "aktion": "alarm", "mg": 11, "m": 1 },
        { "t": 30, "aktion": "alarm", "mg": 2, "m": 1 }
      ] },
    { "name": "Schwelbrand Heizungsraum",
      "beschreibung": "Zwei Rauchmelder. Nach 5 min ist der Raum belüftet - erst dann lässt sich die BMZ dauerhaft zurückstellen.",
      "schritte": [
        { "t": 0,   "aktion": "alarm", "mg": 1, "m": 1 },
        { "t": 30,  "aktion": "alarm", "mg": 1, "m": 2 },
        { "t": 300, "aktion": "melder_aus", "mg": 1 }
      ] },
    { "name": "Störung und Brand",
      "beschreibung": "Drahtbruch MG 10 (Störung, nur gelbe LED am FAT), danach Brand im Speisesaal.",
      "schritte": [
        { "t": 0,  "aktion": "stoerung", "mg": 10 },
        { "t": 60, "aktion": "alarm", "mg": 6, "m": 1 }
      ] },
    { "name": "Netzausfall",
      "beschreibung": "Nur Störungen - kein Brand. Am FAT über die Taste Anzeigeebene abrufen.",
      "schritte": [
        { "t": 0,  "aktion": "systemstoerung", "text": "Netzausfall Notstrom" },
        { "t": 90, "aktion": "systemstoerung", "text": "Akku Spannung tief" }
      ] }
  ]
})json";
}

// ===========================================================================
//  Lebenszyklus & Konfiguration
// ===========================================================================

// Reste eines fremden/alten Dateisystems (z. B. Werks-Demo mit anderer Partitionstabelle)
// können einen LittleFS-Superblock enthalten, der größer ist als unsere Partition.
// LittleFS bricht dann beim Einhängen mit einem assert() ab (Absturz-Schleife).
// Deshalb vorher prüfen und die Partition in diesem Fall löschen.
static void dateisystemPruefen() {
#ifdef FATBOX_PARTITION
  const esp_partition_t* part =
      esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
  if (!part) return;
  const uint32_t BLOCK = 4096;
  const uint32_t maxBlocks = part->size / BLOCK;
  static uint8_t buf[512];
  bool kaputt = false;
  for (uint32_t b = 0; b < 2 && !kaputt; b++) {
    if (esp_partition_read(part, b * BLOCK, buf, sizeof buf) != ESP_OK) continue;
    for (size_t i = 0; i + 32 <= sizeof buf; i++) {
      if (memcmp(buf + i, "littlefs", 8) != 0) continue;
      uint32_t blockSize, blockCount;
      memcpy(&blockSize, buf + i + 16, 4);
      memcpy(&blockCount, buf + i + 20, 4);
      if (blockSize != BLOCK || blockCount == 0 || blockCount > maxBlocks) {
        Serial.printf("[fs] Ungueltiger Superblock (Blockgroesse %lu, Bloecke %lu, max %lu) - loesche\n",
                      (unsigned long)blockSize, (unsigned long)blockCount, (unsigned long)maxBlocks);
        kaputt = true;
      }
      break;
    }
  }
  if (kaputt) esp_partition_erase_range(part, 0, part->size);
#endif
}

void Bmz::begin() {
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();

  String json;
  dateisystemPruefen();
  if (LittleFS.begin(true)) {
    fs::File f = LittleFS.open(CONFIG_PATH, "r");
    if (f) {
      json = f.readString();
      f.close();
    }
  } else {
    log("Dateisystem nicht verfügbar - Standardkonfiguration");
  }

  String fehler;
  if (json.length() && applyConfig(json, fehler)) {
    log("Konfiguration geladen: " + objekt);
  } else {
    if (json.length()) log("config.json fehlerhaft (" + fehler + ") - Standard geladen");
    applyConfig(defaultConfig(), fehler);
  }
  log("Zentrale gestartet");
}

bool Bmz::applyConfig(const String& json, String& fehler) {
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, json.c_str(), json.length());
  if (e) {
    fehler = String("JSON: ") + e.c_str();
    return false;
  }

  std::vector<Gruppe> neueGruppen;
  std::vector<Szenario> neueSzenarien;

  JsonArray ga = doc["gruppen"].as<JsonArray>();
  if (ga.isNull() || ga.size() == 0) {
    fehler = "keine Meldergruppen definiert";
    return false;
  }
  if (ga.size() > 99) {
    fehler = "maximal 99 Meldergruppen";
    return false;
  }
  for (JsonObject go : ga) {
    Gruppe g;
    g.mg = go["mg"] | 0;
    if (g.mg == 0 || g.mg > 9999) {
      fehler = "ungültige MG-Nummer";
      return false;
    }
    for (auto& x : neueGruppen)
      if (x.mg == g.mg) {
        fehler = "MG " + String(g.mg) + " doppelt";
        return false;
      }
    g.text = go["text"] | "";
    g.laufkarte = go["lk"] | 0;
    String typ = go["typ"] | "RM";
    if (!parseTyp(typ, g.typ)) {
      fehler = "MG " + String(g.mg) + ": unbekannter Typ '" + typ + "' (RM, WM, FM, HFM, LA, SO)";
      return false;
    }
    JsonVariant mv = go["melder"];
    if (mv.is<int>()) {
      int n = mv.as<int>();
      if (n < 1 || n > 64) {
        fehler = "MG " + String(g.mg) + ": 1 bis 64 Melder";
        return false;
      }
      for (int i = 1; i <= n; i++) g.melder.push_back({(uint8_t)i, ""});
    } else if (mv.is<JsonArray>()) {
      uint8_t nr = 0;
      for (JsonVariant me : mv.as<JsonArray>()) {
        if (me.is<const char*>()) {
          g.melder.push_back({++nr, String(me.as<const char*>())});
        } else if (me.is<JsonObject>()) {
          uint8_t n = me["nr"] | (nr + 1);
          nr = n;
          g.melder.push_back({n, me["text"] | ""});
        }
        if (g.melder.size() > 64) {
          fehler = "MG " + String(g.mg) + ": maximal 64 Melder";
          return false;
        }
      }
    } else {
      g.melder.push_back({1, ""});
    }
    if (g.melder.empty()) {
      fehler = "MG " + String(g.mg) + ": keine Melder";
      return false;
    }
    neueGruppen.push_back(g);
  }

  for (JsonObject so : doc["szenarien"].as<JsonArray>()) {
    Szenario s;
    s.name = so["name"] | "Szenario";
    s.beschreibung = so["beschreibung"] | "";
    for (JsonObject st : so["schritte"].as<JsonArray>()) {
      Schritt x;
      x.t = st["t"] | 0;
      x.aktion = st["aktion"] | "alarm";
      x.mg = st["mg"] | 0;
      x.m = st["m"] | 1;
      x.bleibt = st["bleibt"] | true;
      x.text = st["text"] | "";
      s.schritte.push_back(x);
    }
    std::stable_sort(s.schritte.begin(), s.schritte.end(),
                     [](const Schritt& a, const Schritt& b) { return a.t < b.t; });
    neueSzenarien.push_back(s);
  }

  // übernehmen
  objekt = doc["objekt"] | "Übungsobjekt";
  adresse = doc["adresse"] | "";
  wlanSsid = doc["wlan"]["ssid"] | "";
  wlanPass = doc["wlan"]["passwort"] | "feuerwehr112";
  lautstaerke = doc["einstellungen"]["lautstaerke"] | 60;
  schluesselNoetig = doc["einstellungen"]["fbfSchluessel"] | true;
  gruppen = neueGruppen;
  szenarien = neueSzenarien;
  configText = json;
  kaltstart();
  return true;
}

bool Bmz::saveConfig(const String& json, String& fehler) {
  if (!applyConfig(json, fehler)) return false;
  fs::File f = LittleFS.open(CONFIG_PATH, "w");
  if (!f) {
    fehler = "Datei konnte nicht geschrieben werden";
    return false;
  }
  f.print(json);
  f.close();
  log("Neue Konfiguration gespeichert");
  return true;
}

void Bmz::restoreDefaultConfig() {
  LittleFS.remove(CONFIG_PATH);
  String fehler;
  applyConfig(defaultConfig(), fehler);
  log("Standardkonfiguration wiederhergestellt");
}

// ===========================================================================
//  Abfragen
// ===========================================================================
Gruppe* Bmz::gruppe(uint16_t mg) {
  for (auto& g : gruppen)
    if (g.mg == mg) return &g;
  return nullptr;
}

String Bmz::melderText(const Gruppe& g, uint8_t m) const {
  for (auto& x : g.melder)
    if (x.nr == m) return x.text;
  return "";
}

bool Bmz::melderAktiv(uint16_t mg, uint8_t m) const {
  for (auto& a : aktiv)
    if (a.mg == mg && a.m == m) return true;
  for (auto& w : wieder)
    if (w.mg == mg && w.m == m) return true;
  return false;
}

std::vector<Meldung>& Bmz::liste(Art a) {
  switch (a) {
    case Art::STOERUNG:    return stoerungen;
    case Art::ABSCHALTUNG: return abschaltungen;
    default:               return feuer;
  }
}

uint16_t Bmz::ledBits() const {
  using namespace Proto;
  if (lampentestAktiv()) return 0x03FF;
  uint16_t b = LED_BETRIEB;
  if (ueAusgeloest) b |= LED_UE_AUSGELOEST;
  if (loeschanlage) b |= LED_LOESCHANLAGE;
  if (ueAb) b |= LED_UE_AB;
  if (akustikAb) b |= LED_AKUSTIK_AB;
  if (bfsAb) b |= LED_BFS_AB;
  if (!feuer.empty()) b |= LED_FEUER;
  if (!stoerungen.empty()) b |= LED_STOERUNG;
  if (!abschaltungen.empty()) b |= LED_ABSCHALTUNG;
  if (!feuer.empty() || (rueckstellLedBis && (int32_t)(rueckstellLedBis - millis()) > 0))
    b |= LED_RUECKSTELLEN;
  return b;
}

Meldung Bmz::neueMeldung(Art a, const Gruppe* g, uint8_t m) {
  Meldung x;
  x.art = a;
  x.mg = g ? g->mg : 0;
  x.melder = m;
  x.typ = g ? g->typ : MelderTyp::SONST;
  x.text1 = g ? g->text : "";
  x.text2 = (g && m) ? melderText(*g, m) : "";
  x.laufkarte = g ? g->laufkarte : 0;
  x.ms = millis();
  return x;
}

// ===========================================================================
//  Ereignisse
// ===========================================================================
void Bmz::alarm(uint16_t mg, uint8_t m, bool bleibt, const char* quelle) {
  Gruppe* g = gruppe(mg);
  if (!g) {
    log("Auslösung " + mgText(mg, m) + " - Gruppe unbekannt");
    return;
  }
  bool melderOk = false;
  for (auto& x : g->melder)
    if (x.nr == m) melderOk = true;
  if (!melderOk) {
    log("Auslösung " + mgText(mg, m) + " - Melder unbekannt");
    return;
  }

  String id = mgText(mg, m);
  if (g->abgeschaltet) {
    log(id + " ausgelöst - Gruppe ABGESCHALTET, keine Meldung (" + quelle + ")");
    return;
  }

  bool gefunden = false;
  for (auto& a : aktiv)
    if (a.mg == mg && a.m == m) {
      a.bleibt = a.bleibt || bleibt;
      gefunden = true;
    }
  if (!gefunden) aktiv.push_back({mg, m, bleibt});

  for (auto& f : feuer)
    if (f.mg == mg && f.melder == m) {
      changed();
      return;  // bereits gemeldet
    }

  feuer.push_back(neueMeldung(Art::FEUER, g, m));
  bool erst = feuer.size() == 1;
  log(String(erst ? "ERSTMELDUNG " : "Folgemeldung ") + id + " " + g->text + " (" + quelle + ")");

  summerAb = false;
  akustikAb = false;  // neue Brandmeldung aktiviert akustische Signale erneut

  if (g->typ == MelderTyp::LA && !loeschanlage) {
    loeschanlage = true;
    log("Löschanlage ausgelöst");
  }
  if (!ueAb) {
    if (!ueAusgeloest) log("ÜE ausgelöst - Alarmierung der Feuerwehr");
    ueAusgeloest = true;
  } else if (erst) {
    log("ACHTUNG: ÜE ab - keine Weiterleitung an die Leitstelle!");
  }
  if (erst) {
    log(bfsAb ? "Brandfallsteuerungen ab - keine Ansteuerung"
              : "Brandfallsteuerungen angesteuert (Aufzüge, Lüftung, Türen)");
  }
  changed();
}

void Bmz::setAbgeschaltet(uint16_t mg, bool an, const char* quelle) {
  Gruppe* g = gruppe(mg);
  if (!g || g->abgeschaltet == an) return;
  g->abgeschaltet = an;
  for (size_t i = 0; i < abschaltungen.size();)
    if (abschaltungen[i].mg == mg) abschaltungen.erase(abschaltungen.begin() + i);
    else i++;
  if (an) {
    abschaltungen.push_back(neueMeldung(Art::ABSCHALTUNG, g, 0));
    // Abschalten setzt anstehende Meldungen der Gruppe zurück
    for (size_t i = 0; i < feuer.size();)
      if (feuer[i].mg == mg) feuer.erase(feuer.begin() + i);
      else i++;
    for (size_t i = 0; i < aktiv.size();)
      if (aktiv[i].mg == mg) aktiv.erase(aktiv.begin() + i);
      else i++;
  }
  log(mgText(mg, 0) + (an ? " abgeschaltet (" : " eingeschaltet (") + quelle + ")");
  changed();
}

void Bmz::setStoerung(uint16_t mg, bool an, const char* quelle) {
  Gruppe* g = gruppe(mg);
  if (!g || g->stoerung == an) return;
  g->stoerung = an;
  for (size_t i = 0; i < stoerungen.size();)
    if (stoerungen[i].mg == mg) stoerungen.erase(stoerungen.begin() + i);
    else i++;
  if (an) {
    stoerungen.push_back(neueMeldung(Art::STOERUNG, g, 0));
    summerAb = false;
  }
  log("Störung " + mgText(mg, 0) + (an ? " ansteht (" : " behoben (") + quelle + ")");
  changed();
}

void Bmz::setSystemStoerung(const String& text, bool an, const char* quelle) {
  if (!text.length()) return;
  int idx = -1;
  for (size_t i = 0; i < stoerungen.size(); i++)
    if (stoerungen[i].mg == 0 && stoerungen[i].text1 == text) idx = i;
  if (an && idx < 0) {
    Meldung m = neueMeldung(Art::STOERUNG, nullptr, 0);
    m.text1 = text;
    stoerungen.push_back(m);
    summerAb = false;
    log("Störung: " + text + " (" + quelle + ")");
    changed();
  } else if (!an && idx >= 0) {
    stoerungen.erase(stoerungen.begin() + idx);
    log("Störung behoben: " + text + " (" + quelle + ")");
    changed();
  }
}

void Bmz::rueckstellen(const char* quelle) {
  bool amFbf = strcmp(quelle, "FBF") == 0;
  log(String("BMZ rückstellen (") + quelle + ")");
  size_t n = feuer.size();
  uint32_t now = millis();
  for (auto& a : aktiv)
    if (a.bleibt) wieder.push_back({a.mg, a.m, now + 8000 + (uint32_t)wieder.size() * 1500});
  aktiv.clear();
  feuer.clear();
  ueAusgeloest = false;
  loeschanlage = false;
  summerAb = false;
  // DIN 14661: Rückstellung am FBF löscht die rote LED sofort, Rückstellung durch den
  // Betreiber an der BMZ lässt sie noch 15 Minuten nachleuchten.
  if (amFbf) rueckstellLedBis = 0;
  else if (n) rueckstellLedBis = now + 15UL * 60UL * 1000UL;
  if (!amFbf && n) log("FBF-LED 'BMZ rückstellen' leuchtet 15 min nach (Rückstellung an der BMZ)");
  if (n == 0) log("Rückstellung: keine Brandmeldungen anstehend");
  // Die Schalter am FBF rasten ein und werden durch die Rückstellung NICHT zurückgesetzt
  if (akustikAb) log("Hinweis: 'Akustische Signale ab' ist noch eingeschaltet");
  if (bfsAb) log("Hinweis: 'Brandfallsteuerungen ab' ist noch eingeschaltet");
  if (ueAb) log("Hinweis: 'ÜE ab' ist noch eingeschaltet");
  if (!wieder.empty())
    log(String(wieder.size()) + " Melder weiterhin ausgelöst - Wiederauslösung in ca. 8 s");
  changed();
}

void Bmz::fbfBefehl(Proto::Cmd cmd, const char* quelle) {
  using namespace Proto;
  String q = String(" (") + quelle + ")";
  switch (cmd) {
    case CMD_UE_AB:
      ueAb = !ueAb;
      log(String("ÜE ab: ") + (ueAb ? "EIN" : "AUS") + q);
      break;
    case CMD_UE_PRUEFEN:
      if (ueAb) {
        log("ÜE prüfen - nicht möglich, ÜE ist abgeschaltet" + q);
      } else {
        ueAusgeloest = true;
        log("ÜE prüfen - ÜE ausgelöst (Prüfalarm an Leitstelle)" + q);
      }
      break;
    case CMD_AKUSTIK_AB:
      akustikAb = !akustikAb;
      log(String("Akustische Signale ab: ") + (akustikAb ? "EIN" : "AUS") + q);
      break;
    case CMD_BFS_AB:
      // Abschalten nur außerhalb des Brandmeldezustands wirksam (bereits angesteuerte
      // Brandfallsteuerungen lassen sich nicht nachträglich zurücknehmen)
      if (!bfsAb && !feuer.empty()) {
        log("Brandfallsteuerungen ab - nicht wirksam im Brandmeldezustand" + q);
        return;
      }
      bfsAb = !bfsAb;
      log(String("Brandfallsteuerungen ab: ") + (bfsAb ? "EIN" : "AUS") + q);
      break;
    case CMD_BMZ_RESET:
      rueckstellen(quelle);
      break;
    case CMD_KEY_ON:
      if (!fbfAufgeschlossen) log("FBF aufgeschlossen" + q);
      fbfAufgeschlossen = true;
      break;
    case CMD_KEY_OFF:
      if (fbfAufgeschlossen) log("FBF abgeschlossen" + q);
      fbfAufgeschlossen = false;
      break;
    default:
      return;
  }
  changed();
}

void Bmz::summerQuittieren(const char* quelle) {
  if (summerAb) return;
  summerAb = true;
  log(String("Summer ab (") + quelle + ")");
  changed();
}

void Bmz::lampentest() {
  lampentestBis = millis() + 5000;
  log("Anzeigentest (Ausbilder)");
  changed();
}

void Bmz::kaltstart() {
  feuer.clear();
  stoerungen.clear();
  abschaltungen.clear();
  aktiv.clear();
  wieder.clear();
  for (auto& g : gruppen) {
    g.abgeschaltet = false;
    g.stoerung = false;
  }
  ueAb = ueAusgeloest = akustikAb = bfsAb = loeschanlage = summerAb = false;
  lampentestBis = 0;
  rueckstellLedBis = 0;
  aktSzenario = -1;
  aktSchritt = 0;
  log("Kaltstart - Anlage im Normalzustand");
  changed();
}

// ===========================================================================
//  Szenarien
// ===========================================================================
void Bmz::startSzenario(int index) {
  if (index < 0 || index >= (int)szenarien.size()) return;
  kaltstart();
  aktSzenario = index;
  szenarioStart = millis();
  aktSchritt = 0;
  log("Szenario gestartet: " + szenarien[index].name);
  changed();
  update();
}

void Bmz::stopSzenario() {
  if (aktSzenario < 0) return;
  log("Szenario gestoppt: " + szenarien[aktSzenario].name);
  aktSzenario = -1;
  changed();
}

uint32_t Bmz::szenarioLaufzeit() const {
  return aktSzenario >= 0 ? (millis() - szenarioStart) / 1000 : 0;
}

void Bmz::fuehreAus(const Schritt& s) {
  const char* q = "Szenario";
  if (s.aktion == "alarm" || s.aktion == "loeschanlage") alarm(s.mg, s.m, s.bleibt, q);
  else if (s.aktion == "stoerung") setStoerung(s.mg, true, q);
  else if (s.aktion == "stoerung_aus") setStoerung(s.mg, false, q);
  else if (s.aktion == "abschalten") setAbgeschaltet(s.mg, true, q);
  else if (s.aktion == "einschalten") setAbgeschaltet(s.mg, false, q);
  else if (s.aktion == "systemstoerung") setSystemStoerung(s.text, true, q);
  else if (s.aktion == "systemstoerung_aus") setSystemStoerung(s.text, false, q);
  else if (s.aktion == "rueckstellen") rueckstellen("Betreiber an der BMZ");
  else if (s.aktion == "melder_aus") melderBeruhigt(s.mg, s.m);
  else if (s.aktion == "ue_ab" || s.aktion == "akustik_ab" || s.aktion == "bfs_ab") {
    bool& x = s.aktion == "ue_ab" ? ueAb : (s.aktion == "akustik_ab" ? akustikAb : bfsAb);
    if (!x) {
      x = true;
      log(String(s.aktion == "ue_ab" ? "ÜE ab" : (s.aktion == "akustik_ab" ? "Akustische Signale ab"
                                                                           : "Brandfallsteuerungen ab")) +
          ": EIN (Betreiber an der BMZ)");
      changed();
    }
  }
  else log("Szenario: unbekannte Aktion '" + s.aktion + "'");
}

// Melder "sieht keinen Rauch mehr" (z. B. nach Belüftung): wird nach dem Rückstellen
// nicht erneut auslösen.
void Bmz::melderBeruhigt(uint16_t mg, uint8_t m) {
  for (auto& a : aktiv)
    if (a.mg == mg && (m == 0 || a.m == m)) a.bleibt = false;
  for (size_t i = 0; i < wieder.size();)
    if (wieder[i].mg == mg && (m == 0 || wieder[i].m == m)) wieder.erase(wieder.begin() + i);
    else i++;
  log(mgText(mg, m) + " meldet keinen Rauch mehr - rückstellbar");
  changed();
}

void Bmz::update() {
  uint32_t now = millis();

  // verzögerte Wiederauslösung nach Rückstellung (Melder sieht noch Rauch)
  for (size_t i = 0; i < wieder.size();) {
    if ((int32_t)(now - wieder[i].faellig) >= 0) {
      Wiederausloesung w = wieder[i];
      wieder.erase(wieder.begin() + i);
      alarm(w.mg, w.m, true, "erneute Auslösung");
    } else {
      i++;
    }
  }

  if (aktSzenario >= 0) {
    const Szenario& s = szenarien[aktSzenario];
    uint32_t el = (now - szenarioStart) / 1000;
    while (aktSzenario >= 0 && aktSchritt < s.schritte.size() && s.schritte[aktSchritt].t <= el) {
      fuehreAus(s.schritte[aktSchritt++]);
    }
    if (aktSzenario >= 0 && aktSchritt >= s.schritte.size()) {
      log("Szenario \"" + s.name + "\": alle Schritte ausgeführt");
      aktSzenario = -1;
      changed();
    }
  }
}

// ===========================================================================
//  Zeit & Protokoll
// ===========================================================================
void Bmz::setzeUhrzeit(uint32_t epoch) {
  timeval tv = {(time_t)epoch, 0};
  settimeofday(&tv, nullptr);
}

bool Bmz::uhrzeitGesetzt() { return time(nullptr) > 1600000000; }

String Bmz::zeitText(uint32_t ms, bool sekunden) {
  char buf[12];
  int h, m, s;
  if (uhrzeitGesetzt()) {
    time_t t = time(nullptr) - (time_t)((millis() - ms) / 1000);
    struct tm tm;
    localtime_r(&t, &tm);
    h = tm.tm_hour;
    m = tm.tm_min;
    s = tm.tm_sec;
  } else {
    uint32_t sec = ms / 1000;
    h = (sec / 3600) % 24;
    m = (sec / 60) % 60;
    s = sec % 60;
  }
  if (sekunden) snprintf(buf, sizeof(buf), "%02d:%02d:%02d", h, m, s);
  else snprintf(buf, sizeof(buf), "%02d:%02d", h, m);
  return buf;
}

void Bmz::log(const String& text) {
  logBuf.push_back({millis(), text});
  if (logBuf.size() > 150) logBuf.erase(logBuf.begin());
  Serial.printf("[%s] %s\n", zeitText(millis()).c_str(), text.c_str());
}

// ===========================================================================
//  Zustand als JSON (für die Web-Oberfläche)
// ===========================================================================
static void meldungJson(JsonArray arr, const Meldung& m) {
  JsonObject o = arr.add<JsonObject>();
  o["mg"] = m.mg;
  o["m"] = m.melder;
  o["typ"] = typKurz(m.typ);
  o["t1"] = m.text1;
  o["t2"] = m.text2;
  o["lk"] = m.laufkarte;
  o["zeit"] = Bmz::zeitText(m.ms);
}

void Bmz::stateJson(JsonDocument& doc) const {
  doc["rev"] = revision;
  doc["zeit"] = zeitText(millis());
  doc["uhrGesetzt"] = uhrzeitGesetzt();
  doc["objekt"] = objekt;
  doc["adresse"] = adresse;
  doc["ueAb"] = ueAb;
  doc["ueAusgeloest"] = ueAusgeloest;
  doc["akustikAb"] = akustikAb;
  doc["bfsAb"] = bfsAb;
  doc["loeschanlage"] = loeschanlage;
  doc["rueckstellLed"] = (ledBits() & Proto::LED_RUECKSTELLEN) != 0;
  doc["summerAb"] = summerAb;
  doc["summerStumm"] = summerStumm;
  doc["hupenStumm"] = hupenStumm;
  doc["hupen"] = hupenAktiv();
  doc["lautstaerke"] = lautstaerke;
  doc["fbfVerbunden"] = fbfVerbunden();
  doc["fbfAufgeschlossen"] = fbfAufgeschlossen;
  doc["schluessel"] = schluesselNoetig;

  JsonArray f = doc["feuer"].to<JsonArray>();
  for (auto& m : feuer) meldungJson(f, m);
  JsonArray s = doc["stoerungen"].to<JsonArray>();
  for (auto& m : stoerungen) meldungJson(s, m);
  JsonArray a = doc["abschaltungen"].to<JsonArray>();
  for (auto& m : abschaltungen) meldungJson(a, m);

  JsonArray ga = doc["gruppen"].to<JsonArray>();
  for (auto& g : gruppen) {
    JsonObject o = ga.add<JsonObject>();
    o["mg"] = g.mg;
    o["text"] = g.text;
    o["typ"] = typKurz(g.typ);
    o["lk"] = g.laufkarte;
    o["ab"] = g.abgeschaltet;
    o["st"] = g.stoerung;
    JsonArray ma = o["melder"].to<JsonArray>();
    for (auto& m : g.melder) {
      JsonObject mo = ma.add<JsonObject>();
      mo["nr"] = m.nr;
      mo["text"] = m.text;
      mo["aktiv"] = melderAktiv(g.mg, m.nr);
    }
  }

  JsonArray sa = doc["szenarien"].to<JsonArray>();
  for (auto& sz : szenarien) {
    JsonObject o = sa.add<JsonObject>();
    o["name"] = sz.name;
    o["beschreibung"] = sz.beschreibung;
    o["dauer"] = sz.schritte.empty() ? 0 : sz.schritte.back().t;
    o["schritte"] = sz.schritte.size();
  }
  JsonObject sz = doc["szenario"].to<JsonObject>();
  sz["index"] = aktSzenario;
  sz["laufzeit"] = szenarioLaufzeit();
  sz["schritt"] = aktSchritt;

  JsonArray la = doc["log"].to<JsonArray>();
  int n = 0;
  for (auto it = logBuf.rbegin(); it != logBuf.rend() && n < 80; ++it, ++n) {
    JsonObject o = la.add<JsonObject>();
    o["zeit"] = zeitText(it->ms);
    o["text"] = it->text;
  }
}
