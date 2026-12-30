#include "WebUI.h"

void setup() {
  Serial.begin(115200);
  if (!WebUI::begin()) Serial.println("RICE MATE Wi-Fi startup failed.");
}

void loop() {
  WebUI::tick();
  yield();
}
