#pragma once
#include "WiFi.h"

class DNSServer {
public:
  uint32_t ttl = 0;
  uint16_t port = 0;
  String domain;
  IPAddress resolvedIP;
  bool startSuccess = true;
  int processed = 0;
  void setTTL(uint32_t value) { ttl = value; }
  bool start(uint16_t value, const String &name, const IPAddress &address) {
    port = value; domain = name; resolvedIP = address;
    return startSuccess;
  }
  void processNextRequest() { ++processed; }
};
