#ifndef RICE_MATE_STATE_H
#define RICE_MATE_STATE_H

#include "SensorData.h"

// Only validated Arduino packets change money/weight. No timed data resets.
class RiceMateState {
public:
  enum Link { Disconnected, Connected, CommunicationError };
  uint32_t creditsCentavos = 0;
  uint32_t targetGrams = 0;
  int32_t currentGrams = 0;
  uint8_t selectedRice = 1;
  bool hasReadings = false;
  bool hasWeight = false;
  bool scaleReady = false;
  Link link = Disconnected;

  explicit RiceMateState(uint32_t timeoutMs = 3000) : timeoutMs(timeoutMs) {}
  static const char *riceName(uint8_t index) {
    const char *names[] = {"Sakura", "Ganador", "Ivory"};
    return index < 3 ? names[index] : "Unknown";
  }
  static uint32_t priceCentavos(uint8_t index) {
    const uint32_t prices[] = {5000, 5500, 6000};
    return index < 3 ? prices[index] : 0;
  }
  void receiverAvailable(bool available) {
    receiverFailed = !available;
    if (!available) link = CommunicationError;
  }
  void receive(const SensorData::Reading &reading, uint32_t receivedMs) {
    creditsCentavos = reading.creditsCentavos;
    scaleReady = reading.scaleReady;
    if (scaleReady) { currentGrams = reading.currentGrams; hasWeight = true; }
    hasReadings = true;
    lastValidMs = receivedMs;
    packetError = false;
    calculateTarget();
    tick(receivedMs);
  }
  void invalidPacket(uint32_t receivedMs) {
    packetError = true;
    lastErrorMs = receivedMs;
    tick(receivedMs);
  }
  void tick(uint32_t now) {
    if (receiverFailed || (packetError && static_cast<uint32_t>(now - lastErrorMs) < timeoutMs)) {
      link = CommunicationError;
    } else if (!hasReadings || static_cast<uint32_t>(now - lastValidMs) >= timeoutMs) {
      link = Disconnected;
    } else {
      link = Connected;
    }
  }
  bool readingsStale() const { return link != Connected || !scaleReady; }
  bool riceSelectionAllowed() const {
    // The existing master has no dispensing-state field. Conservatively lock
    // selection while nonzero weight is on the scale, or readings are stale.
    return link == Connected && scaleReady && hasWeight && currentGrams == 0;
  }
  bool selectRice(uint32_t index) {
    if (index >= 3 || !riceSelectionAllowed()) return false;
    selectedRice = static_cast<uint8_t>(index);
    calculateTarget();
    return true;
  }
  uint16_t progressTenths() const {
    if (!hasWeight || targetGrams == 0 || currentGrams <= 0) return 0;
    if (static_cast<uint32_t>(currentGrams) >= targetGrams) return 1000;
    const uint32_t rounded = static_cast<uint32_t>(
      (static_cast<uint64_t>(currentGrams) * 1000 + targetGrams / 2) / targetGrams);
    return rounded < 1000 ? rounded : 999;
  }
  const char *communicationName() const {
    return link == Connected ? "connected" : link == CommunicationError ? "error" : "disconnected";
  }
  const char *phaseName() const {
    if (!hasWeight || !scaleReady) return "waiting";
    if (targetGrams > 0 && currentGrams > 0) {
      return static_cast<uint32_t>(currentGrams) >= targetGrams ? "complete" : "measuring";
    }
    return "ready";
  }
private:
  uint32_t timeoutMs;
  uint32_t lastValidMs = 0;
  uint32_t lastErrorMs = 0;
  bool receiverFailed = false;
  bool packetError = false;
  void calculateTarget() {
    targetGrams = static_cast<uint32_t>(
      (static_cast<uint64_t>(creditsCentavos) * 1000) / priceCentavos(selectedRice));
  }
};
#endif
