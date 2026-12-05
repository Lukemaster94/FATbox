# FATbox

**BMA-Simulator für die Feuerwehr-Ausbildung auf zwei „Cheap Yellow Displays“ (ESP32-2432S028).**

FATbox bildet die Feuerwehr-Peripherie einer Brandmeldeanlage nach:

| CYD | Rolle | Inhalt |
|-----|-------|--------|
| **CYD 1** | **FAT + Zentrale** | Feuerwehr-Anzeigetableau (Erstmeldung, Folgemeldungen blättern, Summer ab, Lampentest), simulierte BMZ, WLAN-Hotspot mit Ausbilder-Web-Oberfläche |
| **CYD 2** | **FBF** | Feuerwehr-Bedienfeld: ÜE ab, ÜE prüfen, Akustische Signale ab, Brandfallsteuerungen ab, BMZ rückstellen, Schlüssel; Lautsprecher spielt die Hausalarm-Hupen |

Der Ausbilder steuert alles vom Handy aus: Melder auslösen, Störungen und Abschaltungen setzen, fertige Übungsszenarien starten und danach das Ereignisprotokoll für die Nachbesprechung herunterladen.

| FAT – Erstmeldung | FAT – Folgemeldung | FBF |
|:---:|:---:|:---:|
| ![FAT Erstmeldung](docs/img/fat_2_erstmeldung.png) | ![FAT Folgemeldung](docs/img/fat_4_folgemeldung.png) | ![FBF](docs/img/fbf_2_feuer_akustik_ab.png) |
| **FAT – Normalbetrieb** | **FAT – Störung** | **FBF – gesperrt** |
| ![FAT Normal](docs/img/fat_1_normal.png) | ![FAT Störung](docs/img/fat_5_stoerung.png) | ![FBF gesperrt](docs/img/fbf_1_gesperrt.png) |

<p align="center"><img src="docs/img/web_1_melder.png" width="260" alt="Ausbilder-Web-Oberfläche"> <img src="docs/img/web_2_szenarien.png" width="260" alt="Szenarien"> <img src="docs/img/web_3_bedienung.png" width="260" alt="Bedienung"></p>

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

1. Beide Geräte einschalten. Das FBF zeigt oben rechts *FREI*/*GESPERRT*, sobald es die Zentrale gefunden hat. Vorher steht dort *KEINE BMZ*.
2. Mit dem Handy ins WLAN **`FATbox-XXXX`** (Passwort **`feuerwehr112`**) gehen. Die Ausbilder-Seite öffnet sich meist automatisch, sonst **http://192.168.4.1** bzw. **http://fatbox.local** aufrufen.
3. Beim Öffnen übernimmt die FATbox die Uhrzeit vom Handy. Ohne Handy laufen die Uhren ab 00:00:00 ab dem Einschalten.

**Touch kalibrieren:** Während des Startbildschirms den Bildschirm berühren oder die BOOT-Taste drücken. Danach die beiden Kreuze antippen. Die Kalibrierung bleibt gespeichert.

## Bedienung

### FAT (CYD 1)

- **Kopfzeile:** FEUER / STÖRUNG / ABSCHALT. (Anzahl) und BETRIEB. Antippen wechselt die angezeigte Meldungsart. FEUER blinkt, bis der Summer quittiert ist.
- **Meldung:** Erstmeldung / Folgemeldung, Meldergruppe/Melder, Meldertyp, Einbauort, Laufkarten-Nr., Uhrzeit.
- **◀ ▶** blättern, **Summer ab**, **Lampentest**.
- Nach 30 s ohne Bedienung springt das FAT zurück zur Erstmeldung. Eine neue Brandmeldung zeigt sofort die Erstmeldung.
- Statuszeile: ÜE AUSGELÖST, LÖSCHANLAGE, ÜE AB, AKUSTIK AB, BFS AB, FBF OFFLINE.

### FBF (CYD 2)

- Anzeigen *Übertragungseinrichtung ausgelöst* und *Löschanlage ausgelöst*
- Tasten mit gelber Rückmelde-LED: *ÜE ab*, *Akustische Signale ab*, *Brandfallsteuerungen ab*
- *ÜE prüfen* und *BMZ rückstellen*
- **Schlüssel:** Das Bedienfeld ist gesperrt, bis die Schlüssel-Taste 1 s gehalten wird (abschaltbar mit `fbfSchluessel: false`).

### Simuliertes Anlagenverhalten

| Ereignis | Verhalten |
|----------|-----------|
| Melder löst aus | Brandmeldung, ÜE wird ausgelöst (außer *ÜE ab*), Hupen am FBF, Summer am FAT, Brandfallsteuerungen (außer *BFS ab*) |
| Folgealarm | erneutes Auslösen der akustischen Signale, auch wenn vorher *Akustische Signale ab* gedrückt wurde |
| Gruppe abgeschaltet | Auslösung erzeugt keine Meldung (steht im Protokoll) |
| BMZ rückstellen | löscht Brandmeldungen, ÜE und Löschanlage. Melder mit „Rauch steht noch an“ lösen nach ca. 8 s **erneut** aus |
| ÜE prüfen | löst die ÜE aus (Prüfalarm), außer bei *ÜE ab* |
| Löschanlage (Typ `LA`) | zusätzlich Anzeige *Löschanlage ausgelöst* |

### Ausbilder-Web-Oberfläche

- **Melder:** jede Meldergruppe mit allen Meldern. Antippen löst aus. Pro Gruppe *Störung* und *Abschalten*. Die Option „Melder bleibt ausgelöst“ steuert, ob die Rückstellung gelingt.
- **Szenarien:** vordefinierte Übungsabläufe mit Zeitsteuerung (Start führt vorher einen Kaltstart aus).
- **Bedienung:** FBF fernbedienen, Summer ab, Lampentest, Kaltstart, Störungen der Zentrale (Netzausfall, Akku, ÜE-Störung …), Ton stumm schalten und Lautstärke.
- **Protokoll:** alle Ereignisse mit Uhrzeit und Quelle (FAT, FBF, Ausbilder, Szenario), auch als Textdatei für die Nachbesprechung.
- **Konfig:** Objekt, Meldergruppen und Szenarien als JSON bearbeiten (wird auf dem Gerät gespeichert).

## Konfiguration

Mitgeliefert ist ein fiktives Übungsobjekt („Gesamtschule Am Stadtpark“) mit 12 Meldergruppen und 7 Szenarien. Eigene Objekte werden in der Web-Oberfläche unter **Konfig** eingetragen:

```json
{
  "objekt": "Musterfirma GmbH",
  "adresse": "Industriestr. 5, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": { "lautstaerke": 60, "fbfSchluessel": true },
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
| `aktion` | `alarm`, `stoerung`, `stoerung_aus`, `abschalten`, `einschalten`, `systemstoerung` (mit `text`), `systemstoerung_aus` |
| `bleibt` | `true` (Standard): Melder sieht weiter Rauch und löst nach dem Rückstellen erneut aus |

Auf den Displays werden Umlaute als ae/oe/ue/ss dargestellt, in der Web-Oberfläche normal.

**Bitte das WLAN-Passwort ändern**, wenn die Box außerhalb der Wache eingesetzt wird. WLAN-Änderungen werden nach einem Neustart wirksam.

## Mehrere FATboxen im selben Raum

Jedes Paar braucht eine eigene Netz-ID (und am besten einen eigenen Kanal). In `platformio.ini` bei **beiden** Umgebungen ergänzen:

```ini
    -DFATBOX_NET_ID=2
    -DFATBOX_CHANNEL=11
```

## Simulator am PC

Damit Änderungen an der Oberfläche ohne Hardware getestet werden können, gibt es einen kleinen Host-Simulator. Er kompiliert den **echten** FAT-, FBF- und BMZ-Code für Linux/macOS gegen ein Software-Display mit den echten TFT_eSPI-Schriften und führt dabei automatische Logik-Prüfungen aus (Rückstellung, Folgealarm, ÜE ab, abgeschaltete Gruppen, Funkbefehle …).

```bash
tools/sim/build.sh            # Screenshots nach docs/img
```

Voraussetzungen: `g++`, Python 3 mit Pillow, einmalig `pio pkg install -e fat`. Optional erzeugt Node.js mit Playwright zusätzlich Screenshots der Web-Oberfläche.

## Projektstruktur

```
platformio.ini        Build-Umgebungen fat / fbf (+ ST7789-Varianten)
src/common/           gemeinsam: Pins, Funkprotokoll, Display/Touch, Ton, UI-Helfer
src/fat/main.cpp      FAT-Oberfläche, Funk zur FBF, WLAN-Hotspot
src/fat/bmz.*         simulierte Brandmelderzentrale, Szenarien, Protokoll, Konfiguration
src/fat/web*.         Ausbilder-Web-Oberfläche (eingebettet)
src/fbf/main.cpp      Feuerwehr-Bedienfeld
tools/sim/            PC-Simulator (Screenshots + Logik-Prüfungen)
docs/img/             Screenshots
```

## Fehlersuche

| Problem | Lösung |
|---------|--------|
| Touch trifft daneben | Beim Start Bildschirm berühren → kalibrieren |
| Farben invertiert (weiß statt schwarz, cyan statt rot) | Beim Startbild berühren → kalibrieren → Farbtest „NEIN“ (wird gespeichert) |
| Bild komplett gestört | `fat_st7789` / `fbf_st7789` flashen |
| FBF zeigt „KEINE BMZ“ | FAT eingeschaltet? Gleiche `FATBOX_NET_ID`/`FATBOX_CHANNEL` in beiden Builds? |
| Kein Ton | Lautsprecher an **SPEAK**, Lautstärke und „stumm“ in der Web-Oberfläche prüfen |
| Web-Seite lädt nicht | Mobile Daten am Handy ausschalten, http://192.168.4.1 direkt aufrufen |

## Ideen für später

- Tag-/Nachtbetrieb mit Erkundungszeit (Verzögerung der ÜE)
- Freischaltelement (FSE) und Feuerwehr-Schlüsseldepot (FSD) als weitere Station
- Laufkarten-Anzeige als Bild
- Echte Umlaute auf dem Display (Smooth Fonts)
