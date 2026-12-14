// FATbox – eingebaute Übungsobjekt-Vorlagen (PROGMEM)
#pragma once
#include <Arduino.h>

namespace Vorlagen {

static const char PFLEGEHEIM_JSON[] PROGMEM = R"json({
  "objekt": "Seniorenzentrum St. Elisabeth",
  "adresse": "Klosterweg 12, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true, "erkundungszeit": 0 },
  "gruppen": [
    {"mg": 1, "text": "EG Foyer / Empfang", "typ": "RM", "lk": 1, "melder": ["Windfang Eingang", "Empfangstresen", "Wartebereich", "Garderobe Besucher", "Foyer Sitzgruppe"]},
    {"mg": 2, "text": "EG Verwaltung", "typ": "RM", "lk": 2, "melder": ["Heimleitung", "Pflegedienstleitung", "Büro Verwaltung", "Besprechungsraum", "Kopierraum"]},
    {"mg": 3, "text": "EG Küche", "typ": "WM", "lk": 3, "melder": ["Kochbereich Herde", "Kombidämpfer", "Spülküche", "Kühlraum Vorraum", "Lager Trockenware"]},
    {"mg": 4, "text": "EG Speisesaal/Café", "typ": "RM", "lk": 4, "melder": ["Speisesaal Nord", "Speisesaal Süd", "Ausgabetheke", "Cafeteria Theke"]},
    {"mg": 5, "text": "EG Andachtsraum", "typ": "RM", "lk": 5, "melder": ["Andachtsraum", "Sakristei / Lager", "Abschiedsraum"]},
    {"mg": 6, "text": "EG Therapie/Friseur", "typ": "RM", "lk": 6, "melder": ["Physiotherapie", "Friseursalon", "Fußpflege", "Arztzimmer"]},
    {"mg": 7, "text": "EG Wohnbereich 1", "typ": "RM", "lk": 7, "melder": ["Flur WB 1 West", "Flur WB 1 Ost", "Zimmer 101", "Zimmer 102", "Zimmer 103", "Zimmer 104", "Zimmer 105", "Zimmer 106", "Teeküche WB 1", "Stützpunkt WB 1", "Pflegebad WB 1"]},
    {"mg": 8, "text": "EG WB 1 Zwischend.", "typ": "RM", "lk": 8, "melder": ["ZD Flur WB 1 West", "ZD Flur WB 1 Ost"]},
    {"mg": 9, "text": "1.OG Wohnbereich 2", "typ": "RM", "lk": 9, "melder": ["Flur WB 2 West", "Flur WB 2 Ost", "Zimmer 201", "Zimmer 202", "Zimmer 203", "Zimmer 204", "Zimmer 205", "Zimmer 206", "Teeküche WB 2", "Stützpunkt WB 2", "Pflegebad WB 2", "Aufenthaltsraum WB2"]},
    {"mg": 10, "text": "1.OG WB 2 Zwischend.", "typ": "RM", "lk": 10, "melder": ["ZD Flur WB 2 West", "ZD Flur WB 2 Ost"]},
    {"mg": 11, "text": "1.OG Demenzstation", "typ": "RM", "lk": 11, "melder": ["Rundflur Nord", "Rundflur Süd", "Zimmer 210", "Zimmer 211", "Zimmer 212", "Zimmer 213", "Wohnküche Demenz", "Therapieraum", "Snoezelenraum"]},
    {"mg": 12, "text": "2.OG Wohnbereich 3", "typ": "RM", "lk": 12, "melder": ["Flur WB 3 West", "Flur WB 3 Ost", "Zimmer 301", "Zimmer 302", "Zimmer 303", "Zimmer 304", "Zimmer 305", "Zimmer 306", "Teeküche WB 3", "Stützpunkt WB 3", "Pflegebad WB 3"]},
    {"mg": 13, "text": "2.OG WB 3 Zwischend.", "typ": "RM", "lk": 13, "melder": ["ZD Flur WB 3 West", "ZD Flur WB 3 Ost"]},
    {"mg": 14, "text": "Treppenräume A/B", "typ": "RM", "lk": 14, "melder": ["TR A EG", "TR A 1.OG", "TR A 2.OG", "TR B EG", "TR B 1.OG", "TR B 2.OG"]},
    {"mg": 15, "text": "UG Wäscherei", "typ": "RM", "lk": 15, "melder": ["Trocknerraum", "Waschmaschinen", "Mangel / Bügeln", "Wäschelager sauber", "Schmutzwäsche"]},
    {"mg": 16, "text": "UG Lager / Archiv", "typ": "RM", "lk": 16, "melder": ["Pflegelager UG", "Möbellager", "Archiv Akten", "Hausmeisterwerkst."]},
    {"mg": 17, "text": "UG Technikzentrale", "typ": "WM", "lk": 17, "melder": ["Heizzentrale", "NSHV Elektroraum", "Notstromaggregat", "Hausanschlussraum"]},
    {"mg": 18, "text": "Aufzüge Schacht", "typ": "RM", "lk": 18, "melder": ["Schachtkopf Aufz. 1", "Schachtkopf Aufz. 2", "Steuerschrank Aufz."]},
    {"mg": 19, "text": "DG Lüftungszentrale", "typ": "RM", "lk": 19, "melder": ["Lüftungsgerät Ost", "Lüftungsgerät West", "Kältemaschine"]},
    {"mg": 20, "text": "Lüftungskanäle", "typ": "RM", "lk": 20, "melder": ["Kanal Zuluft Ost", "Kanal Zuluft West", "Kanal Abluft Küche"]},
    {"mg": 31, "text": "HFM EG", "typ": "HFM", "lk": 31, "melder": ["HFM Haupteingang", "HFM Ausgang Garten", "HFM Küche", "HFM Stützpunkt WB 1", "HFM TR A EG", "HFM TR B EG"]},
    {"mg": 32, "text": "HFM 1.OG", "typ": "HFM", "lk": 32, "melder": ["HFM Stützpunkt WB 2", "HFM Demenzstation", "HFM TR A 1.OG", "HFM TR B 1.OG"]},
    {"mg": 33, "text": "HFM 2.OG", "typ": "HFM", "lk": 33, "melder": ["HFM Stützpunkt WB 3", "HFM TR A 2.OG", "HFM TR B 2.OG"]},
    {"mg": 34, "text": "HFM UG", "typ": "HFM", "lk": 34, "melder": ["HFM Wäscherei", "HFM Technikzentrale", "HFM TR A UG"]}
  ],
  "szenarien": [
    { "name": "Teeküche Toast (Täuschung)",
      "beschreibung": "Angebrannter Toast in der Teeküche Wohnbereich 1 (Fehlalarm). Nach Erkundung rückstellbar.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 7, "m": 9, "bleibt": false}
      ] },
    { "name": "Zimmerbrand 1.OG mit Flurverrauchung",
      "beschreibung": "Brand in Zimmer 203, Rauch zieht in den Flur WB 2 und in die Zwischendecke. Pflegekraft drückt den HFM am Stützpunkt.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 9, "m": 5},
        {"t": 45, "aktion": "alarm", "mg": 9, "m": 1},
        {"t": 75, "aktion": "alarm", "mg": 32, "m": 1},
        {"t": 110, "aktion": "alarm", "mg": 10, "m": 1}
      ] },
    { "name": "Trocknerbrand Wäscherei (voreilige Rückst.)",
      "beschreibung": "Schwelbrand im Trocknerraum UG. Betreiber stellt nach 35 s vorzeitig zurück (erneute Auslösung!), nach 2:30 min belüftet.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 15, "m": 1},
        {"t": 35, "aktion": "rueckstellen"},
        {"t": 60, "aktion": "alarm", "mg": 15, "m": 3},
        {"t": 150, "aktion": "melder_aus", "mg": 15}
      ] },
    { "name": "Nachtschicht mit Netzausfall",
      "beschreibung": "Netzausfall, Anlage läuft auf Akku. Danach Brandmeldung im Snoezelenraum der Demenzstation.",
      "schritte": [
        {"t": 0, "aktion": "systemstoerung", "text": "Netzausfall"},
        {"t": 20, "aktion": "alarm", "mg": 11, "m": 9},
        {"t": 100, "aktion": "melder_aus", "mg": 11, "m": 9},
        {"t": 110, "aktion": "systemstoerung_aus", "text": "Netzausfall"}
      ] },
    { "name": "Wartung Lüftung (ÜE ab aktiv)",
      "beschreibung": "ÜE ab, Lüftungszentrale und Kanalmelder für die Wartung abgeschaltet. Wärmemelder Spülküche löst ohne Leitstellen-Alarmierung aus.",
      "schritte": [
        {"t": 0, "aktion": "ue_ab"},
        {"t": 0, "aktion": "abschalten", "mg": 19},
        {"t": 0, "aktion": "abschalten", "mg": 20},
        {"t": 15, "aktion": "alarm", "mg": 3, "m": 3}
      ] },
    { "name": "Bewohner raucht im Zimmer (Lüften 60 s)",
      "beschreibung": "Rauchmelder Zimmer 305, der Bewohner raucht heimlich. Der Melder bleibt 60 s ausgelöst, erst nach dem Lüften rückstellbar.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 12, "m": 7},
        {"t": 60, "aktion": "melder_aus", "mg": 12, "m": 7}
      ] },
    { "name": "HFM Demenzstation gedrückt (Täuschung)",
      "beschreibung": "Eine demente Bewohnerin schlägt die Scheibe des HFM ein. Kein Brand, aber der HFM bleibt bis zum Tausch der Scheibe (90 s) ausgelöst.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 32, "m": 2},
        {"t": 90, "aktion": "melder_aus", "mg": 32, "m": 2}
      ] },
    { "name": "Wäschewagen brennt im Pflegebad",
      "beschreibung": "Brand eines Wäschewagens im Pflegebad WB 1, Rauch im Flur Ost. Pflegekraft löst den HFM am Treppenraum A aus.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 7, "m": 11},
        {"t": 40, "aktion": "alarm", "mg": 7, "m": 2},
        {"t": 80, "aktion": "alarm", "mg": 31, "m": 5}
      ] },
    { "name": "Kabelbrand Aufzugsschacht",
      "beschreibung": "Störung Aufzug 2, kurz darauf Rauch im Schachtkopf. Rauch zieht in den Treppenraum B im 2.OG.",
      "schritte": [
        {"t": 0, "aktion": "systemstoerung", "text": "Störung Aufzug 2"},
        {"t": 25, "aktion": "alarm", "mg": 18, "m": 2},
        {"t": 70, "aktion": "alarm", "mg": 14, "m": 6}
      ] },
    { "name": "Brand in der Zwischendecke WB 3",
      "beschreibung": "Kabelbrand in der Zwischendecke Flur WB 3 West (Parallelanzeige beachten), später Rauch im Flur und HFM am Stützpunkt.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 13, "m": 1},
        {"t": 50, "aktion": "alarm", "mg": 12, "m": 1},
        {"t": 80, "aktion": "alarm", "mg": 33, "m": 1}
      ] },
    { "name": "Brandstiftung: zwei Brandstellen",
      "beschreibung": "Nachts brennt es fast gleichzeitig im Möbellager UG und im Speisesaal EG. Zwei getrennte Einsatzabschnitte.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 16, "m": 2},
        {"t": 30, "aktion": "alarm", "mg": 4, "m": 2},
        {"t": 60, "aktion": "alarm", "mg": 34, "m": 3},
        {"t": 90, "aktion": "alarm", "mg": 4, "m": 1}
      ] }
  ]
})json";

static const char LOGISTIK_JSON[] PROGMEM = R"json({
  "objekt": "Rhein-Neckar Logistik GmbH",
  "adresse": "Industriestr. 24, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true, "erkundungszeit": 180 },
  "gruppen": [
    {"mg": 1, "text": "Verwaltung EG", "typ": "RM", "lk": 1, "melder": ["Empfang / Pforte", "Fahrer-Anmeldung", "Großraumbüro Dispo", "Sozialraum / Küche", "Besprechung EG"]},
    {"mg": 2, "text": "Verwaltung 1.OG", "typ": "RM", "lk": 2, "melder": ["Büro Geschäftsl.", "Großraumbüro Eink.", "Buchhaltung", "Archiv", "Teeküche 1.OG"]},
    {"mg": 3, "text": "Serverraum", "typ": "RM", "lk": 3, "melder": ["Raum Rack A/B", "Raum Rack C/D", "USV-Raum"]},
    {"mg": 4, "text": "Serverraum Doppelb.", "typ": "RM", "lk": 4, "melder": ["DB Rack A/B", "DB Rack C/D"]},
    {"mg": 5, "text": "Gaslöschanl. Server", "typ": "LA", "lk": 5, "melder": ["Vorwarnung", "Flutung Argon"]},
    {"mg": 6, "text": "Kantine", "typ": "WM", "lk": 6, "melder": ["Küche Herd/Fritteuse", "Spülküche", "Speiseraum", "Getränkelager"]},
    {"mg": 10, "text": "Halle 1 Kommission.", "typ": "RM", "lk": 10, "melder": ["Packtische Nord", "Packtische Süd", "Förderband Antrieb", "Kartonagenlager", "Retourenbereich"]},
    {"mg": 11, "text": "Halle 1 Laderampen", "typ": "WM", "lk": 11, "melder": ["Tor 1-2 Wareneing.", "Tor 3-4 Warenausg.", "Tor 5-6 Tiefkühl", "Überladebrücke 4", "Leergutlager"]},
    {"mg": 12, "text": "Halle 2 Hochregal A", "typ": "RM", "lk": 12, "melder": ["Gasse A Regal 1-10", "Gasse A Regal 11-20", "Gasse A Regal 21-30"]},
    {"mg": 13, "text": "Halle 2 Hochregal B", "typ": "RM", "lk": 13, "melder": ["Gasse B Regal 1-10", "Gasse B Regal 11-20", "Gasse B Regal 21-30"]},
    {"mg": 14, "text": "Halle 2 Hochregal C", "typ": "RM", "lk": 14, "melder": ["Gasse C Regal 1-10", "Gasse C Regal 11-20", "Gasse C Regal 21-30"]},
    {"mg": 15, "text": "Halle 2 Dach LiSchr.", "typ": "RM", "lk": 15, "melder": ["Lichtschranke Nord", "Lichtschranke Mitte", "Lichtschranke Süd"]},
    {"mg": 16, "text": "Halle 2 Querförderer", "typ": "RM", "lk": 16, "melder": ["Querförderer Ost", "Querförderer West", "Regalbedienger. 1", "Regalbedienger. 2"]},
    {"mg": 17, "text": "Tiefkühllager -24°C", "typ": "RM", "lk": 17, "melder": ["Ansaugsystem TK 1", "Ansaugsystem TK 2", "Schleuse TK"]},
    {"mg": 18, "text": "Stapler-Ladestation", "typ": "WM", "lk": 18, "melder": ["Ladeplatz Stapler 1", "Ladeplatz Stapler 2", "Li-Ion Ladeschrank", "Trafo Ladegeräte"]},
    {"mg": 19, "text": "Gefahrstofflager", "typ": "FM", "lk": 19, "melder": ["Aerosole Käfig", "Lösemittel Wanne", "Abfüllplatz"]},
    {"mg": 20, "text": "Werkstatt", "typ": "WM", "lk": 20, "melder": ["Kfz-Werkstatt", "Schweißplatz", "Reifenlager", "Ölraum"]},
    {"mg": 21, "text": "Trafostation", "typ": "RM", "lk": 21, "melder": ["Trafo 1", "Trafo 2", "Mittelspannung", "NSHV"]},
    {"mg": 22, "text": "Sprinklerzentrale", "typ": "SO", "lk": 22, "melder": ["Störung Pumpe", "Wassermangel Tank"]},
    {"mg": 25, "text": "Sprinkler Gr. A", "typ": "LA", "lk": 25, "melder": ["Alarmventil Gr. A", "Strömungsw. Gr. A"]},
    {"mg": 26, "text": "Sprinkler Gr. B", "typ": "LA", "lk": 26, "melder": ["Alarmventil Gr. B", "Strömungsw. Gr. B"]},
    {"mg": 27, "text": "Sprinkler Gr. C", "typ": "LA", "lk": 27, "melder": ["Alarmventil Gr. C", "Strömungsw. Gr. C"]},
    {"mg": 31, "text": "HFM Hallen", "typ": "HFM", "lk": 31, "melder": ["HFM Pforte / Waage", "HFM Tor 1 Nord", "HFM Tor 6 Süd", "HFM Staplerhalle", "HFM Hochregal Nord", "HFM Hochregal Süd"]},
    {"mg": 32, "text": "HFM Verwaltung", "typ": "HFM", "lk": 32, "melder": ["HFM Eingang Verw.", "HFM Treppe EG", "HFM Treppe 1.OG", "HFM Kantine"]},
    {"mg": 33, "text": "HFM Technik", "typ": "HFM", "lk": 33, "melder": ["HFM Werkstatt", "HFM Gefahrstofflag.", "HFM Trafostation"]}
  ],
  "szenarien": [
    { "name": "Staplerbrand mit Sprinklerauslösung",
      "beschreibung": "Thermal-Runaway im Li-Ion-Ladeschrank, Rauch breitet sich ins Hochregal aus, Sprinkler Gr. A löst aus.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 18, "m": 3},
        {"t": 40, "aktion": "alarm", "mg": 12, "m": 1},
        {"t": 80, "aktion": "loeschanlage", "mg": 25, "m": 1}
      ] },
    { "name": "LKW-Abgase Laderampe (Täuschung)",
      "beschreibung": "Wärmestau / Abgase am Tor 3-4 Warenausgang. Nach Erkundung rückstellbar.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 11, "m": 2, "bleibt": false}
      ] },
    { "name": "Gaslöschanlage Serverraum",
      "beschreibung": "Rauch im Doppelboden, dann im Serverraum. Vorwarnung und Flutung der Argon-Löschanlage, dazu Störung der Klimatisierung.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 4, "m": 1},
        {"t": 20, "aktion": "alarm", "mg": 3, "m": 1},
        {"t": 25, "aktion": "loeschanlage", "mg": 5, "m": 1},
        {"t": 55, "aktion": "loeschanlage", "mg": 5, "m": 2},
        {"t": 60, "aktion": "systemstoerung", "text": "Störung Klima EDV"}
      ] },
    { "name": "Gefahrstofflager Flammenmelder",
      "beschreibung": "Flammenmelder an der Lösemittel-Wanne schlägt an, Mitarbeiter drückt den HFM am Gefahrstofflager.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 19, "m": 2},
        {"t": 20, "aktion": "alarm", "mg": 33, "m": 2}
      ] },
    { "name": "Abgeschaltete Gruppe & Folgebrand",
      "beschreibung": "MG 10 abgeschaltet, Störung in MG 13. Auslösung in MG 10 wird ignoriert, Wärmemelder Ladestation löst aus.",
      "schritte": [
        {"t": 0, "aktion": "abschalten", "mg": 10},
        {"t": 5, "aktion": "stoerung", "mg": 13},
        {"t": 20, "aktion": "alarm", "mg": 10, "m": 3},
        {"t": 35, "aktion": "alarm", "mg": 18, "m": 1}
      ] },
    { "name": "Ansaugsystem vereist, danach Brand",
      "beschreibung": "Störung im Tiefkühllager (Ansaugrohr vereist). Später Brand an der Schleuse und Rauch an den Toren 5-6.",
      "schritte": [
        {"t": 0, "aktion": "stoerung", "mg": 17},
        {"t": 60, "aktion": "alarm", "mg": 17, "m": 3},
        {"t": 100, "aktion": "alarm", "mg": 11, "m": 3}
      ] },
    { "name": "Großbrand Hochregal Gasse C",
      "beschreibung": "Brand in Gasse C, Lichtschranke im Dach spricht an, zwei Sprinklergruppen lösen aus. Später meldet die Sprinklerzentrale Wassermangel (Störung).",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 14, "m": 2},
        {"t": 30, "aktion": "alarm", "mg": 15, "m": 3},
        {"t": 60, "aktion": "loeschanlage", "mg": 27, "m": 1},
        {"t": 110, "aktion": "loeschanlage", "mg": 26, "m": 1},
        {"t": 130, "aktion": "alarm", "mg": 31, "m": 6},
        {"t": 240, "aktion": "stoerung", "mg": 22}
      ] },
    { "name": "Schweißarbeiten Werkstatt (vergessen)",
      "beschreibung": "Für Schweißarbeiten sollte die Werkstatt abgeschaltet werden, wurde aber vergessen. Wärmemelder am Schweißplatz löst aus.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 20, "m": 2, "bleibt": false}
      ] },
    { "name": "Fettbrand Kantine",
      "beschreibung": "Wärmemelder über der Fritteuse, Rauch zieht in den Speiseraum. Köchin drückt den HFM in der Kantine.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 6, "m": 1},
        {"t": 35, "aktion": "alarm", "mg": 6, "m": 3},
        {"t": 50, "aktion": "alarm", "mg": 32, "m": 4}
      ] },
    { "name": "Sprinkler-Fehlauslösung durch Stapler",
      "beschreibung": "Ein Stapler reißt einen Sprinklerkopf in Gasse B ab. Wasser läuft, aber es brennt nicht.",
      "schritte": [
        {"t": 0, "aktion": "loeschanlage", "mg": 26, "m": 2}
      ] },
    { "name": "Trafobrand mit Netzausfall",
      "beschreibung": "Brand im Trafo 2, kurz darauf fällt das Netz aus. Die Anlage läuft auf Akku, später meldet die Sprinklerpumpe eine Störung.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 21, "m": 2},
        {"t": 20, "aktion": "systemstoerung", "text": "Netzausfall"},
        {"t": 40, "aktion": "alarm", "mg": 33, "m": 3},
        {"t": 60, "aktion": "stoerung", "mg": 22}
      ] }
  ]
})json";

static const char HOTEL_JSON[] PROGMEM = R"json({
  "objekt": "Parkhotel Kurpfalz",
  "adresse": "Schlossplatz 4, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true, "erkundungszeit": 120 },
  "gruppen": [
    {"mg": 1, "text": "EG Lobby / Rezeption", "typ": "RM", "lk": 1, "melder": ["Rezeption", "Backoffice", "Gepäckraum", "Foyer Aufzüge", "Lobby Sitzgruppe"]},
    {"mg": 2, "text": "EG Bar / Restaurant", "typ": "RM", "lk": 2, "melder": ["Hotelbar", "Restaurant Nord", "Restaurant Süd", "Wintergarten", "Weinkeller Abg."]},
    {"mg": 3, "text": "EG Großküche", "typ": "WM", "lk": 3, "melder": ["Kombidämpfer", "Fritteusen / Herd", "Patisserie", "Spülstraße", "Kühlhaus Vorraum"]},
    {"mg": 4, "text": "Küche Abluft", "typ": "RM", "lk": 4, "melder": ["Abluftkanal Haube", "Abluft Dach"]},
    {"mg": 5, "text": "EG Festsaal", "typ": "RM", "lk": 5, "melder": ["Saal Parkett Nord", "Saal Parkett Süd", "Bühne / Technik", "Foyer Festsaal", "Stuhllager"]},
    {"mg": 6, "text": "EG Festsaal Zw.Decke", "typ": "RM", "lk": 6, "melder": ["ZD Saal Nord", "ZD Saal Süd", "ZD Bühne"]},
    {"mg": 7, "text": "EG Tagungsräume", "typ": "RM", "lk": 7, "melder": ["Tagung Salon 1", "Tagung Salon 2", "Tagung Salon 3", "Technikraum AV"]},
    {"mg": 11, "text": "1.OG Zimmer Nord", "typ": "RM", "lk": 11, "melder": ["Flur 1.OG Nord", "Zimmer 101", "Zimmer 102", "Zimmer 103", "Zimmer 104", "Zimmer 105", "Wäschekammer 1.OG"]},
    {"mg": 12, "text": "1.OG Zimmer Süd", "typ": "RM", "lk": 12, "melder": ["Flur 1.OG Süd", "Zimmer 106", "Zimmer 107", "Zimmer 108", "Zimmer 109", "Zimmer 110"]},
    {"mg": 13, "text": "2.OG Zimmer Nord", "typ": "RM", "lk": 13, "melder": ["Flur 2.OG Nord", "Zimmer 201", "Zimmer 202", "Zimmer 203", "Zimmer 204", "Zimmer 205", "Wäschekammer 2.OG"]},
    {"mg": 14, "text": "2.OG Zimmer Süd", "typ": "RM", "lk": 14, "melder": ["Flur 2.OG Süd", "Zimmer 206", "Zimmer 207", "Zimmer 208", "Zimmer 209", "Suite 210"]},
    {"mg": 15, "text": "3.OG Zimmer Nord", "typ": "RM", "lk": 15, "melder": ["Flur 3.OG Nord", "Zimmer 301", "Zimmer 302", "Zimmer 303", "Zimmer 304", "Zimmer 305", "Wäschekammer 3.OG"]},
    {"mg": 16, "text": "3.OG Zimmer Süd", "typ": "RM", "lk": 16, "melder": ["Flur 3.OG Süd", "Zimmer 306", "Zimmer 307", "Zimmer 308", "Zimmer 309", "Suite 310"]},
    {"mg": 17, "text": "Treppenräume", "typ": "RM", "lk": 17, "melder": ["TR Nord EG", "TR Nord 3.OG", "TR Süd EG", "TR Süd 3.OG"]},
    {"mg": 18, "text": "DG Wellness / Sauna", "typ": "WM", "lk": 18, "melder": ["Finnische Sauna", "Ruheraum Panorama", "Technik Saunaofen", "Dampfbad Vorraum", "Massage"]},
    {"mg": 19, "text": "UG Schwimmbadtechnik", "typ": "RM", "lk": 19, "melder": ["Filteranlage", "Chlorraum", "Lüftung Schwimmbad"]},
    {"mg": 20, "text": "UG Wäscherei / Lager", "typ": "RM", "lk": 20, "melder": ["Wäscherei", "Wäschelager", "Möbellager", "Getränkelager"]},
    {"mg": 21, "text": "UG Technik", "typ": "WM", "lk": 21, "melder": ["Heizzentrale", "NSHV", "Notstromaggregat", "Lüftungszentrale"]},
    {"mg": 22, "text": "UG Tiefgarage Nord", "typ": "WM", "lk": 22, "melder": ["Stellplätze 1-15", "Stellplätze 16-30", "Einfahrtsrampe"]},
    {"mg": 23, "text": "UG Tiefgarage Süd", "typ": "WM", "lk": 23, "melder": ["Stellplätze 31-45", "E-Ladeplätze Wallb.", "Fahrradraum"]},
    {"mg": 24, "text": "Sprinkler TG", "typ": "LA", "lk": 24, "melder": ["Nassalarmventil TG", "Strömungswächter TG"]},
    {"mg": 25, "text": "Sprinklerzentrale", "typ": "SO", "lk": 25, "melder": ["Störung Pumpe", "Druckluft Störung"]},
    {"mg": 31, "text": "HFM EG", "typ": "HFM", "lk": 31, "melder": ["HFM Rezeption", "HFM Küche", "HFM Festsaal", "HFM TR Nord EG", "HFM TR Süd EG"]},
    {"mg": 32, "text": "HFM Etagen", "typ": "HFM", "lk": 32, "melder": ["HFM TR Nord 1.OG", "HFM TR Süd 1.OG", "HFM TR Nord 2.OG", "HFM TR Süd 2.OG", "HFM TR Nord 3.OG", "HFM TR Süd 3.OG"]},
    {"mg": 33, "text": "HFM UG / TG", "typ": "HFM", "lk": 33, "melder": ["HFM Tiefgarage Ausg", "HFM Technik", "HFM Wäscherei", "HFM Wellness"]}
  ],
  "szenarien": [
    { "name": "Nebelmaschine Festsaal (Lüften nach 45 s)",
      "beschreibung": "Show-Nebel löst RM Bühne aus. Rückstellung erst nach Belüftung (45 s) dauerhaft möglich.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 5, "m": 3},
        {"t": 45, "aktion": "melder_aus", "mg": 5, "m": 3}
      ] },
    { "name": "PKW-Brand E-Ladeplatz Tiefgarage",
      "beschreibung": "Wärmemelder über den Wallboxen, gefolgt von Sprinkleranlage und HFM am Ausgang.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 23, "m": 2},
        {"t": 40, "aktion": "loeschanlage", "mg": 24, "m": 1},
        {"t": 60, "aktion": "alarm", "mg": 33, "m": 1}
      ] },
    { "name": "Fettbrand Großküche",
      "beschreibung": "Wärmemelder Fritteusen/Herd, Rauch im Abluftkanal, Verrauchung zieht ins Foyer Festsaal.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 3, "m": 2},
        {"t": 20, "aktion": "alarm", "mg": 4, "m": 1},
        {"t": 40, "aktion": "alarm", "mg": 5, "m": 4}
      ] },
    { "name": "Saunabrand Dachgeschoss",
      "beschreibung": "Brand in der finnischen Sauna DG, Ausbreitung auf Ruheraum und darunter liegenden Flur 3.OG.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 18, "m": 1},
        {"t": 45, "aktion": "alarm", "mg": 18, "m": 2},
        {"t": 80, "aktion": "alarm", "mg": 15, "m": 1}
      ] },
    { "name": "Zigarettenrauch Zimmer 104 (Täuschung)",
      "beschreibung": "Einzelner Rauchmelder in Zimmer 104, direkt rückstellbar nach Erkundung.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 11, "m": 5, "bleibt": false}
      ] },
    { "name": "Duschdampf Zimmer 207 (voreilige Rückst.)",
      "beschreibung": "Wasserdampf aus dem Bad. Die Rezeption stellt nach 30 s zurück, obwohl noch Dampf im Zimmer steht (erneute Auslösung). Nach 90 s gelüftet.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 14, "m": 3},
        {"t": 30, "aktion": "rueckstellen"},
        {"t": 40, "aktion": "alarm", "mg": 14, "m": 3},
        {"t": 90, "aktion": "melder_aus", "mg": 14, "m": 3}
      ] },
    { "name": "Brand Zwischendecke Festsaal (Feier)",
      "beschreibung": "Kabelbrand über dem Saal während einer Hochzeit. Erst Zwischendecke, dann Saal und HFM. Viele Personen im Saal.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 6, "m": 1},
        {"t": 40, "aktion": "alarm", "mg": 5, "m": 1},
        {"t": 55, "aktion": "alarm", "mg": 31, "m": 3},
        {"t": 90, "aktion": "alarm", "mg": 6, "m": 3}
      ] },
    { "name": "Gast drückt HFM aus Spaß (Täuschung)",
      "beschreibung": "Feiernde Gäste schlagen den HFM im Treppenraum Süd 2.OG ein. Kein Brand, Scheibe nach 60 s getauscht.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 32, "m": 4},
        {"t": 60, "aktion": "melder_aus", "mg": 32, "m": 4}
      ] },
    { "name": "Wäschewagen brennt im Flur 3.OG",
      "beschreibung": "Brand an einem Wäschewagen vor der Wäschekammer 3.OG Nord. Rauch im Flur und im Treppenraum Nord.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 15, "m": 7},
        {"t": 30, "aktion": "alarm", "mg": 15, "m": 1},
        {"t": 60, "aktion": "alarm", "mg": 17, "m": 2},
        {"t": 75, "aktion": "alarm", "mg": 32, "m": 5}
      ] },
    { "name": "Zimmerbrand 3.OG (Erkundungszeit)",
      "beschreibung": "Brand in Zimmer 303. Im Tagbetrieb läuft erst die Erkundungszeit, der Rauch im Flur und der HFM des Gastes lösen die ÜE sofort aus.",
      "schritte": [
        {"t": 0, "aktion": "alarm", "mg": 15, "m": 4},
        {"t": 40, "aktion": "alarm", "mg": 15, "m": 1},
        {"t": 70, "aktion": "alarm", "mg": 32, "m": 5}
      ] },
    { "name": "Störung Sprinklerpumpe bei Netzausfall",
      "beschreibung": "Netzausfall im Hotel, die Sprinklerpumpe meldet Störung. Danach Brand in der Tiefgarage Nord mit Sprinklerauslösung.",
      "schritte": [
        {"t": 0, "aktion": "systemstoerung", "text": "Netzausfall"},
        {"t": 10, "aktion": "stoerung", "mg": 25},
        {"t": 60, "aktion": "alarm", "mg": 22, "m": 1},
        {"t": 100, "aktion": "loeschanlage", "mg": 24, "m": 1}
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
    {"pflegeheim", "Seniorenzentrum St. Elisabeth", "Pflegeheim · 24 MG · 11 Szenarien",     PFLEGEHEIM_JSON},
    {"logistik",   "Rhein-Neckar Logistik GmbH",    "Logistik & LA · 25 MG · 11 Szenarien",   LOGISTIK_JSON},
    {"hotel",      "Parkhotel Kurpfalz",            "Hotel & TG · 25 MG · 11 Szenarien",      HOTEL_JSON},
};

}  // namespace Vorlagen
