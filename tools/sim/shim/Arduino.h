// FATbox-Simulator: minimale Arduino/ESP32-Nachbildung für den Host-Build.
// Nur für tools/sim – nicht Teil der Firmware.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

using std::max;
using std::min;

#define PROGMEM
#define F(x) (x)
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2

inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }

// ---- Zeit ----
extern uint32_t g_simMs;
inline uint32_t millis() { return g_simMs; }
inline void delay(uint32_t ms) { g_simMs += ms; }

// ---- GPIO / LEDC ----
// LEDC-Kanal 0 (Ton) und 4 (Hintergrundbeleuchtung) werden mitgeschrieben,
// damit die Web-Version (tools/web) Ton und Helligkeit wiedergeben kann.
extern uint32_t g_simTonHz, g_simTonDuty, g_simHelligkeit;
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return HIGH; }
inline double ledcSetup(uint8_t, double f, uint8_t) { return f; }
inline void ledcAttachPin(uint8_t, uint8_t) {}
inline void ledcWrite(uint8_t ch, uint32_t d) {
  if (ch == 0) g_simTonDuty = d;
  else if (ch == 4) g_simHelligkeit = d;
}
inline double ledcWriteTone(uint8_t, double f) { return f; }
inline uint32_t ledcChangeFrequency(uint8_t ch, uint32_t f, uint8_t) {
  if (ch == 0) g_simTonHz = f;
  return f;
}
inline void dacDisable(uint8_t) {}
uint32_t esp_random();

// ---- String ----
class String {
 public:
  std::string s;
  String() {}
  String(const char* c) : s(c ? c : "") {}
  String(const std::string& x) : s(x) {}
  String(char c) : s(1, c) {}
  template <typename T, typename = std::enable_if_t<std::is_integral<T>::value &&
                                                    !std::is_same<T, char>::value>>
  String(T v) : s(std::to_string(v)) {}

  const char* c_str() const { return s.c_str(); }
  size_t length() const { return s.size(); }
  bool isEmpty() const { return s.empty(); }
  char operator[](size_t i) const { return i < s.size() ? s[i] : 0; }
  String substring(size_t a, size_t b = std::string::npos) const {
    if (a > s.size()) return String();
    if (b == std::string::npos || b > s.size()) b = s.size();
    return s.substr(a, b > a ? b - a : 0);
  }
  int indexOf(char c, size_t from = 0) const {
    size_t p = s.find(c, from);
    return p == std::string::npos ? -1 : (int)p;
  }
  int lastIndexOf(char c, size_t from) const {
    size_t p = s.rfind(c, from);
    return p == std::string::npos ? -1 : (int)p;
  }
  void remove(size_t idx, size_t n = std::string::npos) {
    if (idx < s.size()) s.erase(idx, n);
  }
  void reserve(size_t n) { s.reserve(n); }
  void toUpperCase() {
    for (auto& c : s) c = toupper((unsigned char)c);
  }
  void trim() {
    size_t a = 0;
    while (a < s.size() && (unsigned char)s[a] <= ' ') a++;
    size_t b = s.size();
    while (b > a && (unsigned char)s[b - 1] <= ' ') b--;
    s = s.substr(a, b - a);
  }
  long toInt() const { return atol(s.c_str()); }
  bool operator==(const String& o) const { return s == o.s; }
  bool operator==(const char* o) const { return s == o; }
  bool operator!=(const String& o) const { return s != o.s; }
  bool operator!=(const char* o) const { return s != o; }
  String& operator+=(const String& o) { s += o.s; return *this; }
  String& operator+=(const char* o) { s += o; return *this; }
  String& operator+=(char c) { s += c; return *this; }
  size_t write(uint8_t c) { s.push_back((char)c); return 1; }
  size_t write(const uint8_t* p, size_t n) { s.append((const char*)p, n); return n; }
  friend String operator+(const String& a, const String& b) { return a.s + b.s; }
  friend String operator+(const String& a, const char* b) { return a.s + b; }
  friend String operator+(const char* a, const String& b) { return std::string(a) + b.s; }
  friend String operator+(const String& a, char c) { return a.s + c; }
};

// ---- Serial / ESP ----
struct SimSerial {
  void begin(int) {}
  void println(const char* t = "") { printf("%s\n", t); }
  void print(const char* t) { printf("%s", t); }
  void printf(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
  }
};
extern SimSerial Serial;

struct SimEsp {
  void restart() { exit(0); }
};
extern SimEsp ESP;

// ---- FreeRTOS-Queue ----
struct SimQueue;
typedef SimQueue* QueueHandle_t;
#define pdTRUE 1
#define pdFALSE 0
QueueHandle_t xQueueCreate(int len, int itemSize);
int xQueueSend(QueueHandle_t q, const void* item, int wait);
int xQueueReceive(QueueHandle_t q, void* out, int wait);
