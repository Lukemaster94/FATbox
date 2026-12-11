# FATbox

**BMA-Simulator für die Feuerwehr-Ausbildung auf zwei „Cheap Yellow Displays“ (ESP32-2432S028).**

FATbox bildet die Feuerwehr-Peripherie einer Brandmeldeanlage nach:

| CYD | Rolle | Inhalt |
|-----|-------|--------|
| **CYD 1** | **FAT + Zentrale** | Feuerwehr-Anzeigetableau nach DIN 14662 (LCD 4 × 20 mit erster/letzter Meldung, Sammel-LEDs, weitere Meldungen, Anzeigeebene, Summer ab / Test), simulierte BMZ, WLAN-Hotspot mit Ausbilder-Web-Oberfläche |
| **CYD 2** | **FBF** | Feuerwehr-Bedienfeld nach DIN 14661: ÜE ab, ÜE prüfen, Akustische Signale ab, Brandfallsteuerungen ab, BMZ rückstellen, Feuerwehrschlüssel; Lautsprecher spielt die Hausalarm-Hupen, RGB-LED als Blitzleuchte |

Der Ausbilder steuert alles vom Handy aus: Melder auslösen, Störungen und Abschaltungen setzen, fertige Übungsszenarien starten und danach das Ereignisprotokoll für die Nachbesprechung herunterladen.

| FAT – erste/letzte Meldung | FAT – weitere Meldungen | FBF |
|:---:|:---:|:---:|
| ![FAT Erstmeldung](docs/img/fat_2_erstmeldung.png) | ![FAT Folgemeldung](docs/img/fat_4_folgemeldung.png) | ![FBF](docs/img/fbf_2_feuer_akustik_ab.png) |
| **FAT – Normalanzeige** | **FAT – Anzeigeebene Störung** | **FBF – gesperrt** |
| ![FAT Normal](docs/img/fat_1_normal.png) | ![FAT Störung](docs/img/fat_5_stoerung.png) | ![FBF gesperrt](docs/img/fbf_1_gesperrt.png) |

<p align="center"><img src="docs/img/web_0_live.png" width="200" alt="Live-Ansicht"> <img src="docs/img/web_1_melder.png" width="200" alt="Melder"> <img src="docs/img/web_2_szenarien.png" width="200" alt="Szenarien"> <img src="docs/img/web_3_bedienung.png" width="200" alt="Bedienung"></p>

*(Bilder aus dem PC-Simulator, siehe unten.)*

> ⚠️ Nur für Ausbildungszwecke. Kein Ersatz für echte Anlagen und keine normgerechte Nachbildung bestimmter Hersteller. Die Darstellung orientiert sich an DIN 14661 (FBF) und DIN 14662 (FAT).

---

## Hardware

- 2 × ESP32-2432S028 / ESP32-2432S028R („CYD“, 2,8″, ILI9341, resistiver Touch XPT2046)
- optional 2 × kleiner Lautsprecher 8 Ω (0,5–2 W) am Anschluss **SPEAK** (JST 1,25 mm, 2-polig)
  - FAT: Summer des Anzeigetableaus
  - FBF: Hupen / akustische Signale (Einheitliches Notfallsignal nach DIN 33404-3)
- USB-Netzteil oder Powerbank je Gerät

Die beiden Geräte funken direkt per **ESP-NOW** miteinander, es wird kein externes WLAN gebraucht.

> CYD-Varianten mit **zwei USB-Buchsen** (Micro-USB + USB-C, „CYD2USB“) haben meist einen ST7789-Controller. Sind nur die Farben invertiert (weißer statt schwarzer Hintergrund), reicht der **Farbtest**: beim Startbild Bildschirm berühren, kalibrieren, dann beim Farbtest „NEIN“ tippen. Ist das Bild komplett gestört, die Umgebungen `fat_st7789` / `fbf_st7789` verwenden.

## Flashen

### Option A: Direkt im Browser (Web-Flasher, ohne Installation)

Mit **Chrome** oder **Microsoft Edge** lassen sich beide CYDs direkt per USB-Kabel über die [Web-Flasher-Seite](https://lukemaster94.github.io/FATbox/) bespielen (sobald GitHub Pages unter *Settings → Pages → Source: GitHub Actions* aktiv ist; alternativ das CI-Artefakt `fatbox-webflasher` aus GitHub Actions entpacken und z. B. per `python3 -m http.server` lokal aufrufen). Dort können **Rolle** (`FAT` / `FBF`), **Display-Treiber** (`ILI9341` / `ST7789`) und **Einbaulage** (`Normal` / `180° gedreht`) einfach ausgewählt werden – bei Updates bleiben Touch-Kalibrierung und gespeicherte Objekte erhalten.

### Option B: Über PlatformIO (VS Code / CLI)

Voraussetzung: [VS Code](https://code.visualstudio.com/) mit der Erweiterung **PlatformIO**, oder die PlatformIO-CLI.

```bash
# CYD 1 anschließen
pio run -e fat -t upload

# CYD 2 anschließen
pio run -e fbf -t upload
```

In VS Code: PlatformIO-Seitenleiste → *Project Tasks* → `fat` bzw. `fbf` → *Upload*.

Serielle Ausgabe (Ereignisprotokoll in Echtzeit): `pio device monitor -e fat`

## Inbetriebnahme

1. Beide Geräte einschalten. Das FBF zeigt oben rechts die grüne LED *in Betrieb*, sobald es die Zentrale empfängt. Vorher steht dort *Warte auf BMZ K…*. Der Funkkanal ist fest (Standard 6), beide Geräte senden mit voller Leistung (19,5 dBm).
2. Mit dem Handy ins WLAN **`FATbox-XXXX`** (Passwort **`feuerwehr112`**) gehen. Die Ausbilder-Seite öffnet sich meist automatisch, sonst **http://192.168.4.1** bzw. **http://fatbox.local** aufrufen.
3. Beim Öffnen übernimmt die FATbox die Uhrzeit vom Handy. Ohne Handy laufen die Uhren ab 00:00:00 ab dem Einschalten.

**Touch kalibrieren und Farbtest:** Während des Startbildschirms den Bildschirm berühren oder die BOOT-Taste drücken. Danach die beiden Kreuze antippen und beim Farbtest ehrlich antworten (Hintergrund schwarz, links grün, rechts rot? sonst „NEIN“). Beides wird pro Gerät gespeichert.

## Bedienung

### FAT (CYD 1) – wie DIN 14662

- **LCD 4 × 20 Zeichen:** oben die zeitlich **erste**, unten die **letzte** Meldung, je zwei Zeilen: `GGGGG/MM Typ   Feuer` und der Zusatztext (Einbauort). Im Ruhezustand Objektname, Datum/Uhrzeit und ein laufender Unterstrich als Lebenszeichen.
- **Sammel-LEDs** *Betrieb* (grün), *Alarm* (rot), *Störung*, *Abschaltung* (gelb): Dauerlicht = diese Ebene wird angezeigt, **blinkend** = Meldungen vorhanden, aber nicht angezeigt.
- **weitere Meldungen ▲ ▼:** blättert die obere Meldung durch, die letzte Meldung bleibt unten stehen. Die LED in der Taste zeigt, dass in dieser Richtung weitere Meldungen abrufbar sind.
- **Anzeigeebene:** schaltet zwischen Alarm, Störung und Abschaltung um (nur wenn Störungen/Abschaltungen anliegen). Störungen und Abschaltungen erscheinen **nur** so – sonst nur als blinkende LED.
- **Summer ab / Test:** kurz = Summer quittieren (bei jeder Folgemeldung ertönt er erneut), **≥ 5 s halten** = Anzeigentest (alle LCD-Punkte, alle LEDs, Summer).
- Nach 30 s ohne Bedienung springt das FAT zurück auf erste/letzte Meldung bzw. die Alarmebene.
- LCD-Beleuchtung: geht bei Bedienung oder Ereignis an und nach 10 s wieder aus, bei anstehendem Alarm bleibt sie an.
- Ganz unten (nur für den Ausbilder): WLAN-Name, Adresse und Funkverbindung zum FBF.

### FBF (CYD 2) – wie DIN 14661

- Grüne LED *Bedienfeld in Betrieb*, rote LEDs *Übertragungseinrichtung ausgelöst* und *Löschanlage ausgelöst*
- **Schalter mit gelber LED** (rasten ein): *ÜE ab*, *Akustische Signale ab*, *Brandfallsteuerungen ab*. Sie bleiben auch nach dem Rückstellen eingeschaltet – vor dem Rückstellen also wieder ausschalten.
- *ÜE prüfen* (nur wenn die ÜE nicht abgeschaltet ist) und *BMZ rückstellen* mit **roter LED**: leuchtet im Brandmeldezustand. Rückstellung am FBF löscht sie sofort; stellt der Betreiber an der BMZ zurück, leuchtet sie **15 Minuten nach**.
- *Brandfallsteuerungen ab* wirkt nur außerhalb des Brandmeldezustands.
- **Feuerwehrschlüssel:** Das Bedienfeld ist gesperrt, bis die Schlüssel-Taste 1 s gehalten wird (abschaltbar mit `fbfSchluessel: false`).
- Die RGB-LED auf der Rückseite blitzt wie die **Blitzleuchte** am Feuerwehr-Schlüsseldepot, solange die ÜE ausgelöst ist.

### Simuliertes Anlagenverhalten

| Ereignis | Verhalten |
|----------|-----------|
| Melder löst aus | Brandmeldung, ÜE wird ausgelöst (außer *ÜE ab*), Hupen am FBF, Summer am FAT, Brandfallsteuerungen (außer *BFS ab*) |
| Folgealarm | Summer am FAT und akustische Signale ertönen erneut, auch nach *Akustische Signale ab* (zum erneuten Abstellen den eingerasteten Schalter lösen und wieder betätigen) |
| Störung / Abschaltung | am FAT nur blinkende Sammel-LED, abrufbar über *Anzeigeebene*; kein FAT-Summer (DIN 14662) |
| Gruppe abgeschaltet | Auslösung erzeugt keine Meldung (steht im Protokoll) |
| Tagbetrieb (Erkundungszeit) | Bei Erstmeldung eines automatischen Melders läuft zunächst der Erkundungs-Countdown bis die ÜE auslöst; Handfeuermelder (`HFM`), Löschanlagen (`LA`) und Folgemeldungen übersteuern sofort auf ÜE-Auslösung |
| BMZ rückstellen | löscht Brandmeldungen, ÜE und Löschanlage. Melder mit „Rauch steht noch an“ lösen nach ca. 8 s **erneut** aus, bis der Ausbilder sie zurücksetzt |
| ÜE prüfen | löst die ÜE für ca. 4 s aus (Prüfimpuls), außer bei *ÜE ab* |
| Löschanlage (Typ `LA`) | zusätzlich Anzeige *Löschanlage ausgelöst* |

### Ausbilder-Web-Oberfläche

- **Kopfleiste & Live-Szenario-Balken:** zeigt Objekt, FBF-Schlüsselstatus, Uhrzeit und einen **1-Tap-Ton-Button** (Alles stumm, FAT-Summer / FBF-Hupen einzeln stumm, Lautstärke). Läuft ein Szenario, erscheint auf allen Tabs eine Steuerleiste mit Countdown zum nächsten Schritt, **Pause/Weiter**, **Schritt vorziehen** und **Stopp**.
- **Live:** Spiegel von FAT (inkl. bedienbarer Tasten *▲ / ▼*, *Anzeigeebene*, *Summer ab*, *Lampentest*) und FBF (mit sichtbarer Schlüsselsperre), dazu *An der BMZ rückstellen* (Betreiber), **Tag-/Nachtbetrieb** (Erkundungszeit mit Live-Countdown und *ÜE sofort auslösen*), *Kaltstart* und aufklappbare *Störungen der Zentrale*.
- **Melder:** Volltextsuche (Raum, MG, Laufkarte) und Schnellfilter (*Aktiv/Gestört*, *Handfeuermelder*, *EG*, *OG*, *Zwischendecke*). Zeigt pro Melder klar, ob noch Rauch/HFM ansteht (*🔥 steht an*, antippen zum Beruhigen) oder ob die Meldung bereits *✓ rückstellbar* ist.
- **Szenarien:** vordefinierte Übungsabläufe mit aufklappbarer Schritt-Timeline, Live-Fortschritt und **visuellem Szenarien-Baukasten** (*+ Neues Szenario* / *✎ Bearbeiten* mit Auswahlfeldern statt JSON).
- **Protokoll:** farbig gegliedertes Nachbesprechungs-Protokoll mit automatischen **Einsatz-Zeitstempeln (`+mm:ss` ab Erstmeldung)**, Filtern (*Alarme*, *Trupp FAT/FBF*, *Störung/Abschaltung*) und `.txt`-Download.
- **Konfig:** **1-Klick-Objekt-Vorlagen** + bis zu **6 speicherbare Objekt-Profile** direkt auf der FATbox, Schnell-Einstellungs-Formular, **visueller Meldergruppen-Editor** (mit Live-20-Zeichen-Zähler), `.json`-Datei-Export/Import sowie eingeklappter Experten-JSON-Editor mit Syntax-/Verweisprüfung.

## Konfiguration & Beispielobjekte

Neben der voreingestellten **Schule am Lindenhof** (50 MG, 12 Szenarien) sind drei weitere komplette Übungsobjekte mit je 5 Szenarien eingebaut (direkt offline unter **Konfig → Objekt-Vorlagen** ladbar und als Dateien unter [examples/](examples/)):

- **Seniorenzentrum St. Elisabeth** (`examples/pflegeheim_st_elisabeth.json`, 10 MG – Stationen, Demenz, Wäscherei, Technik)
- **Rhein-Neckar Logistik GmbH** (`examples/logistik_rhein_neckar.json`, 9 MG – Hochregallager, Sprinkler, Gaslöschung Server, Gefahrstoff)
- **Parkhotel Kurpfalz** (`examples/parkhotel_kurpfalz.json`, 9 MG – Großküche, Festsaal mit Nebelmaschine, Gästezimmer, Tiefgarage/Wallbox)

Eigene Konfigurationen lassen sich über die Web-Oberfläche bequem per Baukasten zusammenstellen oder auf Wunsch als eigenes Profil direkt auf der FATbox speichern.

| Szenario (Standardobjekt) | Lernziel |
|----------|----------|
| Küchenbrand Küche/Forschung / Brandausbreitung Werkraum | erste/letzte Meldung lesen, *weitere Meldungen* blättern, Ausbreitung erkennen |
| Täuschungsalarm Sekretariat | Erkundung, Rückstellung am FBF |
| Handfeuermelder Eingang / Schwelbrand Technik 1.3 | Rückstellung gelingt erst, wenn der Melder zurückgesetzt bzw. der Raum belüftet ist |
| Betreiber hat schon zurückgestellt | FAT leer, aber rote LED *BMZ rückstellen* am FBF leuchtet nach – trotzdem erkunden |
| ÜE ab wegen Bauarbeiten | gelbe LED *ÜE ab*: keine Weiterleitung an die Leitstelle |
| Revision / Störung und Brand / Netzausfall | Störungen und Abschaltungen über *Anzeigeebene* abrufen |
| Brand im BMZ-Raum | Zentrale selbst betroffen (das Objekt hat keine Löschanlage) |

JSON-Format für den Experten-Editor / Datei-Import:

```json
{
  "objekt": "Musterfirma GmbH",
  "adresse": "Industriestr. 5, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true, "erkundungszeit": 0 },
  "gruppen": [
    { "mg": 1, "text": "EG Lager",        "typ": "RM",  "lk": 1, "melder": 4 },
    { "mg": 2, "text": "EG Treppenhaus",  "typ": "HFM", "lk": 1, "melder": ["Eingang", "Ausgang Hof"] },
    { "mg": 3, "text": "UG Sprinkler",    "typ": "LA",  "lk": 2, "melder": 1 }
  ],
  "szenarien": [
    { "name": "Brand Lager", "beschreibung": "Ausbreitung im Lager",
      "schritte": [
        { "t": 0,  "aktion": "alarm", "mg": 1, "m": 2 },
        { "t": 60, "aktion": "alarm", "mg": 1, "m": 3, "bleibt": true }
      ] }
  ]
}
```

| Feld | Bedeutung |
|------|-----------|
| `mg` | Nummer der Meldergruppe (1–9999) |
| `typ` | `RM` Rauchmelder, `WM` Wärmemelder, `FM` Flammenmelder, `HFM` Handfeuermelder, `LA` Löschanlage, `SO` Sonstige |
| `lk` | Nummer der Feuerwehr-Laufkarte |
| `melder` | Anzahl der Melder **oder** Liste mit Einbauorten |
| `wlan.ssid` | leer = automatisch `FATbox-XXXX`; Passwort mind. 8 Zeichen (sonst offenes WLAN) |
| Szenario-`t` | Sekunden nach dem Start |
| `aktion` | `alarm`, `loeschanlage`, `stoerung`, `stoerung_aus`, `abschalten`, `einschalten`, `systemstoerung` (mit `text`), `systemstoerung_aus`, `rueckstellen` (Betreiber an der BMZ), `melder_aus` (Melder sieht keinen Rauch mehr; ohne `m` = ganze Gruppe), `ue_ab`, `akustik_ab`, `bfs_ab` (Betreiber schaltet an der BMZ ab) |
| `bleibt` | `true` (Standard): Melder sieht weiter Rauch und löst nach dem Rückstellen erneut aus |

Das FAT zeigt wie ein echtes Tableau nur **20 Zeichen pro Zeile** – Gruppen- und Störungstexte daher möglichst kurz halten. Umlaute werden auf beiden Displays dargestellt.

**Bitte das WLAN-Passwort ändern**, wenn die Box außerhalb der Wache eingesetzt wird. WLAN-Änderungen werden nach einem Neustart wirksam.

## Mehrere FATboxen im selben Raum

Jedes Paar braucht eine eigene Netz-ID (und am besten einen eigenen Kanal). In `platformio.ini` bei **beiden** Umgebungen ergänzen:

```ini
    -DFATBOX_NET_ID=2
    -DFATBOX_CHANNEL=11
```

Ist Kanal 6 durch andere WLANs stark belegt, hilft ebenfalls ein anderer Kanal (1 oder 11) – wieder bei **beiden** Umgebungen. Startet ein CYD an einem schwachen USB-Port neu (Brownout), die Sendeleistung senken: `-DFATBOX_TX_POWER=WIFI_POWER_13dBm`.

## Simulator am PC

Damit Änderungen an der Oberfläche ohne Hardware getestet werden können, gibt es einen kleinen Host-Simulator. Er kompiliert den **echten** FAT-, FBF- und BMZ-Code für Linux/macOS gegen ein Software-Display mit den echten TFT_eSPI-Schriften und führt dabei automatische Logik-Prüfungen aus (Rückstellung, Folgealarm, ÜE ab, abgeschaltete Gruppen, Funkbefehle …).

```bash
tools/sim/build.sh            # Screenshots nach docs/img
```

Voraussetzungen: `g++`, Python 3 mit Pillow, einmalig `pio pkg install -e fat`. Optional erzeugt Node.js mit Playwright zusätzlich Screenshots der Web-Oberfläche.

## Projektstruktur

```
platformio.ini        Build-Umgebungen fat / fbf (+ ST7789- & Rotations-Varianten)
src/common/           gemeinsam: Pins, Funkprotokoll, Display/Touch, Ton, UI-Helfer
src/fat/main.cpp      FAT-Oberfläche, Funk zur FBF, WLAN-Hotspot
src/fat/bmz.*         simulierte Brandmelderzentrale, Szenarien, Protokoll, Profile
src/fat/vorlagen.h    eingebaute Beispielobjekte (Schule, Pflegeheim, Logistik, Hotel)
src/fat/web*.         Ausbilder-Web-Oberfläche (eingebettet)
src/fbf/main.cpp      Feuerwehr-Bedienfeld
examples/             Beispiel-Konfigurationen als JSON-Dateien
tools/sim/            PC-Simulator (Screenshots + Logik-Prüfungen)
tools/flasher/        Browser-Web-Flasher (ESP Web Tools)
docs/img/             Screenshots
```

## Fehlersuche

| Problem | Lösung |
|---------|--------|
| Touch trifft daneben | Beim Start Bildschirm berühren → kalibrieren |
| Farben invertiert (weiß statt schwarz, cyan statt rot) | Beim Startbild berühren → kalibrieren → Farbtest „NEIN“ (wird gespeichert) |
| FBF-Bild steht auf dem Kopf (oder FAT) | Im Web-Flasher *180° gedreht* wählen bzw. `FATBOX_ROTATION` in `platformio.ini` (1 = normal, 3 = 180° gedreht) beim jeweiligen Gerät anpassen; die Touch-Kalibrierung wird automatisch umgerechnet |
| Bild komplett gestört | `fat_st7789` / `fbf_st7789` flashen |
| FBF zeigt „KEINE BMZ“ | FAT eingeschaltet? Gleiche `FATBOX_NET_ID`/`FATBOX_CHANNEL` in beiden Builds? |
| Kein Ton | Lautsprecher an **SPEAK**, Lautstärke und „stumm“ in der Web-Oberfläche prüfen |
| Leises Ticken im Lautsprecher in Ruhe | Der CYD-Verstärker (SC8002B) ist dauerhaft aktiv und fängt Funk-Impulse auf; Sendeleistung mit `-DFATBOX_TX_POWER=WIFI_POWER_13dBm` senken oder Serienwiderstand (ca. 47–100 Ω) in die Lautsprecherleitung setzen |
| Web-Seite lädt nicht | Mobile Daten am Handy ausschalten, http://192.168.4.1 direkt aufrufen |

## Ideen für später

- Freischaltelement (FSE) und Feuerwehr-Schlüsseldepot (FSD) als weitere Station
- Laufkarten-Anzeige als Bild

## Neu in 1.2 (Details)

- **Einstellungen** im Konfig-JSON unter `einstellungen`: `fatText` (`"melder"` = Meldertext in Zeile 2 des FAT, `"gruppe"` = Gruppentext), `ausbilderZeile` (WLAN-/Funk-Statuszeile am FAT ein/aus, auch per Schalter im Live-Tab), `erkundungszeit` (Sekunden bis zur ÜE im Tagbetrieb, `0` = Nachtbetrieb/sofort) und `webPin` (optionale PIN für alle Schreib-Zugriffe der Web-Oberfläche; leer = aus).
- **Vorlagen & eigene Profile:** 4 eingebaute Objekte (*Grundschule*, *Pflegeheim*, *Logistik*, *Hotel*) sowie bis zu 6 eigene Profile im Flash (`LittleFS`), dazu visuelle Baukästen für Szenarien und Meldergruppen.
- **Nachbesprechung:** automatische relative Einsatzzeiten (`+mm:ss` ab Erstmeldung) im Protokoll und Text-Export.
- **Browser-Web-Flasher:** automatischer Build aller 8 Hardware-/Rotations-Varianten (`tools/flasher/`) in GitHub Actions.
- **ÜE prüfen** ist ein Impuls von ca. 4 s und rastet nicht mehr ein.
- **„Akustische Signale ab“** bleibt eingerastet; eine Folgemeldung löst die Hupe erneut aus.
- Web-Klicks auf FBF-Tasten beachten die Tastensperre (Feuerwehrschlüssel nötig).
- Szenarien werden beim Speichern der Konfig geprüft (Aktionen, MG, Melder); fehlerhafte Konfigurationen werden mit Zeilenangabe abgelehnt.
- Die Web-API ist geteilt: `/api/state` (klein, mit Log-Delta) und `/api/stamm` (Gruppen/Szenarien).
- **Protokollversion 2:** nach dem Update **beide** Geräte (fat und fbf) neu flashen.
- Hinweis: Das Projekt ist auf `espressif32@6.9.0` (Arduino 2.0.x) festgenagelt. Bei einem Wechsel auf 3.x ändern sich u. a. `ledcSetup`/`ledcAttachPin` (→ `ledcAttach`) und die Signatur des ESP-NOW-Empfangs-Callbacks (`esp_now_recv_cb_t`).

## Lizenz und Hinweis

FATbox steht unter der [PolyForm Noncommercial License 1.0.0](LICENSE): Nutzen, Nachbauen und Ändern sind für **nicht-kommerzielle** Zwecke erlaubt (z. B. Feuerwehr, Verein, Schule, Hobby). Kommerzielle Nutzung braucht die ausdrückliche Erlaubnis des Urhebers. Bibliotheken wie TFT_eSPI oder ArduinoJson behalten ihre eigenen Lizenzen.

**FATbox ist ein Trainingssimulator und kein echtes Brandmeldesystem.** Es darf nicht zur Branderkennung oder Alarmierung im Ernstfall verwendet werden.

