// FATbox-Simulator: Attrappe
#pragma once
#include "Arduino.h"

#define VSPI 3
#define HSPI 2

class SPIClass {
 public:
  explicit SPIClass(int) {}
  void begin(int, int, int, int) {}
};
