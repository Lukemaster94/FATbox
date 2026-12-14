# FATbox – Gehäuse zum 3D-Drucken (Stand v4)

Mobiles Gehäuse für **beide Displays, zwei Lautsprecher, einen Akku und ein Lade-/Boostmodul**: FAT links, FBF rechts, Hauptschalter in der Mitte, Laden über USB-C. Außenmaß **230 × 120 × 28 mm**, zweiteilig (Frontplatte + Wanne), verschraubt mit M3-Schrauben in M3-Einschmelzmuttern.

> [!TIP]
> GitHub zeigt STL-Dateien als drehbares 3D-Modell an – einfach unten auf eine der STL-Dateien klicken.

> [!WARNING]
> Für die Akku-Box sind **ein paar einfache Lötstellen nötig** (siehe [Lötarbeiten](#lötarbeiten)). Nachbau und Betrieb mit Lithium-Akkus erfolgen auf eigene Verantwortung – Akku nur mit Schutzschaltung verwenden, Polarität vor dem ersten Einschalten prüfen.

## Dateien

| Datei | Teil | Stück | Hinweis |
|-------|------|:-----:|---------|
| [`stl/FATbox_Frontplatte_v4.stl`](stl/FATbox_Frontplatte_v4.stl) · [`3mf/FATbox_Frontplatte_v4.3mf`](3mf/FATbox_Frontplatte_v4.3mf) | Frontplatte mit Displayfenstern, Lautsprechergittern, Schalterloch und Halter für das Lademodul | 1 | 230 × 120 × 14,2 mm |
| [`stl/FATbox_Wanne_v4.stl`](stl/FATbox_Wanne_v4.stl) · [`3mf/FATbox_Wanne_v4.3mf`](3mf/FATbox_Wanne_v4.3mf) | Wanne (Rückseite) mit Lüftungsschlitzen, USB-Öffnungen, Saugnapf-Domen und Magnettaschen | 1 | 230 × 120 × 25 mm |
| [`stl/FATbox_Stoessel_v4.stl`](stl/FATbox_Stoessel_v4.stl) | Stößel für die Tasten **BOOT** und **RST** beider CYDs (von außen durch die Rückwand bedienbar) | **4** | Ø 4 / 2,6 × 14,9 mm |

STL und 3MF enthalten dieselbe Geometrie in Millimetern; die Teile liegen bereits in Druckausrichtung.

## Druckhinweise

- **Material:** **ABS** (so ist der Prototyp gedruckt; hitzefest, wenn die Box im Auto oder in der Sonne liegt). ABS am besten in einem **geschlossenen Drucker** drucken, sonst verzieht sich die lange Wanne leicht. Alternativ geht **ASA** oder **PETG**; PLA wird im Sommer im Auto zu weich. Bedarf ca. **150–200 g**.
- **Druckbett:** mindestens **235 × 125 mm** (getestet auf einem 256-mm-Drucker). Auf 220-mm-Betten passt die Box nicht.
- **Stützen:** Die Frontplatte und die Stößel kommen ohne Stützen aus. Die **Wanne braucht Stützen** für den Überhang am Lademodul (Öffnung für die USB-C-Buchse des Step-up-/Lademoduls). Am einfachsten setzt du dort gezielt Stützen (Support-Painting/Stützblocker) oder druckst mit „Stützen nur vom Druckbett“. Die Ausrichtung so lassen, wie die Dateien sie mitbringen:
  - **Frontplatte:** Sichtseite nach **unten** aufs Druckbett.
  - **Wanne:** Boden nach **unten**.
  - **Stößel:** stehend, breiter Bund nach unten; alle vier zusammen drucken, ggf. mit Brim.
- **Einstellungen (Richtwerte):** 0,2 mm Schichthöhe, 0,4-mm-Düse, 3–4 Wände (wegen der Schraubdome und Einschmelzmuttern), 15–20 % Füllung.
- Nach dem Druck die **Einschmelzmuttern** mit dem Lötkolben einsetzen und die **Magnete** von innen in ihre Taschen drücken (außen bleiben 0,4 mm Haut). Die Magnete halten meist von selbst; nur wenn einer locker sitzt, mit einem Tropfen Kleber sichern.

## Schrauben, Muttern & Kleinteile

| Teil | Stück | Wofür | Wohin |
|------|:-----:|-------|-------|
| **M3-Einschmelzmutter** (für Loch Ø 4,2 mm, max. 8 mm lang), z. B. aus einem [Sortiment (Amazon)](https://amzn.eu/d/002m6BHp) | 4 | Gehäuse verschrauben | Eckdome der Wanne, von oben |
| **M3 × 8 Zylinderkopfschraube** (ISO 4762 / ISO 7380; M3 × 6 geht auch), z. B. aus einem [Schraubensortiment (Amazon)](https://amzn.eu/d/03ScuC4C) | 4 | Frontplatte an Wanne | durch die Frontplatte in die Einschmelzmuttern |
| **M3 × 6 Schraube** | 8 | 2 × CYD | direkt in die Kernlöcher (Ø 2,5) der Frontplatte, Lochbild 78,5 × 42 mm |
| **M3 × 6 Schraube** | 4 | 2 × Lautsprecher | direkt in die Kernlöcher der Frontplatte, Lochbild 63,8 × 24,3 mm |
| **M4-Einschmelzmutter** (für Loch Ø 5,7 mm, z. B. M4 × 8 × 6; im selben [Sortiment](https://amzn.eu/d/002m6BHp)) | 4 | Saugnäpfe | Saugnapf-Dome in der Wanne, von außen |
| **Saugnapf Ø 30 mm mit M4-Gewindebolzen** (M4 × 10), z. B. [Amazon (4 Stück)](https://amzn.eu/d/0hu5a8DK) | 4 | Box z. B. an Fenster/Fahrzeugscheibe halten | in die M4-Einschmelzmuttern |
| **Neodym-Scheibenmagnet 10 × 3 mm** *(optional)*, z. B. [Amazon (20 Stück)](https://amzn.eu/d/07Pn8Kxo) | 6 | Box an Metallflächen (Schrank, Fahrzeug) | Magnettaschen im Wannenboden, von innen eindrücken (nur bei Bedarf einkleben) |

> [!NOTE]
> Die Frontplatte ist an den Ecken 3 mm dick, das Loch für die Einschmelzmutter 8 mm tief. **M3 × 8** greift tiefer in die Mutter und wird empfohlen, **M3 × 6** ist das Minimum (dann sind alle 16 Schrauben gleich). Länger als **M3 × 10** sollten die Gehäuseschrauben nicht sein.

## Lötarbeiten

1. **Akku → Lademodul:** Das Akku-Kabel wird über eine **JST-Steckverbindung** mit den Anschlüssen **B+ / B−** des Lademoduls verbunden (passende JST-Buchse mit Kabel an B+/B− anlöten). Die Belegung von JST-Akkusteckern ist **nicht genormt** – Polarität vor dem Einstecken mit dem Multimeter prüfen!
2. **Hauptschalter:** Er sitzt in der **Plus-Leitung zwischen Akku und Lademodul** (Akku+ → Schalter → **B+**). So ist das Modul im ausgeschalteten Zustand komplett vom Akku getrennt; säße der Schalter erst hinter dem Modul (in der 5-V-Leitung), würde der Step-up dauerhaft Strom ziehen und den Akku leeren. Zwei Kabel an die Fahnen des Wippschalters löten; die Fahnen sitzen im eingebauten Zustand dicht über dem Boden – die Kabel seitlich anlöten.
3. **Stromversorgung der Displays:** Von **OUT+ / OUT−** des Lademoduls je ein Kabelpaar zu beiden CYDs (5 V an **VIN**, Masse an **GND** der 4-poligen Buchse **P1**; das passende JST-1,25-Kabel liegt dem CYD meist bei).

Die Lautsprecher kommen bereits mit passendem **JST-1,25-Stecker** und werden einfach an **SPEAK** gesteckt – dort ist nichts zu löten.

```text
Akku+ ──[Schalter]── B+   PENGLIN-   OUT+ ──┬── P1 VIN  (CYD 1 / FAT)
Akku− ────────────── B−   Modul      OUT− ──┼── P1 GND  (CYD 1 / FAT)
                          (USB-C)           ├── P1 VIN  (CYD 2 / FBF)
                                            └── P1 GND  (CYD 2 / FBF)
```

> [!NOTE]
> **Laden nur bei eingeschaltetem Schalter:** Weil der Schalter den Akku vom Modul trennt, lädt der Akku über USB-C nur, wenn der Schalter auf **EIN** steht (die Displays laufen dann mit). Bei ausgeschaltetem Schalter passiert beim Einstecken des USB-C-Kabels nichts.

> [!IMPORTANT]
> **Vor dem Anschließen der Displays** den Ausgang des Lademoduls mit dem Poti auf **5,0 V** einstellen und nachmessen. Ab Werk kann das Modul deutlich mehr ausgeben – das zerstört die CYDs.

## Aufbau in Kurzform

1. Teile drucken, Einschmelzmuttern (4 × M3, 4 × M4) einsetzen, Magnete eindrücken.
2. Lademodul in die Nuten der Frontplatte schieben (USB-C zeigt zur Öffnung in der Wanne), Ausgang auf 5,0 V stellen.
3. Schalter in das Ø-19-mm-Loch der Frontplatte drücken (Kerbe = Verdrehschutz), verdrahten (siehe oben).
4. Lautsprecher und beide CYDs mit M3 × 6 an die Frontplatte schrauben – **FAT links, FBF rechts** (das FBF sitzt 180° gedreht; die Firmware `fbf` ist dafür schon eingestellt).
5. Lautsprecher an **SPEAK**, Stromkabel an beide CYDs stecken, Akku anstecken, kurzer Funktionstest.
6. Stößel von innen in die vier Löcher der Wanne stecken (Bund innen), Frontplatte aufsetzen und mit 4 × M3 × 8 (oder M3 × 6) verschrauben.

## Komplette Teileliste (BOM) für die mobile Box

| Teil | Stück | Spezifikation / worauf achten? | Beispiel |
|------|:-----:|--------------------------------|----------|
| **ESP32-Display „CYD“ ESP32-2432S028R** | 2 | 2,8″, resistiver Touch; Lochbild 78,5 × 42 mm (Display-Varianten siehe [Einkaufsliste im Haupt-README](../README.md#1-was-brauche-ich-einkaufsliste)) | [Amazon (2er-Pack)](https://amzn.eu/d/09gCZ0QK) |
| **Mini-Lautsprecher 8 Ω, 3 W, mit Kabel** | 2 | Rechteckig ca. **70 × 31 × 17 mm**, Befestigungslöcher Ø 3,3 mm im Abstand **63,8 × 24,3 mm**; Anschluss JST 1,25 mm 2-polig (bei den verlinkten schon dran) | [Amazon (6 Stück)](https://amzn.eu/d/03Ocl9Y6) |
| **USB-C-Lade-/Boostmodul für 1 Li-Ionen-Zelle** | 1 | z. B. PENGLIN-Modul: 1 A Laden über USB-C, Boost per Poti einstellbar (**auf 5,0 V**), max. ca. 5 W, Platine ca. **23,4 × 18,6 mm**. Ein Modul versorgt beide Displays. | [Amazon (5 Stück)](https://amzn.eu/d/05ACn3D6) |
| **LiPo-Akku 3,7 V (1S), ca. 3000 mAh** | 1 | **Mit Schutzschaltung**, flach, max. ca. **65 × 36 × 10 mm** (Maß des Akkufachs), JST-Stecker (meist JST 1,25 oder JST-PH 2,0); Ladeschlussspannung 4,2 V | [Amazon (2 Stück)](https://amzn.eu/d/07AL30u6) oder [Amazon (4 Stück, JST 1,25)](https://amzn.eu/d/0cy9hIft) |
| **JST-Stecker/Buchsen-Paare mit Kabel** passend zum Akkustecker | 1 Paar | zum Anlöten an das Lademodul (B−) bzw. den Schalter (Akku+) | [Amazon (25 Paare, JST 1,25)](https://amzn.eu/d/0f1dXnU2) |
| **Runder Wippschalter (KCD1-Bauform)** | 1 | Einbauloch Ø 19–20 mm mit Verdrehkerbe, mind. 2 A | [Amazon (6 Stück)](https://amzn.eu/d/01iGH0l2) |
| **Litze** 0,25–0,5 mm² rot/schwarz, Schrumpfschlauch | etwas | für Schalter, Akku und Displays | |
| **JST-1,25-mm-Kabel 4-polig** (für **P1**, liegt dem CYD meist bei) | 2 | Stromversorgung der Displays über **P1** (VIN/GND) | |
| **Schrauben, Muttern, Saugnäpfe, Magnete** | – | siehe [Tabelle oben](#schrauben-muttern--kleinteile) | |
| **Gedruckte Teile** | 1 + 1 + 4 | Frontplatte, Wanne, 4 Stößel – siehe [Dateien](#dateien) | |
| **Filament ABS** (alternativ ASA/PETG) | ca. 200 g | geschlossener Drucker empfohlen | |

Die Links sind nur Beispiele für passende Teile (keine Werbung, keine Affiliate-Links); gleichwertige Teile anderer Händler funktionieren genauso.

**Werkzeug:** Lötkolben (auch zum Einsetzen der Einschmelzmuttern), Multimeter, Schraubendreher bzw. Innensechskant, ggf. etwas Kleber für die Magnete, kleiner Schraubendreher fürs Poti.

## Lizenz

Die Druckdateien gehören zum FATbox-Projekt und stehen wie der Rest des Repositories unter der [PolyForm Noncommercial License 1.0.0](../LICENSE): Nachdrucken und Ändern für nicht-kommerzielle Zwecke (Feuerwehr, Verein, Schule, Hobby) ist erlaubt; der Verkauf gedruckter Gehäuse oder fertiger Boxen braucht die Erlaubnis des Urhebers.
