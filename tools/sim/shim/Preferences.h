// FATbox-Simulator: NVS-Attrappe (es wird nichts gespeichert)
#pragma once
#include "Arduino.h"

class Preferences {
 public:
  bool begin(const char*, bool = false) { return true; }
  void end() {}
  bool isKey(const char*) { return false; }
  int16_t getShort(const char*, int16_t d) { return d; }
  size_t putShort(const char*, int16_t) { return 2; }
  uint8_t getUChar(const char*, uint8_t d) { return d; }
  size_t putUChar(const char*, uint8_t) { return 1; }
  bool getBool(const char*, bool d) { return d; }
  size_t putBool(const char*, bool) { return 1; }
};
