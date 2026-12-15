// FATbox Web-Version: DNS-Attrappe (kein Captive Portal im Browser)
#pragma once
#include "WiFi.h"
enum class DNSReplyCode { NoError = 0 };
struct DNSServer {
  void setErrorReplyCode(DNSReplyCode) {}
  bool start(int, const char*, const IPAddress&) { return true; }
  void processNextRequest() {}
};
