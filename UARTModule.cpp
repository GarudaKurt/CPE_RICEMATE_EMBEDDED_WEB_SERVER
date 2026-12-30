#include "UARTModule.h"
#include "WebUIConfig.h"
#include <Arduino.h>

namespace {
char line[64];
size_t used = 0;
uint32_t lastByteMs = 0;
SensorData::Result discardReason = SensorData::Valid;
}

bool UARTModule::begin() {
  used = 0;
  discardReason = SensorData::Valid;
  Serial1.begin(UART_BAUD_RATE, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
  return static_cast<bool>(Serial1);
}

// Poll bytes without readStringUntil(), delays, callbacks or dynamic strings.
// An unfinished line survives across loop() calls; only complete lines are parsed.
bool UARTModule::read(SensorData::Reading &reading, uint32_t &receivedMs, SensorData::Result &result) {
  size_t budget = 128;
  while (budget-- && Serial1.available()) {
    const int byte = Serial1.read();
    if (byte < 0) break;
    lastByteMs = millis();
    if (byte == '\n') {
      if (used && line[used - 1] == '\r') --used; // println() sends CRLF
      if (used == 0 && discardReason == SensorData::Valid) continue;
      line[used] = '\0';
      result = discardReason != SensorData::Valid ? discardReason : SensorData::parseLine(line, reading);
      receivedMs = lastByteMs;
      used = 0;
      discardReason = SensorData::Valid;
      return true;
    }
    if (discardReason != SensorData::Valid) continue;
    if ((byte < 32 && byte != '\r') || byte > 126) {
      discardReason = SensorData::InvalidFormat;
    } else if (used >= sizeof(line) - 1) {
      discardReason = SensorData::LineTooLong;
    } else {
      line[used++] = static_cast<char>(byte);
    }
  }
  if ((used || discardReason != SensorData::Valid) && !Serial1.available() &&
      static_cast<uint32_t>(millis() - lastByteMs) >= UART_LINE_TIMEOUT_MS) {
    used = 0;
    discardReason = SensorData::Valid;
    result = SensorData::LineTimeout;
    receivedMs = millis();
    return true;
  }
  return false;
}
