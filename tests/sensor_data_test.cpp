#include "../SensorData.h"
#include <cassert>
#include <iostream>

int main() {
  SensorData::Reading value = {123, 456, false};
  assert(SensorData::parseLine("W:125.3,C:20,R:1", value) == SensorData::Valid);
  assert(value.creditsCentavos == 2000 && value.currentGrams == 125 && value.scaleReady);
  assert(SensorData::parseLine("W:1500.6,C:200,R:1", value) == SensorData::Valid);
  assert(value.creditsCentavos == 20000 && value.currentGrams == 1501);
  assert(SensorData::parseLine("W:-2.6,C:0,R:0", value) == SensorData::Valid);
  assert(value.currentGrams == -3 && !value.scaleReady);
  const int32_t previous = value.currentGrams;
  for (const char *line : {"", "W:", "W:nan,C:20,R:1", "W:inf,C:20,R:1",
      "W:500000.1,C:20,R:1", "W:-500001,C:0,R:1", "W:1.,C:0,R:1",
      "W:1e2,C:0,R:1", "W:1,C:-1,R:1", "W:1,C:42949673,R:1",
      "W:1,C:1.0,R:1", "W:1,C:1,R:2", "W:1,C:1,R:1junk",
      "W:1,R:1,C:1", " W:1,C:1,R:1", "W:1,C:1,R:", "W:1,C:1"}) {
    assert(SensorData::parseLine(line, value) != SensorData::Valid);
    assert(value.currentGrams == previous); // Failed parses are atomic.
  }
  assert(SensorData::parseLine("W:500000.0,C:42949672,R:1", value) == SensorData::Valid);
  assert(value.currentGrams == 500000 && value.creditsCentavos == 4294967200U);
  assert(SensorData::parseLine("W:0.49,C:0,R:1", value) == SensorData::Valid);
  assert(value.currentGrams == 0);
  assert(SensorData::parseLine("W:0.50,C:0,R:1", value) == SensorData::Valid);
  assert(value.currentGrams == 1);
  std::cout << "UART parser tests passed: master text format, decimal rounding, credits, bounds, malformed lines.\n";
}
