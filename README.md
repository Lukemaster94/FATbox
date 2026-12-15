# FATbox

**Brandmeldeanlagen-Simulator für die Feuerwehr-Ausbildung auf zwei günstigen Touch-Displays (ESP32 „Cheap Yellow Display“).**

FATbox bildet eine Brandmeldeanlage realistisch zum Anfassen nach – **ohne App-Installation und ohne bestehendes WLAN**. Für den Betrieb am USB-Netzteil oder an Powerbanks muss nichts gelötet werden; die mobile Akku-Box im [3D-gedruckten Gehäuse](gehaeuse/) braucht ein paar einfache Lötstellen (Schalter, Akkuanschluss, Stromkabel):

| Gerät | Aufgabe | Was steckt drin? |
|-------|---------|------------------|
| **Display 1** | **FAT + Zentrale** | Feuerwehr-Anzeigetableau nach DIN 14662 (4 × 20-Zeichen-LCD, Sammel-LEDs, Blättern, Anzeigeebene, Summer ab / Test) + simulierte BMZ + eigenes WLAN |
| **Display 2** | **FBF** | Feuerwehr-Bedienfeld nach DIN 14661 (Feuerwehrschlüssel, ÜE ab/prüfen, Akustik ab, Brandfallsteuerungen ab, BMZ rückstellen, Hausalarm-Hupen & Blitzleuchte) |
| **Handy / Tablet** | **Ausbilder-Steuerung** | Läuft direkt im Browser: Melder auslösen, Störungen setzen, Übungsszenarien starten/bauen und das Protokoll zur Nachbesprechung exportieren |

> [!CAUTION]
> **Nur für Ausbildungszwecke!** FATbox ist ein Trainingssimulator (orientiert an DIN 14661 und DIN 14662), kein Ersatz für echte Anlagen und darf niemals zur Branderkennung oder Alarmierung im Ernstfall eingesetzt werden. Alle Übungsobjekte sind erfunden bzw. anonymisiert. Details: [Haftungsausschluss & Hinweise](#haftungsausschluss--hinweise).

---

### So sieht es aus – die beiden Displays (FAT & FBF)

| FAT – Erstmeldung | FAT – weitere Meldungen | FBF – im Einsatz |
|:---:|:---:|:---:|
| ![FAT Erstmeldung](docs/img/fat_2_erstmeldung.png) | ![FAT Folgemeldung](docs/img/fat_4_folgemeldung.png) | ![FBF im Einsatz](docs/img/fbf_2_feuer_akustik_ab.png) |
| **FAT – Normalanzeige** | **FAT – Anzeigeebene Störung** | **FBF – abgeschlossen** |
| ![FAT Normal](docs/img/fat_1_normal.png) | ![FAT Störung](docs/img/fat_5_stoerung.png) | ![FBF gesperrt](docs/img/fbf_1_gesperrt.png) |

### So sieht es aus – Ausbilder-Oberfläche am Smartphone

| 1. Live-Spiegel von FAT & FBF | 2. Melder suchen & auslösen | 3. Fertige Szenarien starten |
|:---:|:---:|:---:|
| <img src="docs/img/web_0_live.png" width="245" alt="Live-Ansicht"> | <img src="docs/img/web_1_melder.png" width="245" alt="Melder-Tab"> | <img src="docs/img/web_2_szenarien.png" width="245" alt="Szenarien-Tab"> |
| **4. Szenarien-Baukasten (ohne Code)** | **5. Protokoll mit Einsatzzeiten** | **6. Vorlagen & eigene Profile** |
| <img src="docs/img/web_6_baukasten.png" width="245" alt="Szenarien-Baukasten"> | <img src="docs/img/web_4_protokoll.png" width="245" alt="Protokoll-Tab"> | <img src="docs/img/web_5_konfig.png" width="245" alt="Konfig-Tab"> |

*(Alle Bilder stammen direkt aus dem eingebauten PC-Simulator der aktuellen Version `v1.4.0`.)*

> [!TIP]
> **Ausbilder-Zeile ausblenden:** Die unterste Zeile am FAT mit WLAN-Name, IP-Adresse und Funkstatus (auf den Bildern oben zu sehen) ist nur für den Ausbilder gedacht. Für eine realistische Übung lässt sie sich ausblenden: in der Ausbilder-Oberfläche im Tab **Live** den Haken **WLAN/Funk-Zeile am FAT** entfernen (oder dauerhaft unter **Konfig → Schnell-Einstellungen** bzw. per `"ausbilderZeile": false` im Konfig-JSON).

---

## Inhalt

**Teil 1 – Für Einsteiger & Ausbilder (ohne Vorkenntnisse)**
1. [Was brauche ich? (Einkaufsliste)](#1-was-brauche-ich-einkaufsliste)
2. [Schnellstart in 3 Schritten (ohne Software-Installation)](#2-schnellstart-in-3-schritten-ohne-software-installation)
3. [Bedienung im Übungsbetrieb](#3-bedienung-im-übungsbetrieb)
4. [Eingebaute Übungsobjekte & eigene Szenarien erstellen](#4-eingebaute-übungsobjekte--eigene-szenarien-erstellen)
5. [Schnelle Hilfe & häufige Fragen (FAQ)](#5-schnelle-hilfe--häufige-fragen-faq)

**Teil 2 – Für Fortgeschrittene, Bastler & Entwickler**
6. [Flashen & Anpassen über PlatformIO (4 Varianten)](#6-flashen--anpassen-über-platformio-4-varianten)
7. [JSON-Konfigurationsformat & alle 13 Szenario-Aktionen](#7-json-konfigurationsformat--alle-13-szenario-aktionen)
8. [Unter der Haube: Architektur, Pins, Funkprotokoll & Web-API](#8-unter-der-haube-architektur-pins-funkprotokoll--web-api)
9. [PC-Simulator, Web-Flasher & Projektstruktur](#9-pc-simulator-web-flasher--projektstruktur)
10. [Versionshistorie, Lizenz & Haftungsausschluss](#10-versionshistorie-lizenz--haftungsausschluss)

---

# Teil 1 – Für Einsteiger & Ausbilder

Du brauchst **keine Programmierkenntnisse** und musst **keine Entwicklungsumgebung installieren**, um eine FATbox betriebsbereit zu machen.

## 1. Was brauche ich? (Einkaufsliste)

| Teil | Stück | Worauf achten? |
|------|:-----:|----------------|
| **2,8″-ESP32-Display („Cheap Yellow Display / CYD“)** | **2×** | Modell **ESP32-2432S028R** (mit resistivem Touch). Es gibt zwei verbreitete Platinen-Varianten:<br>• **1× Micro-USB-Buchse** → Standard-Variante (*ILI9341*)<br>• **2× USB-Buchsen** (Micro-USB + USB-C, oft „CYD2USB“) → meist *ST7789*-Treiber |
| **Mini-Lautsprecher 8 Ω (0,5–2 W)** *(optional)* | **2×** | Am besten fertig mit kleinem **JST 1,25 mm 2-Pin-Stecker** kaufen – dann wird er einfach an der Buchse **SPEAK** auf der Rückseite eingesteckt (**kein Löten**). Display 1 spielt den FAT-Summer, Display 2 die Hausalarm-Hupen. |
| **USB-Netzteil oder Powerbank** | **2×** | Für den mobilen Übungsbetrieb ohne Steckdose reichen zwei kleine USB-Powerbanks. |
| **USB-Datenkabel** *(für das einmalige Bespielen am PC)* | **1×** | Wichtig: Ein echtes **Datenkabel** verwenden (viele beigelegte Kabel von Powerbanks können nur laden!). |

> [!NOTE]
> **Alles in einer Box mit Akku:** Für eine mobile FATbox gibt es ein [3D-druckbares Gehäuse](gehaeuse/) (230 × 120 × 28 mm) für beide Displays, zwei Lautsprecher, einen Li-Ionen-Akku und ein USB-C-Lade-/Boostmodul. Die **komplette Teileliste (BOM)** mit Schrauben, Druck- und Lötanleitung steht in [`gehaeuse/README.md`](gehaeuse/README.md).

> [!TIP]
> Beide Displays funken direkt über **ESP-NOW** miteinander. Du brauchst im Einsatz **kein Gebäude-WLAN**, keinen Router und keine SIM-Karte.

---

## 2. Schnellstart in 3 Schritten (ohne Software-Installation)

### Schritt 1: Firmware direkt im Browser aufspielen (Web-Flasher)

Am einfachsten spielst du die Software mit **Google Chrome** oder **Microsoft Edge** (Windows, macOS oder Linux) direkt per USB-Kabel auf:

1. Öffne die **[FATbox Web-Flasher-Seite](https://lukemaster94.github.io/FATbox/)** *(siehe Hinweis unten, falls die Seite noch nicht erreichbar ist)*.
2. Schließe das **erste Display** per USB-Datenkabel an den PC an.
3. Wähle **CYD 1: FAT + Zentrale + Web-UI** sowie die passende **Display-Variante** (`Standard-CYD ILI9341` bei 1× Micro-USB, sonst ggf. `ST7789`).
4. Klicke auf **Jetzt flashen** und wähle im Browser-Popup den seriellen Port (z. B. `USB-SERIAL CH340` oder `CP2102`).
5. Schließe danach das **zweite Display** an, wähle **CYD 2: Feuerwehr-Bedienfeld (FBF)** samt Display-Variante und flashe es ebenfalls. *(Standardmäßig startet das FAT normal und das FBF 180° gedreht fürs Gehäuse – bei Bedarf lässt sich die Bildlage direkt beim Start am Display umschalten.)*

<p align="center">
  <img src="docs/img/web_flasher.png" width="660" alt="FATbox Web-Flasher im Browser">
</p>

> [!NOTE]
> **Tipp für spätere Updates:** Lasse im Installationsdialog den Haken *„Erase device / Gerät löschen“* **aus** – dann bleiben deine Touch-Kalibrierung, dein WLAN-Passwort und selbst gespeicherte Übungsobjekte erhalten. Nur bei einem fabrikneuen Board empfiehlt sich einmaliges Löschen.
>
> **Ohne Browser-Flasher:** Unter [Releases](https://github.com/Lukemaster94/FATbox/releases/latest) gibt es für jede Version fertige Komplett-Dateien (`FATbox-<Version>-FAT-ILI9341.bin` usw.), die sich mit `esptool.py --chip esp32 write_flash 0x0 <Datei>` ab Adresse `0x0` aufspielen lassen, sowie die Druckdateien fürs Gehäuse als ZIP.

> **Falls der Online-Link noch nicht aktiv ist (z. B. in deinem eigenen Fork):** Einmalig *Settings → Pages → Build and deployment → Source: GitHub Actions* einstellen (bei privaten Repositories setzt GitHub Pages GitHub Pro voraus). Alternativ kannst du in [GitHub Actions](https://github.com/Lukemaster94/fatbox/actions) beim letzten Lauf das fertige Paket **`fatbox-webflasher`** herunterladen, entpacken und im Ordner per `python3 -m http.server 8000` lokal auf `http://localhost:8000` öffnen.

### Schritt 2: Einschalten, kalibrieren & Funktest

1. Beide Displays mit Strom versorgen. Nach dem Startbild erscheinen FAT und FBF – das FBF zeigt oben rechts grün **in Betrieb**, sobald es die Zentrale empfängt (dauert meist unter 2 Sekunden).
2. **Touch, Farben & Bildlage einstellen (beim ersten Start empfohlen):** Tippe während des roten Startbildschirms kurz auf das Display (oder drücke die `BOOT`-Taste):
   1. **Touch-Kreuz:** Tippe nacheinander auf die beiden gelben Kreuze.
   2. **Farbtest:** Siehst du oben schwarzen Hintergrund, links **grün** und rechts **rot**? Tippe **JA** – oder **NEIN**, falls die Farben vertauscht sind.
   3. **Bildlage (Drehung):** Steht der Text aufrecht? Tippe **JA** – oder **DREHEN (180 Grad)**, falls das Display kopfüber im Gehäuse steckt (die Touch-Kalibrierung wird dabei automatisch mitgedreht). Alle drei Einstellungen bleiben dauerhaft im Gerät gespeichert.

<p align="center">
  <img src="docs/img/fat_6_anzeigentest.png" width="260" alt="FAT Anzeigentest">
</p>

*(Die Taste **Summer ab / Test** am FAT ≥ 5 s gedrückt halten startet den gewohnten Anzeigentest für LCD, alle LEDs und Summer.)*

### Schritt 3: Handy verbinden & erste Übung starten

1. Öffne am Smartphone oder Tablet die WLAN-Einstellungen und verbinde dich mit **`FATbox-XXXX`** (Standard-Passwort: **`feuerwehr112`** – das steht öffentlich in dieser Anleitung, also bei Einsätzen außerhalb der Wache ändern, siehe [Abschnitt 4](#4-eingebaute-übungsobjekte--eigene-szenarien-erstellen)).
2. Die Ausbilder-Oberfläche öffnet sich meist automatisch (Captive Portal). Falls nicht: im Browser **`http://192.168.4.1`** oder **`http://fatbox.local`** eingeben.
   *(Tipp bei Android/iOS: Wenn die Seite nicht lädt, kurz „Mobile Daten“ ausschalten oder den Hinweis „Mit diesem WLAN verbunden bleiben“ bestätigen.)*
3. Sobald die Seite geöffnet ist, übernimmt die FATbox automatisch die genaue Uhrzeit deines Handys.
4. Wähle im Tab **Szenarien** ein Beispiel (z. B. *Küchenbrand Küche/Forschung* oder *Täuschungsalarm Sekretariat*) und tippe auf **Start** – schon läuft die Übung auf beiden Displays.

---

## 3. Bedienung im Übungsbetrieb

### FAT – Feuerwehr-Anzeigetableau (Display 1, nach DIN 14662)

- **LCD-Anzeige (4 × 20 Zeichen):** Oben steht immer die zeitlich **erste** Meldung, unten die **letzte** Meldung, jeweils zweizeilig: Meldergruppe/Melder + Typ (`RM`, `WM`, `FM`, `HFM`, `LA`) + `Feuer` sowie darunter der Einbauort (Zeile 2 lässt sich in den Einstellungen zwischen Meldertext und Gruppentext umschalten). Im Ruhezustand siehst du Objektname, Datum/Uhrzeit und einen laufenden Unterstrich als Lebenszeichen.
- **Sammel-LEDs** *Betrieb* (grün), *Alarm* (rot), *Störung* (gelb), *Abschaltung* (gelb):
  - **Dauerlicht** = Diese Ebene wird gerade im LCD angezeigt.
  - **Blinkend** = Es liegen Meldungen auf einer anderen Ebene vor (z. B. eine Störung während ein Brand ansteht, oder eine Störung im Normalbetrieb).
- **weitere Meldungen ▲ / ▼:** Blättert durch die oberen Meldungen. Die zuletzt eingelaufene Meldung bleibt dabei unten fest stehen. Die gelbe LED in der Taste zeigt an, dass es in dieser Richtung noch weitere Meldungen gibt.
- **Anzeigeebene:** Schaltet zwischen *Alarm*, *Störung* und *Abschaltung* um (sofern Störungen oder Abschaltungen anliegen). **Wichtig für die Ausbildung:** Störungen und Abschaltungen stehen wie in echt **nicht** automatisch im Display – erst die blinkende gelbe LED und ein Druck auf *Anzeigeebene* zeigen sie an!
- **Summer ab / Test:**
  - **Kurz tippen** = Summer quittieren (bei jeder Folgemeldung ertönt der Summer erneut).
  - **≥ 5 s gedrückt halten** = Anzeigentest (alle LCD-Blöcke, alle LEDs am FAT **und** FBF, sowie Summer).
- **Automatismen:** Nach **30 s** ohne Bedienung springt das FAT selbstständig wieder auf erste/letzte Meldung bzw. in die Alarmebene zurück. Die LCD-Beleuchtung geht **10 s** nach Bedienung/Ereignis wieder aus, bleibt bei anstehendem Brandmeldezustand aber dauerhaft an.
- **Ausbilder-Fußzeile (ganz unten):** Zeigt WLAN-Name, IP (`192.168.4.1`) sowie Funkstatus zum FBF. Im Tab *Live* lässt sich diese Zeile per Haken **WLAN/Funk-Zeile am FAT** für eine noch authentischere Prüfung komplett ausblenden.

### FBF – Feuerwehr-Bedienfeld (Display 2, nach DIN 14661)

- **Feuerwehrschlüssel:** Das Bedienfeld ist im Normalzustand gesperrt. Erst wenn die Taste **Feuerwehrschlüssel** **1 Sekunde** gehalten wird, schließt es auf (Balken oben wechselt auf *Bedienfeld aufgeschlossen*). Über `fbfSchluessel: false` lässt sich die Sperre für Schnellübungen abschalten.
- **Status-LEDs oben:** *Bedienfeld in Betrieb* (grün), *Übertragungseinrichtung ausgelöst* (rot) und *Löschanlage ausgelöst* (rot).
- **Blitzleuchte (Rückseite des FBF):** Die RGB-LED auf der Rückseite blitzt wie die Blitzleuchte am Feuerwehr-Schlüsseldepot (FSD), solange die ÜE ausgelöst ist – beim Lampentest bleibt sie realistisch aus.
- **Rastende Schalter mit gelber LED:**
  - *ÜE ab* – verhindert Weiterleitung / Auslösung der Übertragungseinrichtung (auf *ÜE prüfen* gesperrt).
  - *Akustische Signale ab* – stellt die Hausalarm-Hupen am FBF ab. **Praxisdetail:** Der Schalter bleibt eingerastet; läuft eine **Folgemeldung** ein, lösen die Hupen trotzdem erneut aus (zum erneuten Abstellen muss der Trupp den Schalter lösen und wieder drücken).
  - *Brandfallsteuerungen ab* – schaltet die simulierten Brandfallsteuerungen (Aufzüge, Lüftung, Türen) ab; wirkt wie beim Vorbild nur außerhalb des Brandmeldezustands.
  - **Achtung vor dem Rückstellen:** Wie beim echten FBF bleiben die rastenden Schalter beim Drücken von *BMZ rückstellen* eingerastet – die Feuerwehr muss sie selbst wieder zurücknehmen.
- **Taster:**
  - *ÜE prüfen* – sendet einen ca. **4 s** langen Prüfimpuls (sofern *ÜE ab* nicht aktiv ist).
  - *BMZ rückstellen* – setzt Brandmeldungen, ÜE und Löschanlage zurück. Die rote LED in der Taste zeigt den Brandmeldezustand an: Wird am FBF zurückgestellt, erlischt sie sofort; stellt stattdessen der *Betreiber an der BMZ* zurück, leuchtet die rote LED **15 Minuten** lang nach (damit die anrückende Feuerwehr erkennt, dass bereits ein Alarm stattfand).

### Realistisches Anlagenverhalten im Überblick

| Situation | Reaktion von FAT, FBF & Zentrale |
|-----------|------------------------------------|
| **Automatischer Melder (`RM`, `WM`, `FM`)** | Brandmeldung am FAT, FAT-Summer, Hupen am FBF (sofern nicht abgestellt), Brandfallsteuerungen, rote LED *BMZ rückstellen*. **Nachtbetrieb (`erkundungszeit = 0`)**: ÜE löst sofort aus. **Tagbetrieb (`erkundungszeit > 0`)**: Erkundungs-Countdown läuft zuerst sichtbar in der Web-UI; erst nach Ablauf löst die ÜE aus. |
| **Handfeuermelder (`HFM`), Löschanlage (`LA`) oder Folgemeldung** | Übersteuert eine laufende Erkundungszeit sofort → **ÜE löst umgehend aus**. Typ `LA` aktiviert zusätzlich die rote LED *Löschanlage ausgelöst*. |
| **Folgemeldung** | FAT-Summer und FBF-Hupen (auch wenn *Akustik ab* eingerastet war) starten erneut. |
| **Rauch steht noch an / HFM nicht zurückgesetzt** | Nach *BMZ rückstellen* ist kurz Ruhe – nach ca. **8 s** lösen die noch aktiven Melder **erneut** aus, bis der Ausbilder sie am Einsatzort (im *Melder*-Tab) beruhigt hat. |
| **Abgeschaltete Meldergruppe** | Eine Auslösung erzeugt keine Brandmeldung und keine ÜE (wird aber für die Auswertung im Ausbilder-Protokoll vermerkt). |

### Die Ausbilder-Weboberfläche im Detail

<p align="center">
  <img src="docs/img/web_3_bedienung.png" width="235" alt="Kopfleiste mit Ton-Popover und Zentralenstörungen">
</p>

- **Immer sichtbare Kopfleiste:** Zeigt Objektname, Firmware-Version (z. B. `v1.4.0`), ob das FBF verbunden bzw. aufgeschlossen ist, Uhrzeit und den **1-Tap-Ton-Button** (Alles stumm, FAT-Summer oder FBF-Hupen getrennt stummschalten, gemeinsame Lautstärke 0–100 %).
- **Laufendes Szenario (Szenario-Leiste):** Sobald ein Szenario startet, erscheint oben auf allen Tabs eine Steuerleiste mit Fortschrittsbalken, Countdown bis zum nächsten Schritt, **Pause / Weiter**, **Schritt vorziehen** (`⏭ Schritt`) und **Stopp**.
- **Tab `Live`:**
  - Bedienbarer **FAT-Spiegel** (Tasten `▲`, `▼`, `Anzeigeebene`, `Summer ab`, `Lampentest FAT + FBF`, Haken `WLAN/Funk-Zeile am FAT`).
  - Bedienbarer **FBF-Spiegel** mit sichtbarem Schlüsselsperr-Status (*Tasten werden am FBF gesperrt, solange abgeschlossen; Bedienungen erscheinen als „FBF per Web“ im Protokoll*).
  - **Brandmelderzentrale (Betreiber & Störungen):** *An der BMZ rückstellen* (löst 15-min-Nachleuchten am FBF aus), *Kaltstart (Normalzustand)*, Dropdown **ÜE-Ansteuerung** (*Nachtbetrieb* oder *Tagbetrieb 30–300 s* inkl. Live-Countdown & **ÜE sofort auslösen**) und aufklappbare Zentralenstörungen (*Netzausfall*, *Akku tief*, *Erdschluss*, *ÜE Störung*).
- **Tab `Melder`:** Volltextsuche über Raum, Meldergruppe und Laufkarte, Schnellfilter (*Alle*, *Aktiv*, *HFM*, *EG*, *OG*, *ZD*), Haken *„Rauch steht weiter an / HFM eingerastet“* für das nächste Auslösen, 1-Tap-Knopf *Beruhigen* sowie Gruppenschalter für *Störung* und *Abschalten*.
- **Tab `Szenarien`:** Übersicht aller Übungsabläufe mit aufklappbarer Zeitlinie (`0:00`, `1:00` …) + Button **`+ Neues Szenario`** und **`✎ Bearbeiten`** für den visuellen Szenarien-Baukasten.
- **Tab `Protokoll`:** Farbig sortiertes Einsatzprotokoll (*Alarme*, *Trupp FAT/FBF*, *Störungen*), automatische **relative Einsatzzeiten (`+0:00`, `+1:00` … ab Erstmeldung)** sowie **Textdatei-Download (`.txt`)** für die Nachbesprechung.
- **Tab `Konfig`:**
  - **Objekt-Vorlagen & eigene Profile:** 4 eingebaute Objekte direkt offline laden + bis zu **6 eigene Objekte** dauerhaft auf dem Display speichern/laden/löschen.
  - **Schnell-Einstellungen:** Objektname, Adresse, Standard-Lautstärke, FBF-Schlüsselpflicht, FAT-Zeile 2 (Melder-/Gruppentext), WLAN/Funk-Zeile am FAT, Tag-/Nachtbetrieb, Web-PIN (schützt alle Schreibbefehle, Zuschauer sehen live weiter ohne PIN) und WLAN-Zugangsdaten.
  - **Meldergruppen-Editor (ohne JSON):** Gruppen und Melder-Einbauorte mit Live-**20-Zeichen-Zähler** bearbeiten.
  - **Experten-Editor:** JSON-Export/Import (`.json`) sowie eingeklappter Roh-JSON-Editor mit **Prüfen & Formatieren** und **Standard wiederherstellen**.

---

## 4. Eingebaute Übungsobjekte & eigene Szenarien erstellen

### 4 komplette Objekte direkt an Bord (auch ohne Internet ladbar)

| Objekt | Fokus / Besonderheiten | Umfang | Dateipfad |
|--------|------------------------|--------|-----------|
| **Schule am Lindenhof** *(Standard)* | Schulgebäude mit Klassenräumen, Fluren, Zwischendecken (`ZD`), Küche/Forschung, Werkraum, Technik 1.3 und Handfeuermeldern | 50 MG · 12 Szenarien | eingebaut |
| **Seniorenzentrum St. Elisabeth** | Pflegeheim, Nachtbetrieb: 3 Wohnbereiche mit Zwischendecken, Demenzstation, Küche, Treppenräume, Wäscherei, Aufzugsschächte, Lüftungskanäle, HFM je Geschoss | 24 MG · 11 Szenarien | [pflegeheim_st_elisabeth.json](examples/pflegeheim_st_elisabeth.json) |
| **Rhein-Neckar Logistik GmbH** | Tagbetrieb (Erkundung 180 s): Hochregal mit 3 Gassen und Lichtschranken, **3 Sprinklergruppen (`LA`)**, Sprinklerzentrale (`SO`), Tiefkühllager mit Ansaugrauchmeldern, Serverraum mit Doppelboden und Gaslöschung (`LA`), Gefahrstofflager (`FM`), Werkstatt, Trafostation | 25 MG · 11 Szenarien | [logistik_rhein_neckar.json](examples/logistik_rhein_neckar.json) |
| **Parkhotel Kurpfalz** | Tagbetrieb (Erkundung 120 s): Großküche mit Abluftkanal, Festsaal mit Zwischendecke, Tagungsräume, 3 Zimmeretagen, Wellness, **Tiefgarage / E-Wallbox mit Sprinkler**, Sprinklerzentrale | 25 MG · 11 Szenarien | [parkhotel_kurpfalz.json](examples/parkhotel_kurpfalz.json) |

<details>
<summary><b>Beispielhafte Lernziele der Szenarien (Schule am Lindenhof)</b></summary>

| Szenario | Lernziel für den Angriffstrupp |
|----------|----------------------------------|
| *Küchenbrand Küche/Forschung* / *Brandausbreitung Werkraum* | Erste vs. letzte Meldung lesen, mit *weitere Meldungen* blättern, Brandausbreitung (z. B. in die Zwischendecke) erkennen |
| *Täuschungsalarm Sekretariat* | Erkundung durchführen, Lage feststellen, sauber am FBF zurückstellen |
| *Handfeuermelder Eingang* / *Schwelbrand Technik 1.3* | Rückstellung gelingt erst dauerhaft, wenn vor Ort belüftet bzw. der HFM zurückgesetzt wurde (Ausbilder: *Beruhigen*) |
| *Betreiber hat schon zurückgestellt* | FAT ist leer, aber rote LED *BMZ rückstellen* am FBF leuchtet nach – trotzdem erkunden! |
| *ÜE ab wegen Bauarbeiten* | Gelbe LED *ÜE ab*: Brandmeldung vor Ort, aber keine automatische Weiterleitung |
| *Revision: abgeschaltete Gruppe* / *Störung und Brand* / *Netzausfall* | Störungen und Abschaltungen über *Anzeigeebene* abrufen und richtig einordnen |
| *Brand im BMZ-Raum* | Zentrale selbst betroffen – Anrücken zur BMZ absichern |

</details>

### Eigene Feuerwehrhäuser / Übungsobjekte anlegen (ohne JSON)

1. Öffne **Konfig → Schnell-Einstellungen**, trage euren eigenen **Objektnamen** und eine Adresse ein.
2. Klappe **Meldergruppen bearbeiten** auf: dort kannst du Gruppen hinzufügen/löschen, Typ (`RM`, `WM`, `FM`, `HFM`, `LA`, `SO`), Laufkartennummer (`LK`) und die Einbauorte festlegen (der Live-Zähler warnt gelb, falls ein Text länger als 20 LCD-Zeichen ist).
3. Wechsle in den Tab **Szenarien** und tippe auf **`+ Neues Szenario`** (oder bei einem vorhandenen Szenario auf **`✎`**):
   - Wähle pro Schritt die Minuten/Sekunden (`0:00`, `1:30` …), die **Aktion**, die **Meldergruppe** und den **Melder** bequem aus Listen mit Klartextnamen.
4. Öffne wieder **Konfig → Eigene Profile auf der FATbox**, gib einen Namen ein (z. B. *Gerätehaus Übung*) und tippe auf **Aktuelles speichern**. So passen bis zu **6 verschiedene Objekte** dauerhaft in den Flash-Speicher der FATbox.

> [!IMPORTANT]
> **WLAN-Passwort anpassen:** Wenn ihr die FATbox außerhalb der Wache oder bei öffentlichen Veranstaltungen einsetzt, ändert unter **Konfig → Schnell-Einstellungen** das Standard-WLAN-Passwort `feuerwehr112` (mindestens 8 Zeichen; Änderungen am WLAN werden nach „FATbox neu starten“ wirksam) und vergebt bei Bedarf zusätzlich eine **Web-PIN**, damit Übungsteilnehmer nicht versehentlich Melder verstellen können.

---

## 5. Schnelle Hilfe & häufige Fragen (FAQ)

| Problem | Ursache & einfache Lösung |
|---------|---------------------------|
| **Web-Flasher findet keinen USB-Port / Verbindung hängt** | Oft wird ein reines **Ladekabel** ohne Datenadern verwendet → anderes USB-Kabel testen. Bleibt der Verbindungsaufbau bei *Connecting…* stehen: die kleine **BOOT**-Taste am CYD gedrückt halten, bis *Installing* startet (unter Windows ggf. einmal CH340/CP2102-USB-Treiber installieren). |
| **Touch reagiert daneben** | Beim roten Startbildschirm tippen (oder `BOOT`-Taste drücken) → die 2 Kreuze neu kalibrieren. |
| **Farben sind verdreht (weißer Hintergrund, grün/rot vertauscht)** | Ebenfalls beim Startbild tippen → kalibrieren → beim anschließenden Farbtest auf **NEIN** tippen (wird dauerhaft gespeichert). |
| **Display-Bild steht auf dem Kopf** | Beim roten Startbild berühren (oder `BOOT`-Taste drücken) → Kalibrierung & Farbtest bestätigen → bei „Bildlage“ auf **DREHEN (180 Grad)** und dann **JA** tippen (dauerhaft gespeichert, **kein** Neu-Flashen nötig). |
| **Bild komplett gestört / Streifen / halbes Bild** | Es ist ein neueres **CYD2USB** mit ST7789-Display → im Web-Flasher auf **`ST7789 (meist CYD2USB)`** umstellen (`fat_st7789` / `fbf_st7789`). |
| **FBF zeigt „Warte auf BMZ K6“ / „KEINE BMZ“** | Läuft das FAT? Haben beide Displays Standard-Kanal/Netz-ID (wurde eins ggf. früher mit geänderten Flags gebaut)? |
| **Handy lädt die Ausbilder-Seite nicht** | Bei verbundenem WLAN `FATbox-XXXX` kurz die **mobilen Daten** am Smartphone ausschalten und `http://192.168.4.1` direkt im Browser öffnen. |
| **Kein Ton am Lautsprecher** | Lautsprecher richtig an der 2-poligen Buchse **SPEAK** eingesteckt? In der Web-Oberfläche oben rechts prüfen, ob „stumm“ aktiv ist und Lautstärke > 0 % steht. |
| **Leises Ticken im Lautsprecher in Ruhe** | Der Audio-Verstärker (`SC8002B`) auf dem CYD bleibt dauerhaft aktiv und fängt nahe WLAN-Pakete auf. Abhilfe beim Selbstbauen: Sendeleistung mit `-DFATBOX_TX_POWER=WIFI_POWER_13dBm` senken oder einen kleinen Widerstand (ca. 47–100 Ω) in eine der beiden Lautsprecherleitungen einfügen. |
| **Touch reagiert nach längerer Pause nicht sofort / startet neu** | Zu schwaches USB-Netzteil führt bei Funkspitzen zu Spannungsabfall (*Brownout* steht dann im Startbild). Stärkeres USB-Netzteil oder kürzeres Kabel testen. |

---
---

# Teil 2 – Für Fortgeschrittene, Bastler & Entwickler

## 6. Flashen & Anpassen über PlatformIO (4 Varianten)

Voraussetzung: [VS Code](https://code.visualstudio.com/) mit **PlatformIO IDE** oder die PlatformIO-CLI (`pio`).

```bash
# Standard-Build für CYD 1 (FAT + Zentrale) und CYD 2 (FBF im Gehäuse 180° gedreht)
pio run -e fat -t upload
pio run -e fbf -t upload

# Serielle Diagnose (Boot-Grund, Funkstatistik, Absturz-Backtraces, Web-Logs)
pio device monitor -e fat
```

### Die 4 Build-Umgebungen (`platformio.ini`)

| Umgebung | Rolle | Display-Treiber | Standard-Bildlage (`FATBOX_ROTATION`) | Einsatzfall |
|----------|-------|-----------------|------------------------------------------|-------------|
| `fat` | FAT + Zentrale | `ILI9341` | `1` (Normal) | Standard-CYD (1× Micro-USB) |
| `fat_st7789` | FAT + Zentrale | `ST7789` + Invertierung | `1` (Normal) | CYD2USB mit ST7789 |
| `fbf` | FBF | `ILI9341` | `3` (180° gedreht) | Standard-CYD (1× Micro-USB), passend fürs FBF-Gehäuse |
| `fbf_st7789` | FBF | `ST7789` + Invertierung | `3` (180° gedreht) | CYD2USB mit ST7789 |

*(Jede Umgebung lässt sich nach dem Flashen über das Start-Kalibriermenü dauerhaft auf `Normal` ↔ `180° gedreht` umschalten.)*

### Mehrere FATboxen im selben Raum & nützliche Compile-Flags

Wenn zwei oder mehr FATbox-Paare parallel ausgebildet werden sollen, benötigt jedes Paar eine eigene Netz-ID (`FATBOX_NET_ID`) und möglichst einen eigenen WLAN-/ESP-NOW-Kanal (`FATBOX_CHANNEL`, z. B. `1`, `6`, `11`). Diese Flags in [platformio.ini](platformio.ini) jeweils bei **beiden** Geräten eines Paares setzen:

```ini
build_flags =
    ${env:fat.build_flags}
    -DFATBOX_NET_ID=2
    -DFATBOX_CHANNEL=11
```

Weitere Compile-Optionen in `src/common/fatbox.h` / `src/common/fatbox.cpp`:
- `-DFATBOX_TX_POWER=WIFI_POWER_13dBm` (Standard: `WIFI_POWER_19_5dBm` – nützlich gegen Brownouts an schwachen USB-Ports oder gegen leichtes Lautsprecher-Ticken).
- `-DFATBOX_ROTATION=1` oder `3` (Standard-Einbaulage, solange im Start-Kalibriermenü unter NVS-Key `rot` noch nichts abweichendes gewählt wurde; Touch-Kalibrierung wird beim Wechsel automatisch über `crot` umgerechnet).
- `-DFATBOX_GAMMA_FIX=0` (schaltet den ILI9341-Kontrast-/Gamma-Fix in `Screen::applyGamma()` bei Bedarf ab).

---

## 7. JSON-Konfigurationsformat & alle 13 Szenario-Aktionen

Neben den visuellen Baukästen lassen sich Anlagen auch komplett per `.json`-Datei (Import/Export im Tab *Konfig*) verwalten. Minimalbeispiel:

```json
{
  "objekt": "Musterfirma GmbH",
  "adresse": "Industriestr. 5, 12345 Musterstadt",
  "wlan": { "ssid": "", "passwort": "feuerwehr112" },
  "einstellungen": {
    "lautstaerke": 60,
    "fbfSchluessel": true,
    "fatText": "melder",
    "ausbilderZeile": true,
    "erkundungszeit": 0,
    "webPin": ""
  },
  "gruppen": [
    { "mg": 1, "text": "EG Lager",       "typ": "RM",  "lk": 1, "melder": 4 },
    { "mg": 2, "text": "EG Treppenhaus", "typ": "HFM", "lk": 1, "melder": ["HFM Eingang", "HFM Ausgang Hof"] },
    { "mg": 3, "text": "UG Sprinkler",   "typ": "LA",  "lk": 2, "melder": 1 }
  ],
  "szenarien": [
    {
      "name": "Brand Lager",
      "beschreibung": "Ausbreitung im Lager",
      "schritte": [
        { "t": 0,  "aktion": "alarm", "mg": 1, "m": 2 },
        { "t": 60, "aktion": "alarm", "mg": 1, "m": 3, "bleibt": true }
      ]
    }
  ]
}
```

<details>
<summary><b>Vollständige JSON-Referenz: <code>wlan</code>, <code>einstellungen</code>, <code>gruppen</code> &amp; Validierung</b></summary>

| Bereich | Feld | Standard / Wertebereich | Bedeutung |
|---------|------|-------------------------|-----------|
| Stamm | `objekt` | `"Übungsobjekt"` | Objektname (auch auf FAT-Ruhebildschirm & im Web-Header) |
| Stamm | `adresse` | `""` | Objektadresse für die Konfig-Maske |
| `wlan` | `ssid` | `""` | Leer = automatisch `FATbox-XXXX` (letzte 2 Bytes der MAC) |
| `wlan` | `passwort` | `"feuerwehr112"` | ≥ 8 Zeichen für WPA2; < 8 Zeichen = offener Access Point |
| `einstellungen` | `lautstaerke` | `60` (`0..100`) | Startlautstärke von FAT-Summer und FBF-Hupe |
| `einstellungen` | `fbfSchluessel` | `true` | `true` = Bedienfeld muss mit Schlüssel-Taste (1 s) aufgeschlossen werden |
| `einstellungen` | `fatText` | `"melder"` (`"melder"` \| `"gruppe"`) | Zeile 2 am FAT: individueller Melder-Einbauort oder Gruppenname |
| `einstellungen` | `ausbilderZeile` | `true` | Untere WLAN-/Funk-Diagnosezeile am FAT-Display ein/aus |
| `einstellungen` | `erkundungszeit` | `0` (`0..600` s) | `0` = Nachtbetrieb (ÜE sofort); `> 0` = Tagbetrieb mit Verzögerung bis ÜE |
| `einstellungen` | `webPin` | `""` | Optionale PIN (HTTP-Header `X-Pin`) für alle Schreibzugriffe |
| `gruppen[]` | `mg` | `1..9999` (max. 99 Gruppen) | Eindeutige Meldergruppen-Nummer |
| `gruppen[]` | `text` | max. 20 LCD-Zeichen | Gruppentext (Umlaute werden sauber nach UTF-8/LCD abgebildet) |
| `gruppen[]` | `typ` | `RM`, `WM`, `FM`, `HFM`, `LA`, `SO` | Meldertyp (Aliase wie `DKM`/`SPR` werden ebenfalls geparst) |
| `gruppen[]` | `lk` | `0..9999` | Laufkartennummer |
| `gruppen[]` | `melder` | `1..64` oder `["Text", ...]` | Melderanzahl oder Liste mit Einbauorten (max. 64 Melder/Gruppe) |

Beim Speichern über `/api/config` oder den Editor validiert [`Bmz::applyConfig()`](src/fat/bmz.cpp#L273) alle Gruppen, doppelten `mg`-Nummern, Grenzen und sämtliche Szenario-Verweise; bei Fehlern bleibt die laufende Konfiguration unangetastet.

</details>

<details>
<summary><b>Alle 13 unterstützten Szenario-Aktionen (<code>szenarien[].schritte[]</code>)</b></summary>

| `aktion` | Pflichtfelder | Optional | Wirkung |
|----------|---------------|----------|---------|
| `alarm` | `t`, `mg`, `m` | `bleibt` (`true`) | Löst Melder `mg/m` als Brandmeldung aus |
| `loeschanlage` | `t`, `mg`, `m` | `bleibt` (`true`) | Löst Auslösung inkl. Löschanlage aus |
| `melder_aus` | `t`, `mg` | `m` (`0` = ganze Gruppe) | Melder sieht keinen Rauch mehr / wird belüftet |
| `stoerung` | `t`, `mg` | – | Setzt Gruppenstörung |
| `stoerung_aus` | `t`, `mg` | – | Hebt Gruppenstörung auf |
| `abschalten` | `t`, `mg` | – | Schaltet Gruppe ab (verwirft auch geplante Wiederauslösungen) |
| `einschalten` | `t`, `mg` | – | Schaltet Gruppe wieder ein |
| `systemstoerung` | `t`, `text` | – | Löst Zentralenstörung aus (max. 20 Zeichen am LCD) |
| `systemstoerung_aus` | `t`, `text` | – | Hebt benannte Zentralenstörung auf |
| `rueckstellen` | `t` | – | Betreiber stellt direkt an der BMZ zurück (15 min Nachleuchten am FBF) |
| `ue_ab` | `t` | `an` (`true`) | Schaltet ÜE an der BMZ ein/ab |
| `akustik_ab` | `t` | `an` (`true`) | Schaltet Akustik an der BMZ ein/ab |
| `bfs_ab` | `t` | `an` (`true`) | Schaltet Brandfallsteuerungen an der BMZ ein/ab |

</details>

---

## 8. Unter der Haube: Architektur, Pins, Funkprotokoll & Web-API

```mermaid
flowchart LR
  WEB["Smartphone-Browser<br/>(Web-UI, Polling + Delta-Log)"] <-->|"WLAN AP FATbox-XXXX<br/>http://192.168.4.1"| AP["CYD 1: FAT + BMZ<br/>WiFi AP + WebServer + LittleFS"]
  AP -->|"ESP-NOW PKT_STATE (250 ms)<br/>LEDs · Flags · Lautstärke · ackSeq"| FBF["CYD 2: FBF<br/>DIN 14661 + DIN 33404 Hupe"]
  FBF -->|"ESP-NOW PKT_CMD / PKT_HELLO (500 ms)<br/>Tastendrücke · Schlüsselstatus"| AP
```

<details>
<summary><b>Hardware-Pinbelegung am CYD (ESP32-2432S028R)</b></summary>

| Signal / Baugruppe | GPIO(s) / Schnittstelle | Hinweise |
|--------------------|-------------------------|----------|
| Display (SPI HSPI) | `MOSI=13`, `MISO=12`, `SCLK=14`, `CS=15`, `DC=2`, `RST=-1` | `TFT_eSPI` @ 55 MHz (`20 MHz` Read) |
| Hintergrundbeleuchtung (`TFT_BL`) | `GPIO 21` | `LEDC` Kanal `4`, **`20 kHz`** PWM (kein Übersprechen in Audio) |
| Touch-Controller (`XPT2046`, VSPI) | `CLK=25`, `MISO=39`, `MOSI=32`, `CS=33`, `IRQ=36` | Entprellt (`120 ms` Loslass-Fenster, Druckschwelle `z >= 300`) |
| Lautsprecher (`SPEAK`, `SC8002B`) | `GPIO 26` | `LEDC` Kanal `0` (10-Bit), `esp_timer` alle `5 ms`, `dacDisable(26)` |
| Rückseiten-RGB-LED (low-aktiv) | `R=4`, `G=16`, `B=17` | FAT: Alarm/Störung/Betrieb; FBF: Doppelblitz bei ÜE ausgelöst |
| `BOOT`-Taste | `GPIO 0` (`INPUT_PULLUP`) | Löst im Startfenster (`1,8 s`) Kalibrierung + Farbtest aus |

</details>

<details>
<summary><b>ESP-NOW-Funkprotokoll (<code>Proto::VERSION = 2</code>) &amp; Versionierung</b></summary>

Alle Funkpakete tragen einen 9-Byte-Header (`Proto::Header`: `magic = 0x42544146` „FATB“, `version = 2`, `netId`, `type`, `seq`) und nutzen unverschlüsselten ESP-NOW-Broadcast auf dem AP-Kanal (`FATBOX_CHANNEL`, Standard `6`, feste Sendeleistung ohne Kanalscan):

- **`PKT_STATE` (`StatePkt`, FAT → FBF):** alle `250 ms` sowie sofort bei Zustands- oder Befehlsquittung. Überträgt `leds` (10 Status-/Tasten-LED-Bits), `flags` (`HUPEN`, `HUPEN_STUMM`, `LAMPENTEST`, `SCHLUESSEL`), `volume`, `ackSeq` und `feuerAnzahl`.
- **`PKT_CMD` (`CmdPkt`, FBF → FAT):** bei FBF-Tastendruck; das FBF wiederholt den Befehl alle `120 ms` bis zur Quittierung durch `ackSeq == seq` (Timeout `2500 ms`).
- **`PKT_HELLO` (`HelloPkt`, FBF → FAT):** Lebenszeichen alle `500 ms` inkl. Schlüsselstellung (`aufgeschlossen`); Verbindung gilt nach `4000 ms` ohne Empfang als verloren.

**Wichtig bei Updates (`FATBOX_VERSION` vs. `Proto::VERSION`):**
- `FATBOX_VERSION` (z. B. `"1.4.0"`) ist die Firmware-Version für Startbildschirm, Web-Header, Crash-Bericht und Web-Flasher. Sie kommt beim Bauen automatisch aus dem Git-Tag (siehe [Versionen & Releases](#versionen--releases)).
- `Proto::VERSION` (`2`) wird nur hochgezählt, wenn sich das binäre ESP-NOW-Paketlayout ändert – solange es bei `2` bleibt, arbeiten FAT und FBF aus unterschiedlichen 1.2/1.3/1.4-Ständen kompatibel zusammen.

</details>

<details>
<summary><b>HTTP-/JSON-API &amp; Speicheraufteilung (<code>LittleFS</code>, <code>NVS</code>, Core-Dump)</b></summary>

Die Web-Oberfläche liegt als kompilierter `PROGMEM`-String (`INDEX_HTML`) in [src/fat/web_page.h](src/fat/web_page.h); Änderungen dort werden also erst nach einem Flash von `fat` sichtbar. Endpunkte in [src/fat/web.cpp](src/fat/web.cpp):

| Methode & Pfad | Funktion | PIN nötig (`X-Pin`)? |
|----------------|----------|----------------------|
| `GET /` · `GET /favicon.ico` | Web-App ausliefern / HTTP `204` (kein Redirect auf Captive Portal) | Nein |
| `GET /api/state?log=<n>` | Live-Zustand, FAT-LCD/LEDs, Countdown, Log-Delta inkl. `"s"`-Einsatzsekunden (~0,5 KB) | Nein |
| `GET /api/stamm` | Meldergruppen, Meldernamen & Szenarien (nur bei geändertem `configRev`) | Nein |
| `POST /api/cmd` | Live-Befehle (`alarm`, `ab`, `st`, `sys`, `fat`, `fbf`, `zeile`, `reset`, `ruhig`, `kaltstart`, `summerab`, `lampentest`, `szen*`, `erk`, `uesofort`, Ton, `zeit`) | Ja (außer erstmaliges `c=zeit`) |
| `GET/POST /api/config` · `POST /api/config/default` | Anlagen-JSON lesen, validiert in `/config.json` speichern bzw. auf Standard zurücksetzen | Ja |
| `GET/POST /api/profiles` | Eingebaute Vorlagen + bis zu 6 eigene `LittleFS`-Profile (`/profiles.json`, `/p0..p5.json`) | GET Nein / POST Ja |
| `POST /api/restart` | Neustart nach WLAN-Änderung (`ESP.restart()`) | Ja |

- **Partitionstabelle:** `min_spiffs.csv` (~1,9 MB App + SPIFFS-Partition für `LittleFS`). Vor `LittleFS.begin()` prüft `dateisystemPruefen()` auf inkompatible Werks-Superblöcke, damit frisch geflashte Boards nicht in eine Boot-Schleife geraten.
- **NVS (`Preferences` „fatbox“):** speichert Touch-Kalibrierung (`cx0..cy1`, `crot`), Farbinvertierung (`inv`) und gewählte Bildlage (`rot`) getrennt vom `LittleFS`.
- **Crash-Diagnose:** Bei Neustart nach Panic/Watchdog zeigt `zeigeAbsturz()` automatisch `PC`, `Cause`, `ELF`-Hash und Backtrace direkt auf dem Display an (inkl. `esp32_exception_decoder` in PlatformIO).

</details>

---

## 9. PC-Simulator, Web-Flasher & Projektstruktur

Damit Änderungen an FAT, FBF, BMZ und der Web-Oberfläche ohne Hardware getestet werden können, enthält `tools/sim/` einen vollständigen Host-Simulator: Er kompiliert den produktiven C++-Code (`src/common/fatbox.cpp`, `src/fat/bmz.cpp`, `src/fat/main.cpp`, `src/fbf/main.cpp`) gegen ein Software-Display mit den echten `TFT_eSPI`-Schriften, führt automatisierte Logik- und Template-Prüfungen aus und erstellt alle Display- und Smartphone-Screenshots (mit Playwright).

```bash
# Voraussetzung: g++, python3-pillow, einmalig: pio pkg install -e fat
# Optional für Web-Screenshots & JS-Check: npm install --no-save playwright && npx playwright install chromium
tools/sim/build.sh            # erzeugt PPM/PNG + prüft Web-UI nach docs/img
```

### Web-Flasher lokal bauen & GitHub Pages aktivieren

```bash
# Alle 4 Varianten bauen und statische Web-Flasher-Seite (ESP Web Tools) erzeugen
pio run -e fat -e fbf -e fat_st7789 -e fbf_st7789
python3 tools/flasher/build_flasher.py dist/flasher
python3 -m http.server 8000 --directory dist/flasher   # im Browser: http://localhost:8000
```

In GitHub Actions baut [`.github/workflows/ci.yml`](.github/workflows/ci.yml) bei jedem Push auf `main` automatisch den Simulator, alle 4 Firmware-Varianten sowie das Web-Flasher-Paket (Artefakt `fatbox-webflasher`), und veröffentlicht es bei aktiviertem GitHub Pages automatisch.

### Web-Version fürs Tablet (Prototyp)

Ohne CYDs üben: [`tools/web/`](tools/web) baut **dieselbe Firmware** von FAT und FBF mit [Emscripten](https://emscripten.org) als WebAssembly. Beide Displays laufen nebeneinander in einer Webseite (gedacht für ein Tablet im Querformat), die Funkverbindung verbindet die Seite direkt, der Ton kommt aus dem Tablet-Lautsprecher. Über **„Ausbilder ▸“** klappt die gewohnte Ausbilder-Oberfläche als Seitenleiste auf. Profile und Konfiguration bleiben im Browser gespeichert.

![Web-Version: FAT und FBF auf einer Seite, Ausbilder-Leiste aufgeklappt](docs/img/web_tablet.png)

```bash
# Voraussetzung: Emscripten (emcc) im PATH, einmalig: pio pkg install -e fat
tools/web/build.sh build/web
python3 -m http.server 8000 --directory build/web    # im Browser: http://localhost:8000
node tools/web/test.js build/web                     # Rauchtest mit Playwright
```

Die CI baut die Web-Version bei jedem Push und veröffentlicht sie auf `main` zusammen mit dem Web-Flasher unter `…/FATbox/app/`. Hinweise: Auf Tablets gibt es Ton erst nach dem Tippen auf „Übung starten“. Safari kann im Browser gespeicherte Daten nach längerer Nichtbenutzung löschen, eigene Objekte deshalb zusätzlich als JSON exportieren.

### Versionen & Releases

Die Firmware-Version kommt aus dem **Git-Tag**: `tools/pio_version.py` setzt `FATBOX_VERSION` bei jedem PlatformIO-Build über [`tools/fatbox_version.py`](tools/fatbox_version.py).

| Stand | Anzeige am Display / im Web |
|-------|-----------------------------|
| genau auf dem Tag `v1.4.0` | `v1.4.0` |
| 3 Commits nach `v1.4.0` (Testbuild) | `v1.4.0+3-1a2b3c4` |
| ohne Git (z. B. ZIP-Download) | Wert aus `src/common/fatbox.h` |

**Neues Release in 3 Schritten:**
1. `FATBOX_VERSION` in `src/common/fatbox.h` hochsetzen und im README einen Abschnitt `### Neu in <Version>` ergänzen (daraus entstehen die Release Notes).
2. Auf `main` zusammenführen.
3. Tag setzen und pushen: `git tag v1.4.1 && git push origin v1.4.1` – oder auf GitHub unter *Releases → Draft a new release* den neuen Tag `v1.4.1` (Ziel `main`) eintippen und *Publish release* klicken. Dateien und Release Notes ergänzt der Workflow nach ein paar Minuten selbst.

Der Workflow [`.github/workflows/release.yml`](.github/workflows/release.yml) prüft, dass Tag und `fatbox.h` übereinstimmen, baut alle 4 Varianten und legt das Release mit fertigen Komplett-Binaries (ab `0x0` flashbar), den Druckdateien als ZIP und `SHA256SUMS.txt` an.

### Projektstruktur

```text
platformio.ini        4 Build-Umgebungen (FAT/FBF × ILI9341/ST7789)
src/common/           Gemeinsamer Code: Pins, ESP-NOW-Protokoll, Display/Touch, Ton, RGB-LED
src/fat/main.cpp      FAT-Anzeige nach DIN 14662, Funk zur FBF, WLAN-Access-Point
src/fat/bmz.*         Simulierte BMZ: Melder, Tag/Nacht, Szenarien, Protokoll, Vorlagen/Profile
src/fat/vorlagen.h    Eingebaute Übungsobjekte im PROGMEM (Pflegeheim, Logistik, Hotel)
src/fat/web.*         Eingebetteter Webserver + komplette Ausbilder-Web-Oberfläche
src/fbf/main.cpp      FBF-Bedienfeld nach DIN 14661 + Blitzleuchte + Hausalarm-Hupen
examples/             Beispielobjekte als exportierbare .json-Dateien
tools/sim/            PC-Simulator, Unit-/Integrationsprüfungen und Playwright-Vorschau
tools/flasher/        Statische Web-Flasher-Oberfläche (ESP Web Tools) + Build-Skript
tools/web/            Web-Version: Firmware als WebAssembly, FAT + FBF auf einer Seite (Tablet)
tools/fatbox_version.py  Firmware-Version aus Git-Tag (+ tools/pio_version.py für PlatformIO)
tools/release/        Release Notes aus dem README (für .github/workflows/release.yml)
docs/img/             Alle aktuellen Hardware- und Smartphone-Screenshots
gehaeuse/             3D-Druckdateien (STL/3MF) für die mobile Box + Teileliste und Aufbauanleitung
```

---

## 10. Versionshistorie, Lizenz & Haftungsausschluss

### Neu in 1.4.0

- **Erstes öffentliches Release:** FATbox ist jetzt ein öffentliches Projekt mit Lizenz (PolyForm Noncommercial) und Haftungsausschluss. Alle mitgelieferten Objekte sind fiktiv bzw. anonymisiert, das Standardobjekt heißt *Schule am Lindenhof*.
- **Gehäuse v4 zum 3D-Drucken:** Frontplatte, Wanne und Stößel als STL und 3MF, mit Teileliste, Druckhinweisen und Lötanleitung für Akku, Schalter und Lademodul (siehe [`gehaeuse/`](gehaeuse/README.md)).
- **Eine Versionsnummer überall:** Startbild, Web-Oberfläche, Web-Flasher und Release kommen automatisch aus dem Git-Tag. Testbuilds zwischen zwei Releases zeigen zusätzlich den Commit (z. B. `v1.4.0+3-1a2b3c4`).
- **Fertige Downloads:** Jedes Release enthält Komplett-Binaries für FAT und FBF (ILI9341 und ST7789) und die Druckdateien als ZIP.
- **Funkprotokoll bleibt Version 2:** FAT und FBF mit 1.2/1.3 bleiben funkkompatibel.

### Neu in 1.3.2

- **Ausführlichere Beispielobjekte:** *Seniorenzentrum St. Elisabeth* (24 MG), *Rhein-Neckar Logistik GmbH* (25 MG) und *Parkhotel Kurpfalz* (25 MG) mit je 11 Szenarien, u. a. Zwischendecke, Doppelboden, Ansaugrauchmelder, Lichtschranken, mehrere Sprinklergruppen und Gaslöschanlage.
- **Aufgeräumt auf 4 Firmware-Varianten:** Die 4 doppelten Drehungs-Builds (`fat_rot`, `fbf_norm`, `fat_st7789_rot`, `fbf_st7789_norm`) entfernt – im Web-Flasher und in `platformio.ini` gibt es nur noch `fat`, `fbf`, `fat_st7789` und `fbf_st7789`, weil sich die Bildlage direkt am Display umstellen lässt.

### Neu in 1.3.1

- **Bildlage-Auswahl direkt am Display:** Im Start-/Kalibriermenü folgt nach den Touch-Kreuzen und dem Farbtest nun direkt die Frage zur **Bildlage** (*JA* / *DREHEN 180 Grad*). Die Drehung wird mitsamt gespiegelter Touch-Kalibrierung dauerhaft im NVS (`rot`) gespeichert – kein Neu-Flashen nötig.
- **FBF-Titelzeile:** Verbindungstext *„Warte auf BMZ K…“* / *„in Betrieb“* rechtsbündig ausgerichtet, damit auch zweistellige Kanäle sauber passen.

### Neu in 1.3

- **Überarbeitete Ausbilder-Weboberfläche:** Live-FAT mit echten Tasten, 1-Tap-Ton-Popover, Live-Szenario-Steuerleiste sowie Anzeige der Firmware-Version in der Kopfleiste.
- **Visuelle Baukästen:** Szenarien-Baukasten und Meldergruppen-Editor (mit Live-20-Zeichen-Zähler), eingeklappter JSON-Experten-Editor mit Prüfen & Formatieren sowie bidirektionale Live↔Konfig-Synchronisierung.
- **Vorlagen & eigene Profile:** 4 eingebaute Objekte (*Schule*, *Pflegeheim*, *Logistik*, *Hotel*) sowie bis zu 6 eigene speicherbare Profile im Flash (`LittleFS`).
- **Tag-/Nachtbetrieb:** konfigurierbare `erkundungszeit` unter `einstellungen` (`0` = Nachtbetrieb/sofort, sonst Erkundungs-Countdown bis zur ÜE mit sofortiger Übersteuerung bei `HFM`, `LA` und Folgemeldungen).
- **Nachbesprechung:** automatische relative Einsatzzeiten (`+mm:ss` ab Erstmeldung) im Protokoll und Text-Export.
- **Hardware & Browser-Web-Flasher:** 180°-Einbaulage (`FATBOX_ROTATION`) und automatischer Web-Flasher-Build (`tools/flasher/`) für alle Hardware-Varianten in GitHub Actions.
- **Ton & Anzeige:** leiserer Tastenklick, 20-kHz-Backlight-PWM und flackerfreie Tasten-Darstellung beim Betätigen.
- **Funkprotokoll bleibt Version 2:** Ein FBF mit v1.2.0 bleibt funkkompatibel; für die neue Versionsanzeige im Startbild einfach beide Geräte neu flashen.

<details>
<summary><b>Neu in 1.2 (Details)</b></summary>

- **Einstellungen** im Konfig-JSON unter `einstellungen`: `fatText` (`"melder"` = Meldertext in Zeile 2 des FAT, `"gruppe"` = Gruppentext), `ausbilderZeile` (WLAN-/Funk-Statuszeile am FAT ein/aus, auch per Schalter im Live-Tab) und `webPin` (optionale PIN für alle Schreib-Zugriffe der Web-Oberfläche; leer = aus).
- **ÜE prüfen** ist ein Impuls von ca. 4 s und rastet nicht mehr ein.
- **„Akustische Signale ab“** bleibt eingerastet; eine Folgemeldung löst die Hupe erneut aus.
- Web-Klicks auf FBF-Tasten beachten die Tastensperre (Feuerwehrschlüssel nötig).
- Szenarien werden beim Speichern der Konfig geprüft (Aktionen, MG, Melder); fehlerhafte Konfigurationen werden mit Zeilenangabe abgelehnt.
- Die Web-API ist geteilt: `/api/state` (klein, mit Log-Delta) und `/api/stamm` (Gruppen/Szenarien).
- **Protokollversion 2:** bei Update von 1.0/1.1 **beide** Geräte (`fat` und `fbf`) neu flashen.
- Hinweis: Das Projekt ist auf `espressif32@6.9.0` (Arduino 2.0.x) festgenagelt. Bei einem Wechsel auf 3.x ändern sich u. a. `ledcSetup`/`ledcAttachPin` (→ `ledcAttach`) und die Signatur des ESP-NOW-Empfangs-Callbacks (`esp_now_recv_cb_t`).

</details>

### Lizenz

FATbox steht unter der [PolyForm Noncommercial License 1.0.0](LICENSE): Nutzen, Nachbauen und Ändern sind für **nicht-kommerzielle** Zwecke erlaubt (z. B. Feuerwehr, Verein, Schule, Hobby). Kommerzielle Nutzung braucht die ausdrückliche Erlaubnis des Urhebers. Verwendete Bibliotheken wie TFT_eSPI, XPT2046_Touchscreen, ArduinoJson oder ESP Web Tools behalten ihre eigenen Lizenzen.

### Haftungsausschluss & Hinweise

- **Trainingsgerät, keine Brandmeldeanlage:** FATbox ist ein Simulator für die Ausbildung. Es darf **nicht** zur Branderkennung, Alarmierung oder als Ersatz für Anzeige- und Bedienteile einer echten Brandmeldeanlage verwendet werden. Bedienabläufe echter Anlagen können je nach Hersteller, Errichter und örtlichen Vorgaben (TAB der Feuerwehr) abweichen – maßgeblich sind immer die Unterlagen der jeweiligen Anlage.
- **Keine Gewähr:** Die Software wird ohne jede Garantie bereitgestellt (siehe [LICENSE](LICENSE)). Nachbau und Betrieb der Hardware (Akkus, Netzteile, Gehäuse) erfolgen auf eigene Verantwortung.
- **Keine Verbindung zu Herstellern oder Normungsgremien:** FATbox ist ein privates Hobbyprojekt. Es ist nicht von einem Hersteller von Brandmeldetechnik, vom DIN oder von einer Prüfstelle entwickelt, geprüft oder freigegeben. „DIN 14661/14662“ bezeichnet nur die Normen, an denen sich Aufbau und Bedienung orientieren. Genannte Produkt- und Markennamen gehören ihren jeweiligen Inhabern.
- **Fiktive Übungsobjekte:** Alle mitgelieferten Objekte, Firmennamen, Adressen und Szenarien sind erfunden oder vollständig anonymisiert. Ähnlichkeiten mit realen Gebäuden, Unternehmen oder Einrichtungen sind zufällig.
