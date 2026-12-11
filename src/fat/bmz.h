// FATbox – simulierte Brandmelderzentrale (BMZ)
//
// Läuft auf dem FAT-CYD. Hält den gesamten Anlagenzustand: Meldergruppen,
// Brand-/Störungs-/Abschaltmeldungen, Zustände des Feuerwehr-Bedienfelds,
// Übungsszenarien und das Ereignisprotokoll für die Nachbesprechung.
#pragma once

#include <ArduinoJson.h>

#include <vector>

#include "fatbox.h"

enum class MelderTyp : uint8_t { RM, WM, FM, HFM, LA, SONST };

const char* typKurz(MelderTyp t);   // "RM"
const char* typLang(MelderTyp t);   // "Rauchmelder (automatisch)"

struct Melder {
  uint8_t nr;
  String  text;
};

struct Gruppe {
  uint16_t mg = 0;
  String   text;
  MelderTyp typ = MelderTyp::RM;
  uint16_t laufkarte = 0;
  std::vector<Melder> melder;
  // Laufzeitzustand
  bool abgeschaltet = false;
  bool stoerung = false;
};

enum class Art : uint8_t { FEUER = 0, STOERUNG = 1, ABSCHALTUNG = 2 };

struct Meldung {
  Art       art;
  uint16_t  mg;          // 0 = Systemmeldung
  uint8_t   melder;      // 0 = ganze Gruppe
  MelderTyp typ;
  String    text1;       // Gruppentext bzw. Systemmeldung
  String    text2;       // Meldertext
  uint16_t  laufkarte;
  uint32_t  ms;          // Zeitpunkt (millis)
};

struct Schritt {
  uint32_t t = 0;        // Sekunden nach Szenariostart
  String   aktion;       // alarm | stoerung | stoerung_aus | abschalten | einschalten |
                         // systemstoerung | systemstoerung_aus | rueckstellen |
                         // melder_aus | ue_ab | akustik_ab | bfs_ab
  uint16_t mg = 0;
  uint8_t  m = 0;
  bool     bleibt = true;
  String   text;
};

struct Szenario {
  String name;
  String beschreibung;
  std::vector<Schritt> schritte;
};

struct LogEintrag {
  uint32_t ms;
  String   text;
};

class Bmz {
 public:
  // ---- Konfiguration ----
  String objekt, adresse, wlanSsid, wlanPass;
  bool   schluesselNoetig = true;
  uint8_t lautstaerke = 60;
  uint16_t erkundungszeit = 0;  // Sekunden (0 = Nachtbetrieb/sofort, 1..600 = Tagbetrieb)
  std::vector<Gruppe>   gruppen;
  std::vector<Szenario> szenarien;

  // ---- Zustand FBF / Zentrale ----
  bool ueAb = false;
  bool ueAusgeloest = false;
  bool akustikAb = false;
  bool bfsAb = false;
  bool loeschanlage = false;
  bool summerAb = false;       // FAT-Summer quittiert
  bool summerStumm = false;    // Ausbilder: FAT-Ton aus
  bool hupenStumm = false;     // Ausbilder: Hupen-Ton am FBF aus
  bool fbfAufgeschlossen = false;
  bool hupeFolge = false;      // Folgemeldung hat die Hupen trotz "Akustische Signale ab" neu ausgelöst
  bool fatMelderText = true;   // FAT-LCD zeigt Meldertext (sonst Gruppentext)
  bool ausbilderZeile = true;  // FAT zeigt WLAN/Funk-Zeile für den Ausbilder
  String webPin;               // leer = kein PIN für die Web-Oberfläche
  uint32_t lampentestBis = 0;      // 0 = kein Test; wird in update() beim Ablauf zurückgesetzt
  uint32_t uePruefBis = 0;         // 0 = kein Prüfimpuls; ÜE prüfen löst nur kurz aus
  uint32_t ueVerzoegertBis = 0;    // 0 = aus; Zeitpunkt für verzögerte ÜE-Auslösung im Tagbetrieb
  uint32_t rueckstellLedBis = 0;   // Nachleuchten der FBF-LED nach Rückstellung an der BMZ
  uint32_t fbfLastSeen = 0;

  std::vector<Meldung> feuer, stoerungen, abschaltungen;

  // Melder, die noch "Rauch sehen" (bleibt = nicht rückstellbar)
  struct Aktiv {
    uint16_t mg;
    uint8_t  m;
    bool     bleibt;
  };
  std::vector<Aktiv> aktiv;

  uint32_t configRev = 1;      // erhöht sich bei jeder neuen Konfiguration (Stammdaten im Web neu laden)
  uint32_t revision = 1;       // wird bei jeder Zustandsänderung erhöht

  // ---- Lebenszyklus ----
  void begin();
  void update();               // in loop(): Szenarien, verzögerte Wiederauslösung

  // ---- Konfiguration & Profile ----
  bool   applyConfig(const String& json, String& fehler);
  bool   saveConfig(const String& json, String& fehler);
  void   restoreDefaultConfig();
  bool   ladeVorlage(const String& id, String& fehler);
  bool   saveProfile(const String& name, String& fehler);
  bool   loadProfile(const String& id, String& fehler);
  bool   deleteProfile(const String& id, String& fehler);
  void   profilesJson(JsonDocument& doc) const;
  String configJson() const { return configText; }
  static const char* defaultConfig();

  // ---- Bedienung / Ereignisse ----
  void alarm(uint16_t mg, uint8_t m, bool bleibt, const char* quelle);
  void setAbgeschaltet(uint16_t mg, bool an, const char* quelle);
  void setStoerung(uint16_t mg, bool an, const char* quelle);
  void setSystemStoerung(const String& text, bool an, const char* quelle);
  void fbfBefehl(Proto::Cmd cmd, const char* quelle);
  void rueckstellen(const char* quelle);
  void melderBeruhigt(uint16_t mg, uint8_t m);   // m = 0: ganze Gruppe
  void kaltstart();
  void summerQuittieren(const char* quelle);
  void lampentest();
  void setErkundungszeit(uint16_t sek, const char* quelle = nullptr);
  void ueSofortAusloesen(const char* quelle);

  // ---- Szenarien ----
  void startSzenario(int index);
  void stopSzenario();
  void pauseSzenario(bool pause);
  void naechsterSzenarioSchritt();
  int  szenarioIndex() const { return aktSzenario; }
  bool szenarioPausiert() const { return aktSzenario >= 0 && szenarioPause; }
  uint32_t szenarioLaufzeit() const;
  size_t szenarioSchritt() const { return aktSchritt; }

  // ---- Abfragen ----
  Gruppe*  gruppe(uint16_t mg);
  String   melderText(const Gruppe& g, uint8_t m) const;
  bool     melderAktiv(uint16_t mg, uint8_t m) const;
  bool     hupenAktiv() const { return !feuer.empty() && (!akustikAb || hupeFolge); }
  uint16_t erkundungsRestSek() const;
  // Überlaufsicher: lampentestBis wird in update() auf 0 gesetzt, sobald der Test endet
  bool     rueckstellLedAktiv() const;
  bool     lampentestAktiv() const { return lampentestBis && (int32_t)(lampentestBis - millis()) > 0; }
  bool     fbfVerbunden() const { return fbfLastSeen && millis() - fbfLastSeen < 4000; }
  uint16_t ledBits() const;
  std::vector<Meldung>& liste(Art a);

  // ---- Zeit ----
  static void   setzeUhrzeit(uint32_t epoch);
  static bool   uhrzeitGesetzt();
  static String zeitText(uint32_t ms, bool sekunden = true);

  // ---- Protokoll ----
  void log(const String& text);
  const std::vector<LogEintrag>& protokoll() const { return logBuf; }

  void stateJson(JsonDocument& doc, uint32_t logAb = 0) const;   // kompakter Live-Zustand
  void stammJson(JsonDocument& doc) const;                       // Gruppen + Szenarien
  uint32_t logZaehler() const { return logSeq; }

 private:
  String configText;
  std::vector<LogEintrag> logBuf;
  uint32_t logSeq = 0;           // laufende Nummer des letzten Protokolleintrags
  int     aktSzenario = -1;
  uint32_t szenarioStart = 0;
  size_t  aktSchritt = 0;
  bool    szenarioPause = false;
  uint32_t szenarioPauseSeit = 0;
  struct Wiederausloesung {
    uint16_t mg;
    uint8_t  m;
    uint32_t faellig;
  };
  std::vector<Wiederausloesung> wieder;

  void changed() { revision++; }
  void fuehreAus(const Schritt& s);
  Meldung neueMeldung(Art a, const Gruppe* g, uint8_t m);
};

extern Bmz bmz;
