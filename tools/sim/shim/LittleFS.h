// FATbox-Simulator: Dateisystem-Attrappe (immer leer -> Standardkonfiguration)
#pragma once
#include "Arduino.h"

namespace fs {
class File {
 public:
  explicit operator bool() const { return false; }
  String readString() { return String(); }
  size_t print(const String&) { return 0; }
  void close() {}
};
}  // namespace fs

struct SimLittleFS {
  bool begin(bool = false) { return true; }
  fs::File open(const char*, const char*) { return fs::File(); }
  bool remove(const char*) { return true; }
};
extern SimLittleFS LittleFS;
