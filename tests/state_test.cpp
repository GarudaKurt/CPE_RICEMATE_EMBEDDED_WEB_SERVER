#include "../RiceMateState.h"
#include <cassert>
#include <iostream>

int main() {
  RiceMateState state;
  assert(!state.hasReadings && state.link == RiceMateState::Disconnected);
  assert(!state.selectRice(0));
  state.receive({10000, 0, true}, 100);
  assert(state.link == RiceMateState::Connected && state.selectRice(0));
  assert(state.targetGrams == 2000);
  assert(!state.selectRice(3) && !state.selectRice(256));
  for (uint32_t grams = 0; grams <= 2000; grams += 500) {
    state.receive({10000, static_cast<int32_t>(grams), true}, 1000 + grams);
    assert(state.targetGrams == 2000 && state.currentGrams == static_cast<int32_t>(grams));
    assert(state.progressTenths() == grams / 2);
    if (grams > 0) assert(!state.selectRice(1));
  }
  assert(std::string(state.phaseName()) == "complete");
  state.tick(5999);
  assert(state.link == RiceMateState::Connected);
  state.tick(6000);
  assert(state.link == RiceMateState::Disconnected);
  assert(state.currentGrams == 2000 && state.creditsCentavos == 10000);
  state.tick(60000);
  assert(state.currentGrams == 2000 && state.targetGrams == 2000);
  state.receive({10000, 135, true}, 60001);
  assert(state.progressTenths() == 68 && state.link == RiceMateState::Connected);
  state.invalidPacket(60002);
  assert(state.link == RiceMateState::CommunicationError && state.readingsStale());
  assert(state.currentGrams == 135 && !state.selectRice(1));
  state.receive({20000, 135, true}, 60003);
  assert(state.targetGrams == 4000 && state.creditsCentavos == 20000);
  state.receive({20000, 0, false}, 60004);
  assert(state.currentGrams == 135 && state.readingsStale() && !state.selectRice(1));
  state.receive({20000, 0, true}, 60005);
  assert(state.selectRice(1) && state.targetGrams == 3636);
  state.receive({10000, 1817, true}, 60006);
  assert(state.progressTenths() == 999);
  state.receive({10000, 2100, true}, 60007);
  assert(state.progressTenths() == 1000 && state.currentGrams == 2100);
  // Only a new authoritative Arduino reading clears values.
  state.receive({0, 0, true}, 60008);
  assert(state.targetGrams == 0 && state.currentGrams == 0);
  state.receive({100, -2, true}, 60009);
  assert(state.progressTenths() == 0 && !state.selectRice(0));
  state.receive({100, 0, true}, UINT32_MAX - 1000);
  state.tick(1998);
  assert(state.link == RiceMateState::Connected);
  state.tick(1999);
  assert(state.link == RiceMateState::Disconnected);
  state.receiverAvailable(false);
  assert(state.link == RiceMateState::CommunicationError);
  RiceMateState uncalibrated;
  uncalibrated.receive({10000, 0, false}, 0);
  assert(uncalibrated.hasReadings && !uncalibrated.hasWeight && uncalibrated.readingsStale());
  std::cout << "State tests passed: progress, source-owned values, locking, stale/error recovery, sensor readiness, millis wrap.\n";
}
