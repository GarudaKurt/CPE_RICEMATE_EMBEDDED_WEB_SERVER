#pragma once
#include "Arduino.h"
#define WIFI_AP 2

class IPAddress {
  String address;
public:
  IPAddress() : address("0.0.0.0") {}
  IPAddress(int a, int b, int c, int d)
    : address(std::to_string(a) + "." + std::to_string(b) + "." +
              std::to_string(c) + "." + std::to_string(d)) {}
  String toString() const { return address; }
};

class TestWiFi {
public:
  IPAddress apAddress, gateway, subnet, leaseStart, dns;
  bool configSuccess = true;
  bool startSuccess = true;
  void mode(int) {}
  bool softAPConfig(IPAddress ip, IPAddress gw, IPAddress mask, IPAddress lease, IPAddress resolver) {
    apAddress = ip; gateway = gw; subnet = mask; leaseStart = lease; dns = resolver;
    return configSuccess;
  }
  bool softAP(const char *, const char *) { return startSuccess; }
  IPAddress softAPIP() { return apAddress; }
};
static TestWiFi WiFi;
