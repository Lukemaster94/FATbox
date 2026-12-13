// FATbox-Simulator: NVS-Attrappe im Speicher (für Kalibrierungs-/Rotations-Prüfungen)
#pragma once
#include <map>
#include <string>
#include "Arduino.h"

class Preferences {
 public:
  bool begin(const char* name, bool = false) {
    ns = name ? name : "";
    return true;
  }
  void end() {}
  bool isKey(const char* k) { return store().count(key(k)) > 0; }
  int16_t getShort(const char* k, int16_t d) {
    auto it = store().find(key(k));
    return it == store().end() ? d : (int16_t)it->second;
  }
  size_t putShort(const char* k, int16_t v) {
    store()[key(k)] = v;
    return 2;
  }
  uint8_t getUChar(const char* k, uint8_t d) {
    auto it = store().find(key(k));
    return it == store().end() ? d : (uint8_t)it->second;
  }
  size_t putUChar(const char* k, uint8_t v) {
    store()[key(k)] = v;
    return 1;
  }
  bool getBool(const char* k, bool d) {
    auto it = store().find(key(k));
    return it == store().end() ? d : (it->second != 0);
  }
  size_t putBool(const char* k, bool v) {
    store()[key(k)] = v ? 1 : 0;
    return 1;
  }
  static void clear() { store().clear(); }

 private:
  std::string ns;
  std::string key(const char* k) const { return ns + ":" + (k ? k : ""); }
  static std::map<std::string, int32_t>& store() {
    static std::map<std::string, int32_t> m;
    return m;
  }
};
