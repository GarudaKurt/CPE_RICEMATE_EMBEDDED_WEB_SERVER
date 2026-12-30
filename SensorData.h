#ifndef RICE_MATE_SENSOR_DATA_H
#define RICE_MATE_SENSOR_DATA_H

#include <stdint.h>
#include <string.h>

namespace SensorData {
static const uint32_t MaximumGrams = 500000;
struct Reading {
  uint32_t creditsCentavos;
  int32_t currentGrams;
  bool scaleReady;
};
enum Result { Valid, InvalidFormat, InvalidWeight, InvalidCredit, InvalidScaleFlag, LineTooLong, LineTimeout };

inline bool unsignedNumber(const char *&cursor, uint32_t maximum, uint32_t &value) {
  if (*cursor < '0' || *cursor > '9') return false;
  value = 0;
  while (*cursor >= '0' && *cursor <= '9') {
    const uint32_t digit = *cursor - '0';
    if (value > (maximum - digit) / 10) return false;
    value = value * 10 + digit;
    ++cursor;
  }
  return true;
}

// Master sends W:125.3,C:20,R:1. C is WHOLE PESOS; output uses centavos.
// Parse decimal grams directly to whole grams, without float rounding errors.
inline Result parseLine(const char *line, Reading &output) {
  if (strncmp(line, "W:", 2) != 0) return InvalidFormat;
  const char *cursor = line + 2;
  const bool negative = *cursor == '-';
  if (negative) ++cursor;
  uint32_t whole;
  if (!unsignedNumber(cursor, MaximumGrams, whole)) return InvalidWeight;
  bool roundUp = false, fractionalWeight = false;
  if (*cursor == '.') {
    ++cursor;
    if (*cursor < '0' || *cursor > '9') return InvalidWeight;
    roundUp = *cursor >= '5';
    while (*cursor >= '0' && *cursor <= '9') {
      fractionalWeight = fractionalWeight || *cursor != '0';
      ++cursor;
    }
  }
  if (whole == MaximumGrams && fractionalWeight) return InvalidWeight;
  if (strncmp(cursor, ",C:", 3) != 0) return InvalidFormat;
  cursor += 3;
  uint32_t pesos;
  if (!unsignedNumber(cursor, UINT32_MAX / 100, pesos)) return InvalidCredit;
  if (strncmp(cursor, ",R:", 3) != 0) return InvalidFormat;
  cursor += 3;
  if ((*cursor != '0' && *cursor != '1') || cursor[1] != '\0') return InvalidScaleFlag;

  Reading value;
  value.creditsCentavos = pesos * 100;
  value.currentGrams = static_cast<int32_t>(whole + (roundUp ? 1 : 0));
  if (negative) value.currentGrams = -value.currentGrams;
  value.scaleReady = *cursor == '1';
  output = value; // Invalid lines never partially change values.
  return Valid;
}

inline const char *errorName(Result result) {
  switch (result) {
    case InvalidFormat: return "expected W:grams,C:pesos,R:0-or-1";
    case InvalidWeight: return "invalid or out-of-range weight";
    case InvalidCredit: return "invalid or overflowing peso credits";
    case InvalidScaleFlag: return "R must be 0 or 1, with no trailing data";
    case LineTooLong: return "UART line too long";
    case LineTimeout: return "incomplete UART line timed out";
    default: return "valid";
  }
}
}
#endif
