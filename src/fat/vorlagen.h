// FATbox – eingebaute Übungsobjekt-Vorlagen (PROGMEM)
#pragma once
#include <Arduino.h>

namespace Vorlagen {

static const char PFLEGEHEIM_JSON[] PROGMEM = R"json({
  "objekt": "Seniorenzentrum St. Elisabeth",
  "adresse": "Klosterweg 12, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true },
  "gruppen": [
    {"mg": 1, "text": "EG Empfang / Foyer", "typ": "RM", "lk": 1, "melder": ["Windfang Eingang", "Empfangstresen", "Wartebereich", "Verwaltung Büro"]},
    {"mg": 2, "text": "EG Küche / Speises.", "typ": "WM", "lk": 2, "melder": ["Ausgabetheke", "Spülküche", "Speisesaal Nord", "Kühlraum Vorraum"]},
    {"mg": 3, "text": "EG Wohnbereich 1", "typ": "RM", "lk": 3, "melder": ["Flur WB 1 West", "Zimmer 101", "Zimmer 102", "Zimmer 103", "Teeküche WB 1", "Stützpunkt WB 1"]},
    {"mg": 4, "text": "OG Wohnbereich 2", "typ": "RM", "lk": 4, "melder": ["Flur WB 2 Ost", "Zimmer 201", "Zimmer 202", "Zimmer 203", "Zimmer 204", "Aufenthaltsraum OG"]},
    {"mg": 5, "text": "OG Demenzstation", "typ": "RM", "lk": 5, "melder": ["Rundflur Demenz", "Zimmer 210", "Zimmer 211", "Therapieraum"]},
    {"mg": 6, "text": "UG Wäscherei / Lager", "typ": "RM", "lk": 6, "melder": ["Trocknerraum", "Mangel / Bügeln", "Wäschelager", "Pflegelager UG"]},
    {"mg": 7, "text": "UG Technikzentrale", "typ": "WM", "lk": 7, "melder": ["Heizzentrale", "NSHV Elektroraum", "Notstromaggregat", "Aufzugsmaschinenr."]},
    {"mg": 8, "text": "DG Lüftungszentrale", "typ": "RM", "lk": 8, "melder": ["Lüftungsgerät Ost", "Lüftungsgerät West", "Abluftkanal Küche"]},
    {"mg": 21, "text": "HFM EG Flure", "typ": "HFM", "lk": 21, "melder": ["HFM Haupteingang", "HFM Ausgang Garten", "HFM Treppenraum A"]},
    {"mg": 22, "text": "HFM OG Stationen", "typ": "HFM", "lk": 22, "melder": ["HFM Stützpunkt OG", "HFM Treppenraum B", "HFM Balkon West"]}
  ],
  "szenarien": [
    { "name": "Teeküche Toast (Täuschung)",
      "beschreibung": "Angebrannter Toast in Teeküche Wohnbereich 1 (Fehlalarm). Nach Erkundung rückstellbar.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 3, "m": 5, "bleibt": false}
      ] },
    { "name": "Zimmerbrand OG mit Flurverrauchung",
      "beschreibung": "Brand in Zimmer 201 im OG, Ausbreitung in den Flur WB 2, Pflegekraft drückt HFM am Stützpunkt.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 4, "m": 2},
        {"t": 45, "aktion": "alarm", "mg": 4, "m": 1},
        {"t": 75, "aktion": "alarm", "mg": 22, "m": 1}
      ] },
    { "name": "Trocknerbrand Wäscherei (voreilige Rückst.)",
      "beschreibung": "Schwelbrand im Trocknerraum UG. Betreiber stellt nach 35 s vorzeitig zurück (erneute Auslösung!), nach 2:30 min belüftet.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 6, "m": 1},
        {"t": 35, "aktion": "rueckstellen"},
        {"t": 60, "aktion": "alarm", "mg": 6, "m": 3},
        {"t": 150, "aktion": "melder_aus", "mg": 6}
      ] },
    { "name": "Nachtschicht mit Netzausfall",
      "beschreibung": "Netzausfall Notstrom und danach Brandmeldung auf der Demenzstation OG.",
      "schritte": [
        {"t": 0, "aktion": "systemstoerung", "text": "Netzausfall Notstrom"},
        {"t": 20, "aktion": "alarm", "mg": 5, "m": 2},
        {"t": 100, "aktion": "melder_aus", "mg": 5, "m": 2},
        {"t": 110, "aktion": "systemstoerung_aus", "text": "Netzausfall Notstrom"}
      ] },
    { "name": "Wartung Lüftung (ÜE ab aktiv)",
      "beschreibung": "ÜE ab und DG Lüftungszentrale abgeschaltet – Wärmemelder Spülküche löst ohne Leitstellen-Alarmierung aus.",
      "schritte": [
        {"t": 0, "aktion": "ue_ab"},
        {"t": 0, "aktion": "abschalten", "mg": 8},
        {"t": 15, "aktion": "alarm", "mg": 2, "m": 2}
      ] }
  ]
})json";

static const char LOGISTIK_JSON[] PROGMEM = R"json({
  "objekt": "Rhein-Neckar Logistik GmbH",
  "adresse": "Industriestr. 24, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true },
  "gruppen": [
    {"mg": 10, "text": "Halle 1 Kommission.", "typ": "RM", "lk": 10, "melder": ["Packtische Nord", "Packtische Süd", "Förderband Antrieb", "Kartonagenlager"]},
    {"mg": 11, "text": "Halle 1 Laderampen", "typ": "WM", "lk": 11, "melder": ["Tor 1-2 Wareneing.", "Tor 3-4 Warenausg.", "Tor 5-6 Tiefkühl", "Überladebrücke 4"]},
    {"mg": 12, "text": "Halle 2 Hochregal", "typ": "RM", "lk": 12, "melder": ["Gasse A Regal 1-10", "Gasse B Regal 1-10", "Gasse C Regal 1-10", "Querförderer Ost"]},
    {"mg": 13, "text": "Sprinkler Halle 2", "typ": "LA", "lk": 13, "melder": ["Alarmventil Gr. A", "Alarmventil Gr. B", "Strömungswächter O"]},
    {"mg": 14, "text": "Stapler-Ladestation", "typ": "WM", "lk": 14, "melder": ["Ladeplatz Stapler 1", "Ladeplatz Stapler 2", "Li-Ion Ladeschrank", "Trafo Ladegeräte"]},
    {"mg": 15, "text": "Gefahrstofflager", "typ": "FM", "lk": 15, "melder": ["Aerosole Käfig", "Lösemittel Wanne", "Abfüllplatz"]},
    {"mg": 16, "text": "Serverraum Gaslösch.", "typ": "LA", "lk": 16, "melder": ["Vorwarnung Rack A", "Flutung Argon/N2"]},
    {"mg": 17, "text": "Verwaltung / Dispo", "typ": "RM", "lk": 17, "melder": ["Großraumbüro Dispo", "Fahrer-Anmeldung", "Sozialraum / Küche", "Archiv"]},
    {"mg": 31, "text": "HFM Hallentore", "typ": "HFM", "lk": 31, "melder": ["HFM Pforte / Waage", "HFM Tor 1 Nord", "HFM Tor 6 Süd", "HFM Staplerhalle"]}
  ],
  "szenarien": [
    { "name": "Staplerbrand mit Sprinklerauslösung",
      "beschreibung": "Thermal-Runaway im Li-Ion-Ladeschrank, Rauch breitet sich ins Hochregal aus, Sprinkler Gr. A löst aus.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 14, "m": 3},
        {"t": 40, "aktion": "alarm", "mg": 12, "m": 1},
        {"t": 80, "aktion": "loeschanlage", "mg": 13, "m": 1}
      ] },
    { "name": "LKW-Abgase Laderampe (Täuschung)",
      "beschreibung": "Wärmestau / Abgase am Tor 3-4 Warenausgang. Nach Erkundung rückstellbar.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 11, "m": 2, "bleibt": false}
      ] },
    { "name": "Gaslöschanlage Serverraum",
      "beschreibung": "Brand in der Dispo, kurz darauf Auslösung der Argon/N2-Löschanlage im Serverraum mit Klima-Störung.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 17, "m": 1},
        {"t": 25, "aktion": "loeschanlage", "mg": 16, "m": 2},
        {"t": 30, "aktion": "systemstoerung", "text": "Störung Klima EDV"}
      ] },
    { "name": "Gefahrstofflager Flammenmelder",
      "beschreibung": "Flammenmelder an der Lösemittel-Wanne schlägt an, Mitarbeiter drückt HFM in der Staplerhalle.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 15, "m": 2},
        {"t": 20, "aktion": "alarm", "mg": 31, "m": 4}
      ] },
    { "name": "Abgeschaltete Gruppe & Folgebrand",
      "beschreibung": "MG 10 abgeschaltet, Störung in MG 12. Auslösung in MG 10 wird ignoriert, Wärmemelder Ladestation löst aus.",
      "schritte": [
        {"t": 0, "aktion": "abschalten", "mg": 10},
        {"t": 5, "aktion": "stoerung", "mg": 12},
        {"t": 20, "aktion": "alarm", "mg": 10, "m": 3},
        {"t": 35, "aktion": "alarm", "mg": 14, "m": 1}
      ] }
  ]
})json";

static const char HOTEL_JSON[] PROGMEM = R"json({
  "objekt": "Parkhotel Kurpfalz",
  "adresse": "Schlossplatz 4, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true },
  "gruppen": [
    {"mg": 1, "text": "EG Lobby / Rezeption", "typ": "RM", "lk": 1, "melder": ["Rezeption", "Gepäckraum", "Hotelbar", "Foyer Aufzüge"]},
    {"mg": 2, "text": "EG Großküche", "typ": "WM", "lk": 2, "melder": ["Kombidämpfer", "Fritteusen / Herd", "Spülstraße", "Kühlhaus Vorraum"]},
    {"mg": 3, "text": "EG Festsaal", "typ": "RM", "lk": 3, "melder": ["Saal Parkett Nord", "Saal Parkett Süd", "Bühne / Technik", "Foyer Festsaal"]},
    {"mg": 4, "text": "1.OG Gästezimmer", "typ": "RM", "lk": 4, "melder": ["Flur 1.OG West", "Zimmer 101", "Zimmer 104", "Zimmer 108", "Wäschekammer 1.OG"]},
    {"mg": 5, "text": "2.OG Gästezimmer", "typ": "RM", "lk": 5, "melder": ["Flur 2.OG West", "Zimmer 202", "Zimmer 205", "Suite 210", "Wäschekammer 2.OG"]},
    {"mg": 6, "text": "DG Wellness / Sauna", "typ": "WM", "lk": 6, "melder": ["Finnische Sauna", "Ruheraum Panorama", "Technik Saunaofen", "Dampfbad Vorraum"]},
    {"mg": 7, "text": "UG Tiefgarage", "typ": "WM", "lk": 7, "melder": ["Stellplätze 1-15", "Stellplätze 16-30", "E-Ladeplätze Wallb.", "Einfahrtsrampe"]},
    {"mg": 8, "text": "UG Sprinkler TG", "typ": "LA", "lk": 8, "melder": ["Nassalarmventil TG", "Strömungswächter TG"]},
    {"mg": 20, "text": "HFM Treppenräume", "typ": "HFM", "lk": 20, "melder": ["HFM Rezeption", "HFM TR Nord EG", "HFM TR Süd 1.OG", "HFM Tiefgarage Ausg"]}
  ],
  "szenarien": [
    { "name": "Nebelmaschine Festsaal (Lüften nach 45 s)",
      "beschreibung": "Show-Nebel löst RM Bühne aus. Rückstellung erst nach Belüftung (45 s) dauerhaft möglich.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 3, "m": 3, "bleibt": true},
        {"t": 45, "aktion": "melder_aus", "mg": 3, "m": 3}
      ] },
    { "name": "PKW-Brand E-Ladeplatz Tiefgarage",
      "beschreibung": "Wärmemelder über Wallboxen in der Tiefgarage, gefolgt von Sprinkleranlage und HFM am Ausgang.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 7, "m": 3},
        {"t": 40, "aktion": "loeschanlage", "mg": 8, "m": 1},
        {"t": 60, "aktion": "alarm", "mg": 20, "m": 4}
      ] },
    { "name": "Fettbrand Großküche",
      "beschreibung": "Wärmemelder Fritteusen/Herd, Verrauchung zieht ins Foyer Festsaal.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 2, "m": 2},
        {"t": 40, "aktion": "alarm", "mg": 3, "m": 4}
      ] },
    { "name": "Saunabrand Dachgeschoss",
      "beschreibung": "Brand in der finnischen Sauna DG, Ausbreitung auf Ruheraum und darunter liegenden Flur 2.OG.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 6, "m": 1},
        {"t": 45, "aktion": "alarm", "mg": 6, "m": 2},
        {"t": 80, "aktion": "alarm", "mg": 5, "m": 1}
      ] },
    { "name": "Zigarettenrauch Zimmer 104 (Täuschung)",
      "beschreibung": "Einzelner Rauchmelder in Zimmer 104, direkt rückstellbar nach Erkundung.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 4, "m": 3, "bleibt": false}
      ] }
  ]
})json";

struct Vorlage {
  const char* id;
  const char* name;
  const char* kurz;
  const char* json;  // nullptr -> Bmz::defaultConfig()
};

static const Vorlage LISTE[] = {
    {"schule",     "Schule am Lindenhof",           "Standard · 50 MG · 12 Szenarien",      nullptr},
    {"pflegeheim", "Seniorenzentrum St. Elisabeth", "Pflegeheim · 10 MG · 5 Szenarien",     PFLEGEHEIM_JSON},
    {"logistik",   "Rhein-Neckar Logistik GmbH",    "Logistik & LA · 9 MG · 5 Szenarien",   LOGISTIK_JSON},
    {"hotel",      "Parkhotel Kurpfalz",            "Hotel & TG · 9 MG · 5 Szenarien",      HOTEL_JSON},
};

}  // namespace Vorlagen
