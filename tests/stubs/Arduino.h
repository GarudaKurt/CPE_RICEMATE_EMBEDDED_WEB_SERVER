#pragma once
// Host-only test doubles for exercising the actual WebUI.cpp route handlers.
#include <stdint.h>
#include <string>
#include <type_traits>
#include <deque>
#define PROGMEM
#define SERIAL_8N1 0x800001c

class String : public std::string {
public:
  using std::string::string;
  using std::string::operator=;
  using std::string::operator+=;
  String(const std::string &value) : std::string(value) {}
  template<typename T>
  typename std::enable_if<std::is_integral<T>::value, String &>::type operator+=(T value) {
    append(std::to_string(value));
    return *this;
  }
  bool startsWith(const char *prefix) const { return find(prefix) == 0; }
};

static uint32_t testMillis = 0;
inline uint32_t millis() { return testMillis; }
struct TestSerial {
  template<typename T> void print(const T &) {}
  template<typename T> void print(const T &, int) {}
  template<typename T> void println(const T &) {}
};
static TestSerial Serial;

class TestHardwareSerial {
  std::deque<uint8_t> input;
  bool started = false;
public:
  bool startSuccess = true;
  uint32_t baud = 0, config = 0;
  int rx = -1, tx = -1;
  void begin(uint32_t rate, uint32_t mode, int rxPin, int txPin) {
    baud = rate; config = mode; rx = rxPin; tx = txPin;
    started = startSuccess;
    input.clear();
  }
  explicit operator bool() const { return started; }
  int available() const { return static_cast<int>(input.size()); }
  int read() {
    if (input.empty()) return -1;
    const int value = input.front(); input.pop_front(); return value;
  }
  void inject(const std::string &bytes) {
    for (unsigned char byte : bytes) input.push_back(byte);
  }
};
static TestHardwareSerial Serial1;
