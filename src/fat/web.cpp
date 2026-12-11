// FATbox – Ausbilder-Web-Oberfläche (läuft auf dem FAT-CYD)
//
// Verbinden mit dem WLAN "FATbox-XXXX" und http://192.168.4.1 (oder http://fatbox.local)
// öffnen. Die meisten Handys öffnen die Seite durch das Captive-Portal automatisch.
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "bmz.h"
#include "web_page.h"

static WebServer server(80);
static DNSServer dns;

static const char* QUELLE = "Ausbilder";

void fatAnzeigeJson(JsonObject o);  // main.cpp: aktueller Inhalt von LCD und LEDs
void fatWebTaste(const String& t);  // main.cpp: Blättern & Anzeigeebene am FAT

// Optionaler PIN (einstellungen.webPin): schützt Befehle und Konfiguration, nicht die Anzeige.
static bool pinOk() {
  if (!bmz.webPin.length()) return true;
  if (server.header("X-Pin") == bmz.webPin) return true;
  server.send(401, "text/plain", "PIN erforderlich");
  return false;
}

static void sendeStamm() {
  JsonDocument doc;
  bmz.stammJson(doc);
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

static void sendeZustand() {
  JsonDocument doc;
  bmz.stateJson(doc, (uint32_t)server.arg("log").toInt());
  fatAnzeigeJson(doc["fat"].to<JsonObject>());
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

static bool argAn(const char* name) {
  String v = server.arg(name);
  return v == "1" || v == "true" || v == "on";
}

static void befehl() {
  String c = server.arg("c");
  // Erstmalige Uhrzeit-Übernahme auch ohne PIN erlauben, damit reine Zuschauer beim
  // Öffnen der Seite keinen PIN-Dialog erhalten.
  if (!(c == "zeit" && !Bmz::uhrzeitGesetzt())) {
    if (!pinOk()) return;
  }
  uint16_t mg = server.arg("mg").toInt();
  uint8_t m = server.arg("m").toInt();

  if (c == "alarm") bmz.alarm(mg, m ? m : 1, server.arg("bleibt") != "0", QUELLE);
  else if (c == "ab") bmz.setAbgeschaltet(mg, argAn("an"), QUELLE);
  else if (c == "st") bmz.setStoerung(mg, argAn("an"), QUELLE);
  else if (c == "sys") bmz.setSystemStoerung(server.arg("text"), argAn("an"), QUELLE);
  else if (c == "fat") fatWebTaste(server.arg("t"));
  else if (c == "fbf") {
    // Wie am Gerät: ohne Feuerwehrschlüssel reagiert das Bedienfeld nicht
    if (!bmz.fbfVerbunden()) {
      server.send(409, "text/plain", "FBF nicht verbunden");
      return;
    }
    if (bmz.schluesselNoetig && !bmz.fbfAufgeschlossen) {
      server.send(409, "text/plain", "FBF gesperrt - Feuerwehrschlüssel am FBF drehen (1 s halten)");
      return;
    }
    bmz.fbfBefehl((Proto::Cmd)server.arg("k").toInt(), "FBF per Web");
  }
  else if (c == "zeile") { bmz.ausbilderZeile = argAn("an"); bmz.revision++; }
  else if (c == "reset") bmz.rueckstellen("Betreiber an der BMZ");
  else if (c == "ruhig") bmz.melderBeruhigt(mg, m);
  else if (c == "kaltstart") bmz.kaltstart();
  else if (c == "summerab") bmz.summerQuittieren(QUELLE);
  else if (c == "lampentest") bmz.lampentest();
  else if (c == "szen") bmz.startSzenario(server.arg("i").toInt());
  else if (c == "szenstop") bmz.stopSzenario();
  else if (c == "szenpause") bmz.pauseSzenario(argAn("an"));
  else if (c == "szennext") bmz.naechsterSzenarioSchritt();
  else if (c == "erk") bmz.setErkundungszeit((uint16_t)constrain(server.arg("s").toInt(), 0, 600), QUELLE);
  else if (c == "uesofort") bmz.ueSofortAusloesen(QUELLE);
  else if (c == "summerstumm") { bmz.summerStumm = argAn("an"); bmz.revision++; }
  else if (c == "hupenstumm") { bmz.hupenStumm = argAn("an"); bmz.revision++; }
  else if (c == "vol") { bmz.lautstaerke = constrain(server.arg("v").toInt(), 0, 100); bmz.revision++; }
  else if (c == "zeit") {
    uint32_t t = strtoul(server.arg("t").c_str(), nullptr, 10);
    if (t > 1600000000UL) {
      bool vorher = Bmz::uhrzeitGesetzt();
      Bmz::setzeUhrzeit(t);
      if (!vorher) bmz.log("Uhrzeit vom Ausbilder-Gerät übernommen");
      bmz.revision++;
    }
  } else {
    server.send(400, "text/plain", "unbekannter Befehl");
    return;
  }
  sendeZustand();
}

static void konfigLesen() {
  if (!pinOk()) return;
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", bmz.configJson());
}

static void konfigSchreiben() {
  if (!pinOk()) return;
  String body = server.arg("plain");
  String fehler;
  if (bmz.saveConfig(body, fehler)) server.send(200, "text/plain", "Gespeichert");
  else server.send(400, "text/plain", fehler);
}

static void konfigStandard() {
  if (!pinOk()) return;
  bmz.restoreDefaultConfig();
  server.send(200, "text/plain", "Standard wiederhergestellt");
}

static void profileLesen() {
  JsonDocument doc;
  bmz.profilesJson(doc);
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

static void profileAktion() {
  if (!pinOk()) return;
  String a = server.arg("a");
  String fehler;
  bool ok = false;
  const char* msg = "OK";
  if (a == "vorlage") {
    ok = bmz.ladeVorlage(server.arg("id"), fehler);
    msg = "Vorlage geladen";
  } else if (a == "save") {
    ok = bmz.saveProfile(server.arg("name"), fehler);
    msg = "Profil auf FATbox gespeichert";
  } else if (a == "load") {
    ok = bmz.loadProfile(server.arg("id"), fehler);
    msg = "Profil geladen";
  } else if (a == "del") {
    ok = bmz.deleteProfile(server.arg("id"), fehler);
    msg = "Profil gelöscht";
  } else {
    fehler = "unbekannte Aktion";
  }
  server.send(ok ? 200 : 400, "text/plain", ok ? String(msg) : fehler);
}

static void neustart() {
  if (!pinOk()) return;
  server.send(200, "text/plain", "Neustart");
  delay(300);
  ESP.restart();
}

static void startseite() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", INDEX_HTML);
}

static void nichtGefunden() {
  // Captive Portal: alle fremden Anfragen auf die Startseite umleiten
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

void webBegin(const String& ssid, const String& pass) {
  (void)ssid;
  (void)pass;
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  if (MDNS.begin("fatbox")) MDNS.addService("http", "tcp", 80);

  server.on("/", HTTP_GET, startseite);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "text/plain", ""); });
  static const char* HEADER[] = {"X-Pin"};
  server.collectHeaders(HEADER, 1);
  server.on("/api/state", HTTP_GET, sendeZustand);
  server.on("/api/stamm", HTTP_GET, sendeStamm);
  server.on("/api/cmd", HTTP_POST, befehl);
  server.on("/api/config", HTTP_GET, konfigLesen);
  server.on("/api/config", HTTP_POST, konfigSchreiben);
  server.on("/api/config/default", HTTP_POST, konfigStandard);
  server.on("/api/profiles", HTTP_GET, profileLesen);
  server.on("/api/profiles", HTTP_POST, profileAktion);
  server.on("/api/restart", HTTP_POST, neustart);
  server.onNotFound(nichtGefunden);
  server.begin();
}

void webLoop() {
  dns.processNextRequest();
  server.handleClient();
}
