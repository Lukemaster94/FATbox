// FATbox – simulierte Brandmelderzentrale (BMZ)
#include "bmz.h"
#include "vorlagen.h"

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
//  Standard-Konfiguration: Schule am Lindenhof (fiktiver Name, Übungsobjekt)
//  (Meldergruppen und Meldertexte nach einem realen Schulgebäude, Laufkarte = MG)
// ===========================================================================
const char* Bmz::defaultConfig() {
  return R"json({
  "objekt": "Schule am Lindenhof",
  "adresse": "Lindenhofweg 3, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true },
  "gruppen": [
    {"mg": 1, "text": "AM OG Sanitätsraum", "typ": "RM", "lk": 1, "melder": ["AM OG Sanitätsraum"]},
    {"mg": 2, "text": "AM OG Klasse 2", "typ": "RM", "lk": 2, "melder": ["AM OG Klasse 2", "AM OG Klasse 2"]},
    {"mg": 3, "text": "AM OG ZD Klasse 2", "typ": "RM", "lk": 3, "melder": ["AM OG ZD Klasse 2", "AM OG ZD Klasse 2"]},
    {"mg": 4, "text": "AM OG Flur 1", "typ": "RM", "lk": 4, "melder": ["AM OG Flur 1", "AM OG Flur 1", "AM OG Flur 1", "AM OG Flur 1"]},
    {"mg": 5, "text": "AM OG ZD Flur 1", "typ": "RM", "lk": 5, "melder": ["AM OG ZD Flur 1", "AM OG ZD Flur 1", "AM OG ZD Flur 1", "AM OG ZD Flur 1"]},
    {"mg": 6, "text": "AM OG Klassenräume", "typ": "RM", "lk": 6, "melder": ["AM OG Klasse 4", "AM OG Klasse 4", "AM OG Klasse 4", "AM OG Klasse 4", "AM OG Unterricht", "AM OG Unterricht", "AM OG Kunst", "AM OG Kunst", "AM OG Kunst"]},
    {"mg": 7, "text": "OG ZD Klassenräume", "typ": "RM", "lk": 7, "melder": ["AM OG ZD Unterricht", "AM OG ZD Unterricht", "AM OG ZD Kunst", "AM OG ZD Kunst", "AM OG ZD Kunst"]},
    {"mg": 8, "text": "AM OG Klasse 1/ELT", "typ": "RM", "lk": 8, "melder": ["AM OG Klasse 1", "AM OG Klasse 1", "AM OG Klasse 1", "AM OG ELT-Raum"]},
    {"mg": 9, "text": "AM OG ZD Klasse 1", "typ": "RM", "lk": 9, "melder": ["AM OG ZD Klasse 1", "AM OG ZD Klasse 1"]},
    {"mg": 10, "text": "DKM OG Flur 1", "typ": "HFM", "lk": 10, "melder": ["DKM OG Flur 1", "DKM OG Flur 1"]},
    {"mg": 11, "text": "AM OG Räume", "typ": "RM", "lk": 11, "melder": ["AM OG Klasse 3", "AM OG Klasse 3", "AM OG WC Jungen", "AM OG Technik 1.3"]},
    {"mg": 12, "text": "AM OG ZD Räume", "typ": "RM", "lk": 12, "melder": ["AM OG ZD Klasse 3", "AM OG ZD WC Jungen", "AM OG ZD Technik 1.3"]},
    {"mg": 13, "text": "AM OG Werken/WC", "typ": "RM", "lk": 13, "melder": ["AM OG WC Mädchen", "AM OG Werken", "AM OG Werken", "AM OG Werken", "AM OG ELT Raum 1.2"]},
    {"mg": 14, "text": "AM OG ZD Werken/WC", "typ": "RM", "lk": 14, "melder": ["AM OG ZD WC Mädchen", "AM OG ZD Werken", "AM OG ZD Werken"]},
    {"mg": 15, "text": "AM OG Räume", "typ": "RM", "lk": 15, "melder": ["AM OG Klasse 5", "AM OG Klasse 5", "AM OG Klasse 5", "AM OG Umkleide", "AM OG Lager", "OG Küche/Forschung", "OG Küche/Forschung", "OG Küche/Forschung"]},
    {"mg": 16, "text": "AM OG ZD Räume", "typ": "RM", "lk": 16, "melder": ["AM OG ZD Klasse 5", "AM OG ZD Klasse 5", "AM OG ZD Umkleide", "AM OG ZD Lager", "OG ZD Küche/Forsch.", "OG ZD Küche/Forsch."]},
    {"mg": 17, "text": "AM OG Flur 2", "typ": "RM", "lk": 17, "melder": ["AM OG Flur 2", "AM OG Flur 2", "AM OG Flur 2", "AM OG Flur 2"]},
    {"mg": 18, "text": "AM OG ZD Flur 2", "typ": "RM", "lk": 18, "melder": ["AM OG ZD Flur 2", "AM OG ZD Flur 2", "AM OG ZD Flur 2", "AM OG ZD Flur 2"]},
    {"mg": 19, "text": "DKM OG Flur 2", "typ": "HFM", "lk": 19, "melder": ["DKM OG Flur 2", "DKM OG Flur 2"]},
    {"mg": 20, "text": "AM Treppenhaus 2", "typ": "RM", "lk": 20, "melder": ["EG/OG Treppenhaus 2", "AM OG Treppenhaus 2"]},
    {"mg": 21, "text": "AM OG BMZ Schrank", "typ": "RM", "lk": 21, "melder": ["AM OG BMZ Schrank"]},
    {"mg": 22, "text": "AM Treppenhaus 1", "typ": "RM", "lk": 22, "melder": ["EG/OG Treppenhaus 1", "AM OG Treppenhaus 1"]},
    {"mg": 23, "text": "AM EG Flur Eingang", "typ": "RM", "lk": 23, "melder": ["AM EG Flur Eingang", "AM EG Flur Eingang", "AM EG Flur Eingang", "AM EG Flur Eingang", "AM EG Flur Eingang", "AM EG Flur Eingang", "AM EG Flur Eingang"]},
    {"mg": 24, "text": "EG ZD Flur Eingang", "typ": "RM", "lk": 24, "melder": ["EG ZD Flur Eingang", "EG ZD Flur Eingang", "EG ZD Flur Eingang", "EG ZD Flur Eingang", "EG ZD Flur Eingang", "EG ZD Flur Eingang"]},
    {"mg": 25, "text": "AM EG Flur", "typ": "RM", "lk": 25, "melder": ["AM EG Flur", "AM EG Flur"]},
    {"mg": 26, "text": "AM EG ZD Flur", "typ": "RM", "lk": 26, "melder": ["AM EG ZD Flur", "AM EG ZD Flur"]},
    {"mg": 27, "text": "AM EG Flur", "typ": "RM", "lk": 27, "melder": ["AM EG Flur", "AM EG Flur"]},
    {"mg": 28, "text": "AM EG ZD Flur", "typ": "RM", "lk": 28, "melder": ["AM EG ZD Flur", "AM EG ZD Flur"]},
    {"mg": 29, "text": "AM EG Treppenhaus 2", "typ": "RM", "lk": 29, "melder": ["AM EG Treppenhaus 2"]},
    {"mg": 30, "text": "EG ZD Treppenhaus 2", "typ": "RM", "lk": 30, "melder": ["EG ZD Treppenhaus 2"]},
    {"mg": 31, "text": "AM EG Büros", "typ": "RM", "lk": 31, "melder": ["AM EG Rektor", "AM EG Sekretariat", "AM EG Konrektor"]},
    {"mg": 32, "text": "AM EG ZD Büros", "typ": "RM", "lk": 32, "melder": ["AM EG ZD Rektor", "AM EG ZD Sekretariat", "AM EG ZD Konrektor"]},
    {"mg": 33, "text": "AM EG Lehrerzimmer", "typ": "RM", "lk": 33, "melder": ["AM EG Lehrerzimmer", "AM EG Lehrerzimmer", "AM EG Lehrerzimmer"]},
    {"mg": 34, "text": "EG ZD Lehrerzimmer", "typ": "RM", "lk": 34, "melder": ["EG ZD Lehrerzimmer", "EG ZD Lehrerzimmer", "EG ZD Lehrerzimmer"]},
    {"mg": 35, "text": "AM EG ELT-Raum", "typ": "RM", "lk": 35, "melder": ["AM EG ELT-Raum"]},
    {"mg": 36, "text": "AM EG WC Räume", "typ": "RM", "lk": 36, "melder": ["AM EG Archiv", "AM EG Putzraum", "AM EG WC Damen", "AM EG Flur WC Damen", "AM EG Beh. WC", "AM EG WC Herren", "AM EG WC Mädchen", "AM EG WC Jungen"]},
    {"mg": 37, "text": "AM EG ZD WC Räume", "typ": "RM", "lk": 37, "melder": ["AM EG ZD Archiv", "AM EG ZD Putzraum", "AM EG ZD WC Damen", "EG ZD Flur WC Damen", "AM EG ZD Beh. WC", "AM EG ZD WC Herren", "AM EG ZD WC Mädchen", "AM EG ZD WC Jungen"]},
    {"mg": 38, "text": "AM EG Räume", "typ": "RM", "lk": 38, "melder": ["AM EG Hausmeister", "AM EG Beratung", "AM EG Besprechung", "AM EG Erste Hilfe"]},
    {"mg": 39, "text": "AM EG ZD Räume", "typ": "RM", "lk": 39, "melder": ["AM EG ZD Hausmeister", "AM EG ZD Beratung", "AM EG ZD Besprechung", "AM EG ZD Erste Hilfe"]},
    {"mg": 40, "text": "AM EG Flur", "typ": "RM", "lk": 40, "melder": ["AM EG Flur"]},
    {"mg": 41, "text": "AM EG ZD Flur", "typ": "RM", "lk": 41, "melder": ["AM EG Flur"]},
    {"mg": 42, "text": "AM EG Spielraum", "typ": "RM", "lk": 42, "melder": ["AM EG Spielraum", "AM EG Spielraum", "AM EG Spielraum", "AM EG Spielraum", "AM EG Spielraum"]},
    {"mg": 43, "text": "AM EG ZD Spielraum", "typ": "RM", "lk": 43, "melder": ["AM EG ZD Spielraum", "AM EG ZD Spielraum", "AM EG ZD Spielraum"]},
    {"mg": 44, "text": "AM EG Ruhe/Kunst", "typ": "RM", "lk": 44, "melder": ["AM EG Lese-/Ruheraum", "AM EG Lese-/Ruheraum", "EG Musik-/Kunstraum", "EG Musik-/Kunstraum"]},
    {"mg": 45, "text": "AM EG ZD Ruhe/Kunst", "typ": "RM", "lk": 45, "melder": ["EG ZD Lese-/Ruheraum", "EG ZD Lese-/Ruheraum", "EG ZD Musik/Kunst", "EG ZD Musik/Kunst"]},
    {"mg": 46, "text": "DKM EG Flur", "typ": "HFM", "lk": 46, "melder": ["DKM EG Flur"]},
    {"mg": 47, "text": "DKM EG Flur", "typ": "HFM", "lk": 47, "melder": ["DKM EG Flur"]},
    {"mg": 48, "text": "DKM EG Flur Eingang", "typ": "HFM", "lk": 48, "melder": ["DKM EG Flur Eingang", "DKM EG Flur Eingang"]},
    {"mg": 49, "text": "AM OG Übergang 1", "typ": "RM", "lk": 49, "melder": ["AM OG Übergang 1", "AM OG Übergang 1", "AM OG Übergang 1"]},
    {"mg": 50, "text": "AM OG Übergang 2", "typ": "RM", "lk": 50, "melder": ["AM OG Übergang 2", "AM OG Übergang 2", "AM OG Übergang 2"]}
  ],
  "szenarien": [
    { "name": "Küchenbrand Küche/Forschung",
      "beschreibung": "Wärmemelder in der Küche/Forschung OG, Ausbreitung in die Zwischendecke. Lernziel: erste/letzte Meldung lesen, weitere Meldungen blättern.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 15, "m": 6},
        {"t": 60, "aktion": "alarm", "mg": 15, "m": 7},
        {"t": 120, "aktion": "alarm", "mg": 16, "m": 5}
      ] },
    { "name": "Täuschungsalarm Sekretariat",
      "beschreibung": "Einzelner Melder im Sekretariat (Staub aus dem Kopierer). Nach Erkundung über das FBF rückstellbar.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 31, "m": 2, "bleibt": false}
      ] },
    { "name": "Handfeuermelder Eingang",
      "beschreibung": "Druckknopfmelder am Haupteingang eingeschlagen. Löst nach dem Rückstellen erneut aus, bis der Melder vor Ort zurückgesetzt ist (Ausbilder: Melder zurücksetzen).",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 48, "m": 1}
      ] },
    { "name": "Brand Zwischendecke Eingang",
      "beschreibung": "Verdeckter Brand in der Zwischendecke Flur Eingang EG, Folgemeldungen in kurzen Abständen. Lernziel: Brandausbreitung am FAT erkennen.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 24, "m": 2},
        {"t": 45, "aktion": "alarm", "mg": 24, "m": 3},
        {"t": 90, "aktion": "alarm", "mg": 24, "m": 5}
      ] },
    { "name": "Brandausbreitung Werkraum",
      "beschreibung": "Brand im Werkraum OG, Ausbreitung über Zwischendecke und Flur 2, Person betätigt Handfeuermelder. Viele Meldungen zum Blättern.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 13, "m": 3},
        {"t": 40, "aktion": "alarm", "mg": 13, "m": 2},
        {"t": 75, "aktion": "alarm", "mg": 14, "m": 2},
        {"t": 110, "aktion": "alarm", "mg": 17, "m": 1},
        {"t": 150, "aktion": "alarm", "mg": 19, "m": 1}
      ] },
    { "name": "Betreiber hat schon zurückgestellt",
      "beschreibung": "Hausmeister stellt die BMZ vor Eintreffen zurück. FAT ist leer, aber die rote LED 'BMZ rückstellen' am FBF leuchtet 15 min nach. Lernziel: trotzdem erkunden!",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 33, "m": 2, "bleibt": false},
        {"t": 45, "aktion": "rueckstellen"}
      ] },
    { "name": "ÜE ab wegen Bauarbeiten",
      "beschreibung": "Betreiber hat die ÜE wegen Bauarbeiten abgeschaltet (gelbe LED 'ÜE ab' am FBF). Brand im Lager OG - keine Weiterleitung an die Leitstelle.",
      "schritte": [
        {"t": 0, "aktion": "ue_ab"},
        {"t": 20, "aktion": "alarm", "mg": 15, "m": 5},
        {"t": 70, "aktion": "alarm", "mg": 16, "m": 4}
      ] },
    { "name": "Revision: abgeschaltete Gruppe",
      "beschreibung": "MG 7 (ZD Klassenräume OG) abgeschaltet, Störung MG 12. Melder in MG 7 löst ohne Meldung aus, danach Handfeuermelder OG Flur 1. Lernziel: Anzeigeebene Störung/Abschaltung abrufen.",
      "schritte": [
        {"t": 0, "aktion": "abschalten", "mg": 7},
        {"t": 0, "aktion": "stoerung", "mg": 12},
        {"t": 20, "aktion": "alarm", "mg": 7, "m": 3},
        {"t": 40, "aktion": "alarm", "mg": 10, "m": 1}
      ] },
    { "name": "Brand im BMZ-Raum",
      "beschreibung": "Ersatz für 'Sprinkler Tiefgarage' (keine Löschanlage im Objekt): Rauch im BMZ-Schrank OG, Folgemeldung Flur 1. Lernziel: Zentrale selbst betroffen, Weg zur BMZ planen.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 21, "m": 1},
        {"t": 30, "aktion": "alarm", "mg": 4, "m": 2}
      ] },
    { "name": "Schwelbrand Technik 1.3",
      "beschreibung": "Raummelder und Zwischendecke im Technikraum 1.3. Nach 5 min ist der Raum belüftet - erst dann lässt sich die BMZ dauerhaft zurückstellen.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 11, "m": 4},
        {"t": 30, "aktion": "alarm", "mg": 12, "m": 3},
        {"t": 300, "aktion": "melder_aus", "mg": 11},
        {"t": 300, "aktion": "melder_aus", "mg": 12}
      ] },
    { "name": "Störung und Brand",
      "beschreibung": "Drahtbruch MG 18 (Störung, nur gelbe LED am FAT), danach Brand im Spielraum EG.",
      "schritte": [
        {"t": 0, "aktion": "stoerung", "mg": 18},
        {"t": 60, "aktion": "alarm", "mg": 42, "m": 1}
      ] },
    { "name": "Netzausfall",
      "beschreibung": "Nur Störungen - kein Brand. Am FAT über die Taste Anzeigeebene abrufen.",
      "schritte": [
        {"t": 0, "aktion": "systemstoerung", "text": "Netzausfall Notstrom"},
        {"t": 90, "aktion": "systemstoerung", "text": "Akku Spannung tief"}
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
  String fatText = doc["einstellungen"]["fatText"] | "melder";
  if (fatText != "melder" && fatText != "gruppe") {
    fehler = "einstellungen.fatText: 'melder' oder 'gruppe'";
    return false;
  }
  int erk = doc["einstellungen"]["erkundungszeit"] | 0;
  if (erk < 0 || erk > 600) {
    fehler = "einstellungen.erkundungszeit: 0 bis 600 s";
    return false;
  }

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
      x.m = st["m"] | (x.aktion == "melder_aus" ? 0 : 1);
      x.bleibt = st["bleibt"] | true;
      x.text = st["text"] | "";
      s.schritte.push_back(x);
    }
    std::stable_sort(s.schritte.begin(), s.schritte.end(),
                     [](const Schritt& a, const Schritt& b) { return a.t < b.t; });
    // Schritte sofort beim Speichern prüfen, nicht erst mitten in der Übung
    for (size_t i = 0; i < s.schritte.size(); i++) {
      const Schritt& x = s.schritte[i];
      String wo = "Szenario \"" + s.name + "\", Schritt " + String((unsigned)(i + 1)) + " (t=" +
                  String((unsigned)x.t) + "): ";
      static const char* const AKTIONEN[] = {"alarm", "loeschanlage", "stoerung", "stoerung_aus",
                                             "abschalten", "einschalten", "systemstoerung",
                                             "systemstoerung_aus", "rueckstellen", "melder_aus",
                                             "ue_ab", "akustik_ab", "bfs_ab"};
      bool bekannt = false;
      for (const char* a : AKTIONEN)
        if (x.aktion == a) bekannt = true;
      if (!bekannt) {
        fehler = wo + "unbekannte Aktion '" + x.aktion + "'";
        return false;
      }
      bool braucheMg = x.aktion == "alarm" || x.aktion == "loeschanlage" || x.aktion == "stoerung" ||
                       x.aktion == "stoerung_aus" || x.aktion == "abschalten" ||
                       x.aktion == "einschalten" || x.aktion == "melder_aus";
      if (braucheMg) {
        const Gruppe* gx = nullptr;
        for (auto& g : neueGruppen)
          if (g.mg == x.mg) gx = &g;
        if (!gx) {
          fehler = wo + "MG " + String(x.mg) + " existiert nicht";
          return false;
        }
        bool pruefeMelder = x.aktion == "alarm" || x.aktion == "loeschanlage" ||
                            (x.aktion == "melder_aus" && x.m != 0);
        if (pruefeMelder) {
          bool ok = false;
          for (auto& me : gx->melder)
            if (me.nr == x.m) ok = true;
          if (!ok) {
            fehler = wo + "Melder " + String(x.mg) + "/" + String(x.m) + " existiert nicht";
            return false;
          }
        }
      }
      if ((x.aktion == "systemstoerung" || x.aktion == "systemstoerung_aus") && !x.text.length()) {
        fehler = wo + "'text' fehlt";
        return false;
      }
    }
    neueSzenarien.push_back(s);
  }

  // übernehmen
  objekt = doc["objekt"] | "Übungsobjekt";
  adresse = doc["adresse"] | "";
  wlanSsid = doc["wlan"]["ssid"] | "";
  wlanPass = doc["wlan"]["passwort"] | "feuerwehr112";
  lautstaerke = doc["einstellungen"]["lautstaerke"] | 60;
  schluesselNoetig = doc["einstellungen"]["fbfSchluessel"] | true;
  fatMelderText = fatText == "melder";
  ausbilderZeile = doc["einstellungen"]["ausbilderZeile"] | true;
  webPin = doc["einstellungen"]["webPin"] | "";
  erkundungszeit = (uint16_t)erk;
  configRev++;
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

static const char* PROFILES_PATH = "/profiles.json";
static constexpr size_t MAX_PROFILE = 6;

static bool validProfilId(const String& id) {
  return id.length() == 2 && id[0] == 'p' && id[1] >= '0' && id[1] <= ('0' + (char)MAX_PROFILE - 1);
}

static void leseProfilListe(JsonDocument& doc) {
  fs::File f = LittleFS.open(PROFILES_PATH, "r");
  if (f) {
    String s = f.readString();
    f.close();
    if (deserializeJson(doc, s.c_str(), s.length()) == DeserializationError::Ok &&
        doc.is<JsonArray>())
      return;
  }
  doc.to<JsonArray>();
}

static bool schreibeProfilListe(const JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  fs::File f = LittleFS.open(PROFILES_PATH, "w");
  if (!f) return false;
  size_t w = f.print(out);
  f.close();
  return w == out.length();
}

bool Bmz::ladeVorlage(const String& id, String& fehler) {
  for (const auto& v : Vorlagen::LISTE) {
    if (id != v.id) continue;
    if (!v.json) {
      restoreDefaultConfig();
      return true;
    }
    return saveConfig(String(v.json), fehler);
  }
  fehler = "Vorlage nicht gefunden";
  return false;
}

bool Bmz::saveProfile(const String& rawName, String& fehler) {
  String name = rawName;
  name.trim();
  if (name.length() < 1 || name.length() > 40) {
    fehler = "Profilname: 1 bis 40 Zeichen";
    return false;
  }
  if (configText.length() > 24000) {
    fehler = "Konfiguration zu groß für Profil-Speicher (max. 24 KB)";
    return false;
  }
  JsonDocument doc;
  leseProfilListe(doc);
  JsonArray arr = doc.as<JsonArray>();

  String id;
  bool neu = true;
  bool belegt[MAX_PROFILE] = {};
  for (JsonObject o : arr) {
    String oid = o["id"] | "";
    if (validProfilId(oid)) belegt[oid[1] - '0'] = true;
    if (String(o["name"] | "") == name && validProfilId(oid)) {
      id = oid;
      neu = false;
    }
  }
  if (neu) {
    for (size_t i = 0; i < MAX_PROFILE; i++) {
      if (!belegt[i]) {
        id = String("p") + String((unsigned)i);
        break;
      }
    }
    if (!id.length()) {
      fehler = "Maximal 6 Profile speicherbar (bitte erst eins löschen)";
      return false;
    }
  }

  String path = "/" + id + ".json";
  fs::File f = LittleFS.open(path.c_str(), "w");
  if (!f) {
    fehler = "Profil konnte nicht geschrieben werden";
    return false;
  }
  size_t w = f.print(configText);
  f.close();
  if (w != configText.length()) {
    LittleFS.remove(path.c_str());
    fehler = "Speicher voll (Profil zu groß)";
    return false;
  }

  if (neu) {
    JsonObject o = arr.add<JsonObject>();
    o["id"] = id;
    o["name"] = name;
  }
  if (!schreibeProfilListe(doc)) {
    fehler = "Profil-Verzeichnis konnte nicht gespeichert werden";
    return false;
  }
  log("Profil gespeichert: " + name);
  return true;
}

bool Bmz::loadProfile(const String& id, String& fehler) {
  if (!validProfilId(id)) {
    fehler = "ungültige Profil-ID";
    return false;
  }
  String path = "/" + id + ".json";
  fs::File f = LittleFS.open(path.c_str(), "r");
  if (!f) {
    fehler = "Profil nicht gefunden";
    return false;
  }
  String json = f.readString();
  f.close();
  if (!json.length()) {
    fehler = "Profil ist leer";
    return false;
  }
  return saveConfig(json, fehler);
}

bool Bmz::deleteProfile(const String& id, String& fehler) {
  if (!validProfilId(id)) {
    fehler = "ungültige Profil-ID";
    return false;
  }
  String path = "/" + id + ".json";
  LittleFS.remove(path.c_str());
  JsonDocument doc;
  leseProfilListe(doc);
  JsonArray arr = doc.as<JsonArray>();
  for (size_t i = 0; i < arr.size();) {
    if (String(arr[i]["id"] | "") == id) arr.remove(i);
    else i++;
  }
  if (arr.size() == 0) LittleFS.remove(PROFILES_PATH);
  else if (!schreibeProfilListe(doc)) {
    fehler = "Profil-Verzeichnis konnte nicht aktualisiert werden";
    return false;
  }
  return true;
}

void Bmz::profilesJson(JsonDocument& doc) const {
  JsonArray va = doc["vorlagen"].to<JsonArray>();
  for (const auto& v : Vorlagen::LISTE) {
    JsonObject o = va.add<JsonObject>();
    o["id"] = v.id;
    o["name"] = v.name;
    o["kurz"] = v.kurz;
  }
  JsonDocument pdoc;
  leseProfilListe(pdoc);
  JsonArray pa = doc["profile"].to<JsonArray>();
  for (JsonObject src : pdoc.as<JsonArray>()) {
    JsonObject o = pa.add<JsonObject>();
    // Als String kopieren: ein const char* würde ArduinoJson 7.2 nur verlinken und auf
    // pdoc zeigen, das beim Verlassen der Funktion freigegeben wird.
    o["id"] = String(src["id"] | "");
    o["name"] = String(src["name"] | "");
  }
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
  if (!feuer.empty() || rueckstellLedAktiv()) b |= LED_RUECKSTELLEN;
  return b;
}

bool Bmz::rueckstellLedAktiv() const {
  return rueckstellLedBis && (int32_t)(rueckstellLedBis - millis()) > 0;
}

uint16_t Bmz::erkundungsRestSek() const {
  if (!ueVerzoegertBis || ueAusgeloest || ueAb || feuer.empty()) return 0;
  int32_t rest = (int32_t)(ueVerzoegertBis - millis());
  if (rest <= 0) return 0;
  return (uint16_t)((rest + 999) / 1000);
}

void Bmz::setErkundungszeit(uint16_t sek, const char* quelle) {
  sek = min<uint16_t>(sek, 600);
  if (sek == erkundungszeit && !(sek == 0 && ueVerzoegertBis)) return;
  erkundungszeit = sek;
  String q = quelle ? String(" (") + quelle + ")" : String();
  if (sek == 0) {
    if (ueVerzoegertBis && !feuer.empty() && !ueAb && !ueAusgeloest) {
      ueVerzoegertBis = 0;
      ueAusgeloest = true;
      log("Nachtbetrieb aktiviert - ÜE sofort ausgelöst" + q);
    } else {
      ueVerzoegertBis = 0;
      log("Nachtbetrieb aktiviert (ÜE sofort)" + q);
    }
  } else {
    if (ueVerzoegertBis && !feuer.empty() && !ueAb && !ueAusgeloest) {
      ueVerzoegertBis = millis() + (uint32_t)sek * 1000UL;
      if (!ueVerzoegertBis) ueVerzoegertBis = 1;
    }
    log("Tagbetrieb: Erkundungszeit " + String(sek) + " s" + q);
  }
  changed();
}

void Bmz::ueSofortAusloesen(const char* quelle) {
  ueVerzoegertBis = 0;
  if (feuer.empty() || ueAb || ueAusgeloest) return;
  ueAusgeloest = true;
  log(String("ÜE sofort ausgelöst (") + (quelle ? quelle : "Ausbilder") + ")");
  changed();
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
  // "Akustische Signale ab" ist ein rastender Schalter und bleibt eingerastet. Eine
  // Folgemeldung löst die Hupen trotzdem erneut aus (zum Abstellen Schalter lösen und neu betätigen).
  if (akustikAb && !erst && !hupeFolge) {
    hupeFolge = true;
    log("Folgemeldung: akustische Signale erneut ausgelöst (zum Abstellen Schalter lösen und neu betätigen)");
  }

  if (g->typ == MelderTyp::LA && !loeschanlage) {
    loeschanlage = true;
    log("Löschanlage ausgelöst");
  }
  if (!ueAb) {
    // Im Tagbetrieb verzögern einzelne automatische Melder die ÜE um die Erkundungszeit;
    // Handfeuermelder, Löschanlagen und Folgemeldungen lösen die ÜE immer sofort aus.
    bool sofort = erkundungszeit == 0 || g->typ == MelderTyp::HFM || g->typ == MelderTyp::LA ||
                  feuer.size() >= 2;
    if (sofort) {
      bool uebersteuert = ueVerzoegertBis != 0;
      ueVerzoegertBis = 0;
      if (!ueAusgeloest) {
        log(uebersteuert ? "Erkundungszeit durch HFM/Folgemeldung beendet - ÜE ausgelöst"
                         : "ÜE ausgelöst - Alarmierung der Feuerwehr");
      }
      ueAusgeloest = true;
    } else if (!ueAusgeloest && !ueVerzoegertBis) {
      ueVerzoegertBis = millis() + (uint32_t)erkundungszeit * 1000UL;
      if (!ueVerzoegertBis) ueVerzoegertBis = 1;
      log("Tagbetrieb: Erkundungszeit läuft (" + String(erkundungszeit) + " s bis ÜE)");
    }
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
    // geplante Wiederauslösungen der Gruppe entfallen ebenfalls
    for (size_t i = 0; i < wieder.size();)
      if (wieder[i].mg == mg) wieder.erase(wieder.begin() + i);
      else i++;
    if (feuer.empty()) ueVerzoegertBis = 0;
    // Löschanlage nur weiter anzeigen, solange noch eine LA-Meldung ansteht
    bool laNoch = false;
    for (auto& f : feuer) {
      const Gruppe* fg = gruppe(f.mg);
      if (fg && fg->typ == MelderTyp::LA) laNoch = true;
    }
    if (loeschanlage && !laNoch) {
      loeschanlage = false;
      log("Löschanlage ausgelöst: Anzeige zurückgenommen (Gruppe abgeschaltet)");
    }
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
  bool amFbf = strncmp(quelle, "FBF", 3) == 0;
  log(String("BMZ rückstellen (") + quelle + ")");
  size_t n = feuer.size();
  uint32_t now = millis();
  for (auto& a : aktiv)
    if (a.bleibt) wieder.push_back({a.mg, a.m, now + 8000 + (uint32_t)wieder.size() * 1500});
  bool erkundungLief = ueVerzoegertBis != 0 && !ueAusgeloest;
  ueVerzoegertBis = 0;
  aktiv.clear();
  feuer.clear();
  ueAusgeloest = false;
  uePruefBis = 0;
  loeschanlage = false;
  summerAb = false;
  hupeFolge = false;
  // DIN 14661: Rückstellung am FBF löscht die rote LED sofort, Rückstellung durch den
  // Betreiber an der BMZ lässt sie noch 15 Minuten nachleuchten.
  if (amFbf) rueckstellLedBis = 0;
  else if (n) rueckstellLedBis = now + 15UL * 60UL * 1000UL;
  if (!amFbf && n) log("FBF-LED 'BMZ rückstellen' leuchtet 15 min nach (Rückstellung an der BMZ)");
  if (erkundungLief) log("Erkundungszeit gestoppt - keine Alarmierung der Feuerwehr");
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
      if (ueAb) ueVerzoegertBis = 0;
      log(String("ÜE ab: ") + (ueAb ? "EIN" : "AUS") + q);
      break;
    case CMD_UE_PRUEFEN:
      if (ueAb) {
        log("ÜE prüfen - nicht möglich, ÜE ist abgeschaltet" + q);
      } else {
        ueAusgeloest = true;
        uePruefBis = millis() + 4000;
        if (!uePruefBis) uePruefBis = 1;
        log("ÜE prüfen - Prüfimpuls an die Leitstelle (4 s)" + q);
      }
      break;
    case CMD_AKUSTIK_AB:
      akustikAb = !akustikAb;
      hupeFolge = false;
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
  if (!lampentestBis) lampentestBis = 1;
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
  uePruefBis = 0;
  ueVerzoegertBis = 0;
  hupeFolge = false;
  rueckstellLedBis = 0;
  aktSzenario = -1;
  aktSchritt = 0;
  szenarioPause = false;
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
  szenarioPause = false;
  log("Szenario gestartet: " + szenarien[index].name);
  changed();
  update();
}

void Bmz::stopSzenario() {
  if (aktSzenario < 0) return;
  log("Szenario gestoppt: " + szenarien[aktSzenario].name);
  aktSzenario = -1;
  szenarioPause = false;
  changed();
}

void Bmz::pauseSzenario(bool pause) {
  if (aktSzenario < 0 || szenarioPause == pause) return;
  if (pause) {
    szenarioPause = true;
    szenarioPauseSeit = millis();
    log("Szenario pausiert: " + szenarien[aktSzenario].name);
  } else {
    szenarioStart += (millis() - szenarioPauseSeit);
    szenarioPause = false;
    log("Szenario fortgesetzt: " + szenarien[aktSzenario].name);
  }
  changed();
}

void Bmz::naechsterSzenarioSchritt() {
  if (aktSzenario < 0) return;
  const Szenario& s = szenarien[aktSzenario];
  if (aktSchritt >= s.schritte.size()) return;
  uint32_t zielT = s.schritte[aktSchritt].t;
  uint32_t ref = szenarioPause ? szenarioPauseSeit : millis();
  if (zielT * 1000UL > ref - szenarioStart) szenarioStart = ref - zielT * 1000UL;
  log("Szenario: nächster Schritt vorgezogen (t=" + String((unsigned)zielT) + " s)");
  while (aktSzenario >= 0 && aktSchritt < s.schritte.size() && s.schritte[aktSchritt].t <= zielT) {
    fuehreAus(s.schritte[aktSchritt++]);
  }
  if (aktSzenario >= 0 && aktSchritt >= s.schritte.size()) {
    log("Szenario \"" + s.name + "\": alle Schritte ausgeführt");
    aktSzenario = -1;
    szenarioPause = false;
  }
  changed();
}

uint32_t Bmz::szenarioLaufzeit() const {
  if (aktSzenario < 0) return 0;
  uint32_t ref = szenarioPause ? szenarioPauseSeit : millis();
  return (ref - szenarioStart) / 1000;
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
      if (s.aktion == "ue_ab") ueVerzoegertBis = 0;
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

  // abgelaufene Zeitgeber zurücksetzen (überlaufsicher, siehe lampentestAktiv())
  if (lampentestBis && (int32_t)(lampentestBis - now) <= 0) {
    lampentestBis = 0;
    changed();
  }
  if (rueckstellLedBis && (int32_t)(rueckstellLedBis - now) <= 0) {
    rueckstellLedBis = 0;
    changed();
  }
  if (uePruefBis && (int32_t)(uePruefBis - now) <= 0) {
    uePruefBis = 0;
    if (feuer.empty()) ueAusgeloest = false;  // Prüfimpuls vorbei (bei Brand bleibt die ÜE ausgelöst)
    log("ÜE-Prüfimpuls beendet");
    changed();
  }
  if (ueVerzoegertBis && (int32_t)(ueVerzoegertBis - now) <= 0) {
    ueVerzoegertBis = 0;
    if (!feuer.empty() && !ueAb && !ueAusgeloest) {
      ueAusgeloest = true;
      log("Erkundungszeit abgelaufen - ÜE ausgelöst, Alarmierung der Feuerwehr");
      changed();
    }
  }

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

  if (aktSzenario >= 0 && !szenarioPause) {
    const Szenario& s = szenarien[aktSzenario];
    uint32_t el = (now - szenarioStart) / 1000;
    while (aktSzenario >= 0 && aktSchritt < s.schritte.size() && s.schritte[aktSchritt].t <= el) {
      fuehreAus(s.schritte[aktSchritt++]);
    }
    if (aktSzenario >= 0 && aktSchritt >= s.schritte.size()) {
      log("Szenario \"" + s.name + "\": alle Schritte ausgeführt");
      aktSzenario = -1;
      szenarioPause = false;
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
  logSeq++;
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

void Bmz::stateJson(JsonDocument& doc, uint32_t logAb) const {
  doc["rev"] = revision;
  doc["configRev"] = configRev;
  doc["zeit"] = zeitText(millis());
  doc["uhrGesetzt"] = uhrzeitGesetzt();
  doc["version"] = FATBOX_VERSION;
  doc["objekt"] = objekt;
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
  doc["ausbilderZeile"] = ausbilderZeile;
  doc["pinNoetig"] = webPin.length() > 0;
  doc["erkundungszeit"] = erkundungszeit;
  doc["erkundungsRest"] = erkundungsRestSek();

  JsonArray f = doc["feuer"].to<JsonArray>();
  for (auto& m : feuer) meldungJson(f, m);
  JsonArray s = doc["stoerungen"].to<JsonArray>();
  for (auto& m : stoerungen) meldungJson(s, m);
  JsonArray a = doc["abschaltungen"].to<JsonArray>();
  for (auto& m : abschaltungen) meldungJson(a, m);

  // Laufzeitzustand der Gruppen/Melder (die Stammdaten kommen aus /api/stamm)
  JsonArray ab = doc["ab"].to<JsonArray>();
  JsonArray st = doc["st"].to<JsonArray>();
  for (auto& g : gruppen) {
    if (g.abgeschaltet) ab.add(g.mg);
    if (g.stoerung) st.add(g.mg);
  }
  JsonArray ak = doc["aktiv"].to<JsonArray>();
  JsonArray bl = doc["bleibt"].to<JsonArray>();
  for (auto& x : aktiv) {
    String id = String(x.mg) + "/" + String(x.m);
    ak.add(id);
    if (x.bleibt) bl.add(id);
  }
  for (auto& x : wieder) {
    String id = String(x.mg) + "/" + String(x.m);
    ak.add(id);
    bl.add(id);
  }

  JsonObject sz = doc["szenario"].to<JsonObject>();
  sz["index"] = aktSzenario;
  sz["laufzeit"] = szenarioLaufzeit();
  sz["schritt"] = aktSchritt;
  sz["pause"] = szenarioPause;

  // Protokoll nur als Ergänzung zu dem, was die Seite schon hat
  if (logAb > logSeq) logAb = 0;  // Gerät wurde neu gestartet
  doc["logSeq"] = logSeq;
  JsonArray la = doc["log"].to<JsonArray>();
  uint32_t erster = logSeq - (uint32_t)logBuf.size() + 1;   // laufende Nummer von logBuf[0]
  for (size_t i = 0; i < logBuf.size(); i++) {
    if (erster + i <= logAb) continue;
    JsonObject o = la.add<JsonObject>();
    o["zeit"] = zeitText(logBuf[i].ms);
    o["s"] = logBuf[i].ms / 1000;
    o["text"] = logBuf[i].text;
  }
}

void Bmz::stammJson(JsonDocument& doc) const {
  doc["configRev"] = configRev;
  doc["objekt"] = objekt;
  doc["adresse"] = adresse;
  JsonArray ga = doc["gruppen"].to<JsonArray>();
  for (auto& g : gruppen) {
    JsonObject o = ga.add<JsonObject>();
    o["mg"] = g.mg;
    o["text"] = g.text;
    o["typ"] = typKurz(g.typ);
    o["lk"] = g.laufkarte;
    JsonArray ma = o["melder"].to<JsonArray>();
    for (auto& m : g.melder) {
      JsonObject mo = ma.add<JsonObject>();
      mo["nr"] = m.nr;
      mo["text"] = m.text;
    }
  }
  JsonArray sa = doc["szenarien"].to<JsonArray>();
  for (auto& sz : szenarien) {
    JsonObject o = sa.add<JsonObject>();
    o["name"] = sz.name;
    o["beschreibung"] = sz.beschreibung;
    o["dauer"] = sz.schritte.empty() ? 0 : sz.schritte.back().t;
    o["schritte"] = sz.schritte.size();
    JsonArray sta = o["liste"].to<JsonArray>();
    for (auto& st : sz.schritte) {
      JsonObject so = sta.add<JsonObject>();
      so["t"] = st.t;
      so["a"] = st.aktion;
      if (st.mg) so["mg"] = st.mg;
      if (st.m && (st.aktion == "alarm" || st.aktion == "loeschanlage" || st.aktion == "melder_aus"))
        so["m"] = st.m;
      if (!st.bleibt && (st.aktion == "alarm" || st.aktion == "loeschanlage")) so["b"] = 0;
      if (st.text.length()) so["txt"] = st.text;
    }
  }
}
