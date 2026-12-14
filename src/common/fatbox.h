// FATbox – gemeinsame Definitionen für FAT (Zentrale) und FBF
//
// Enthält: Hardware-Pins des CYD, Funkprotokoll (ESP-NOW), Display/Touch,
// Ton-Ausgabe, RGB-LED und kleine UI-Hilfsfunktionen.
#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

// ===========================================================================
//  Hardware (ESP32-2432S028R "Cheap Yellow Display")
// ===========================================================================
#define PIN_TOUCH_IRQ   36
#define PIN_TOUCH_MOSI  32
#define PIN_TOUCH_MISO  39
#define PIN_TOUCH_CLK   25
#define PIN_TOUCH_CS    33

#define PIN_LED_R       4    // RGB-LED Rückseite, low-aktiv
#define PIN_LED_G       16
#define PIN_LED_B       17

#define PIN_SPEAKER     26   // Anschluss "SPEAK"
#define PIN_BOOT        0

#define SCREEN_W        320
#define SCREEN_H        240

// Firmware-Version. Beim Bauen mit PlatformIO setzt tools/pio_version.py sie
// automatisch aus dem Git-Tag (z. B. v1.4.0). Dieser Wert ist der Fallback
// ohne Git und muss beim Release zum Tag passen (prüft der Release-Workflow).
#ifndef FATBOX_VERSION
#define FATBOX_VERSION  "1.4.0"
#endif

// Funkkanal (muss mit dem WLAN-AP der Zentrale übereinstimmen) und
// Netz-ID, damit mehrere FATboxen im selben Raum sich nicht stören.
#ifndef FATBOX_CHANNEL
#define FATBOX_CHANNEL  6
#endif
#ifndef FATBOX_TX_POWER
#define FATBOX_TX_POWER WIFI_POWER_19_5dBm   // Sendeleistung FAT und FBF (Maximum)
#endif
#ifndef FATBOX_NET_ID
#define FATBOX_NET_ID   1
#endif

// ===========================================================================
//  Funkprotokoll FAT <-> FBF (ESP-NOW Broadcast)
// ===========================================================================
namespace Proto {

constexpr uint32_t MAGIC   = 0x42544146;  // "FATB"
constexpr uint8_t  VERSION = 2;

enum PktType : uint8_t {
  PKT_STATE = 1,   // Zentrale -> FBF: Zustand der Anzeigen
  PKT_CMD   = 2,   // FBF -> Zentrale: Taste gedrückt
  PKT_HELLO = 3,   // FBF -> Zentrale: Lebenszeichen
};

enum Cmd : uint8_t {
  CMD_NONE        = 0,
  CMD_UE_AB       = 1,   // Übertragungseinrichtung ab (Umschalter)
  CMD_UE_PRUEFEN  = 2,   // Übertragungseinrichtung prüfen
  CMD_AKUSTIK_AB  = 3,   // Akustische Signale ab (Umschalter)
  CMD_BFS_AB      = 4,   // Brandfallsteuerungen ab (Umschalter)
  CMD_BMZ_RESET   = 5,   // BMZ rückstellen
  CMD_KEY_ON      = 6,   // FBF aufgeschlossen
  CMD_KEY_OFF     = 7,   // FBF abgeschlossen
};

// Anzeigen (LED-Bits)
enum Led : uint16_t {
  LED_UE_AUSGELOEST = 1u << 0,
  LED_LOESCHANLAGE  = 1u << 1,
  LED_UE_AB         = 1u << 2,
  LED_AKUSTIK_AB    = 1u << 3,
  LED_BFS_AB        = 1u << 4,
  LED_FEUER         = 1u << 5,
  LED_STOERUNG      = 1u << 6,
  LED_ABSCHALTUNG   = 1u << 7,
  LED_BETRIEB       = 1u << 8,
  LED_RUECKSTELLEN  = 1u << 9,   // rote LED "BMZ rückstellen": Brandmeldezustand (bzw. 15 min Nachleuchten)
};

// Zusatz-Flags im Zustandspaket
enum Flag : uint8_t {
  FLAG_HUPEN        = 1u << 0,   // akustische Signale (Hupen) laufen
  FLAG_HUPEN_STUMM  = 1u << 1,   // Ausbilder hat Hupen-Ton am FBF stummgeschaltet
  FLAG_LAMPENTEST   = 1u << 2,   // Lampentest aktiv
  FLAG_SCHLUESSEL   = 1u << 3,   // FBF muss erst aufgeschlossen werden
};

struct __attribute__((packed)) Header {
  uint32_t magic;
  uint8_t  version;
  uint8_t  netId;
  uint8_t  type;
  uint16_t seq;
};

struct __attribute__((packed)) StatePkt {
  Header   h;
  uint16_t leds;
  uint8_t  flags;
  uint8_t  volume;        // 0..100
  uint16_t ackSeq;        // letzte von der Zentrale verarbeitete FBF-Befehlsnummer
  uint16_t feuerAnzahl;
};

struct __attribute__((packed)) CmdPkt {
  Header  h;
  uint8_t cmd;
};

struct __attribute__((packed)) HelloPkt {
  Header  h;
  uint8_t aufgeschlossen;
};

void fillHeader(Header& h, PktType type, uint16_t seq);
bool checkHeader(const uint8_t* data, int len, PktType& type);

}  // namespace Proto

// ===========================================================================
//  Funkverbindung (ESP-NOW)
// ===========================================================================
namespace Link {

constexpr int MAX_PKT = 96;

struct RxItem {
  uint8_t mac[6];
  uint8_t len;
  uint8_t data[MAX_PKT];
};

// Zentrale (zentrale = true): muss NACH WiFi.softAP() aufgerufen werden, sendet auf dem Kanal des APs.
// FBF (zentrale = false): Station ohne Verbindung, Kanal wird mit setChannel() gewählt.
bool begin(bool zentrale);
bool send(const void* data, size_t len);
bool receive(RxItem& out);   // nicht blockierend
void setChannel(uint8_t ch);
uint8_t channel();

// Diagnose-Zähler
struct Stats {
  uint32_t tx = 0, txFehler = 0, rx = 0;
};
extern Stats stats;

}  // namespace Link

// ===========================================================================
//  Display & Touch
// ===========================================================================
extern TFT_eSPI tft;

struct Rect {
  int16_t x, y, w, h;
  bool contains(int16_t px, int16_t py) const {
    return px >= x && px < x + w && py >= y && py < y + h;
  }
};

struct TouchEvent {
  enum Type : uint8_t { NONE, DOWN, HOLD, UP } type = NONE;
  int16_t  x = 0, y = 0;
  uint32_t heldMs = 0;
};

namespace Screen {

void begin(const char* title, const char* subtitle);  // inkl. Startbild & ggf. Kalibrierung
TouchEvent poll();                                     // regelmäßig in loop() aufrufen
void calibrate();
uint8_t rotation();
void setBrightness(uint8_t percent);
uint32_t lastTouchMs();

}  // namespace Screen

// ===========================================================================
//  Ton (Lautsprecher-Anschluss SPEAK, GPIO 26)
// ===========================================================================
namespace Sound {

enum Pattern : uint8_t {
  OFF = 0,
  SUMMER_FEUER,      // schnelles Intervall (Brand)
  SUMMER_STOERUNG,   // langsames Intervall (Störung)
  HUPE_DIN33404,     // Einheitliches Notfallsignal: 1200 Hz -> 500 Hz in 1 s
};

void begin();
void setPattern(Pattern p);
void setVolume(uint8_t percent);
void click();       // kurzer Tastenton
void update();      // in loop() aufrufen (Ton läuft im eigenen 5-ms-Timer, update() ist Rückfall)

}  // namespace Sound

// ===========================================================================
//  RGB-LED auf der Rückseite
// ===========================================================================
namespace RgbLed {
void begin();
void set(bool r, bool g, bool b);
}

// ===========================================================================
//  UI-Hilfen
// ===========================================================================
namespace Ui {

// Farben (RGB565)
constexpr uint16_t C_BG        = 0x0000;
constexpr uint16_t C_PANEL     = 0x18E3;   // dunkelgrau
constexpr uint16_t C_PANEL2    = 0x2945;
constexpr uint16_t C_TEXT      = 0xFFFF;
constexpr uint16_t C_DIM       = 0x8410;
constexpr uint16_t C_RED       = 0xF800;
constexpr uint16_t C_RED_DARK  = 0x5000;
constexpr uint16_t C_YELLOW    = 0xFE60;
constexpr uint16_t C_YEL_DARK  = 0x4200;
constexpr uint16_t C_GREEN     = 0x07E0;
constexpr uint16_t C_GRN_DARK  = 0x0180;
constexpr uint16_t C_BLUE      = 0x249F;
constexpr uint16_t C_FBF_RED   = 0xC000;   // Gehäusefarbe FBF/FAT (DIN: rot)
constexpr uint16_t C_BUTTON    = 0xBDF7;   // hellgrau
constexpr uint16_t C_BUTTON_PR = 0x7BEF;

// UTF-8 -> ASCII (ä->ae, ß->ss ...), da die Display-Schriften nur ASCII enthalten.
String ascii(const String& utf8);

void drawLed(int16_t cx, int16_t cy, int16_t r, uint16_t onColor, uint16_t offColor, bool on);

void drawButton(const Rect& r, const String& label, uint16_t bg, uint16_t fg,
                const GFXfont* font, bool pressed = false, uint16_t border = 0x0000);

// Mehrzeiliger, zentrierter Text (Zeilen mit '\n' getrennt)
void drawCentered(const Rect& r, const String& text, const GFXfont* font, uint16_t fg, uint16_t bg);

// Text in Schrift 2 mit echten Umlauten (Punkte werden nachgezeichnet).
// datum wie bei TFT_eSPI (TL_DATUM, MC_DATUM ...).
void drawText2(const String& utf8, int16_t x, int16_t y, uint8_t datum, uint16_t fg, uint16_t bg);
int16_t textWidth2(const String& utf8);

// Text auf Breite kürzen ("...")
String fit(const String& text, int16_t maxW);

}  // namespace Ui
