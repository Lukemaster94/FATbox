// FATbox Web-Version: WebServer-Nachbildung. Die Ausbilder-Seite läuft im Browser,
// ihre fetch()-Aufrufe landen über web_main.cpp direkt bei den Handlern aus src/fat/web.cpp.
#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "Arduino.h"

enum HTTPMethod { HTTP_ANY, HTTP_GET, HTTP_POST };

class WebServer;
extern WebServer* g_webServer;

class WebServer {
 public:
  explicit WebServer(int) { g_webServer = this; }
  void on(const char* uri, HTTPMethod m, std::function<void()> fn) { routes.push_back({uri, m, fn}); }
  void onNotFound(std::function<void()> fn) { notFound = fn; }
  void collectHeaders(const char**, size_t) {}
  void begin() {}
  void handleClient() {}

  String header(const char* name) const { return std::string(name) == "X-Pin" ? String(pin) : String(); }
  String arg(const char* name) const {
    auto it = args.find(name);
    return it == args.end() ? String() : String(it->second);
  }
  String arg(const String& name) const { return arg(name.c_str()); }
  bool hasArg(const char* name) const { return args.count(name) > 0; }
  void sendHeader(const String&, const String&, bool = false) {}
  void send(int code, const char* type, const String& body) {
    status = code;
    ctype = type;
    resp = body.s;
  }
  void send(int code, const char* type, const char* body) { send(code, type, String(body)); }
  void send_P(int code, const char* type, const char* body) { send(code, type, String(body)); }

  // Eine Anfrage ausführen. form = Body ist URL-codiert (URLSearchParams), sonst Klartext ("plain").
  void handle(const std::string& method, const std::string& path, const std::string& query,
              const std::string& body, bool form, const std::string& pinHeader) {
    args.clear();
    parse(query);
    if (form) parse(body);
    else if (!body.empty()) args["plain"] = body;
    pin = pinHeader;
    status = 500;
    ctype = "text/plain";
    resp = "kein Handler";
    HTTPMethod m = method == "POST" ? HTTP_POST : HTTP_GET;
    for (auto& r : routes) {
      if (r.uri == path && (r.method == HTTP_ANY || r.method == m)) {
        r.fn();
        return;
      }
    }
    if (notFound) notFound();
  }

  int status = 0;
  std::string ctype, resp;

 private:
  struct Route {
    std::string uri;
    HTTPMethod method;
    std::function<void()> fn;
  };
  std::vector<Route> routes;
  std::function<void()> notFound;
  std::map<std::string, std::string> args;
  std::string pin;

  static std::string decode(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
      if (s[i] == '+') o += ' ';
      else if (s[i] == '%' && i + 2 < s.size()) {
        o += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16);
        i += 2;
      } else o += s[i];
    }
    return o;
  }
  void parse(const std::string& q) {
    size_t a = 0;
    while (a < q.size()) {
      size_t e = q.find('&', a);
      if (e == std::string::npos) e = q.size();
      std::string kv = q.substr(a, e - a);
      size_t eq = kv.find('=');
      if (!kv.empty()) {
        if (eq == std::string::npos) args[decode(kv)] = "";
        else args[decode(kv.substr(0, eq))] = decode(kv.substr(eq + 1));
      }
      a = e + 1;
    }
  }
};
