#include "../UARTModule.cpp"
#include "../WebUI.cpp"
#include <cassert>
#include <iostream>

int main() {
  assert(WebUI::begin());
  assert(dnsStarted && WiFi.dns.toString() == "192.168.4.1");
  assert(dnsServer.port == 53 && dnsServer.domain == "*");
  assert(Serial1.baud == 9600 && Serial1.config == SERIAL_8N1 && Serial1.rx == 16 && Serial1.tx == 17);
  WebUI::tick();
  assert(dnsServer.processed == 1);
  const char *paths[] = {"/generate_204", "/gen_204", "/hotspot-detect.html", "/library/test/success.html",
    "/connecttest.txt", "/ncsi.txt", "/redirect", "/fwlink", "/canonical.html", "/success.txt", "/other-probe", "/"};
  for (const char *path : paths) {
    server.request(HTTP_GET, path, "probe.example");
    assert(server.status == 302);
    assert(server.headers.at("Location") == "http://192.168.4.1/");
    assert(server.headers.at("Cache-Control") == "no-store");
  }
  for (const char *host : {"192.168.4.1", "192.168.4.1:80", ""}) {
    server.request(HTTP_GET, "/", host);
    assert(server.status == 200 && server.body.find("Current Grams") != String::npos);
    assert(server.body.find("UART Communication") != String::npos);
    assert(server.headers.count("Location") == 0);
    assert(server.body.find("data-credit") == String::npos);
  }
  server.request(HTTP_GET, "/api/state");
  assert(server.status == 200 && server.body.find("\"hasReadings\":false") != String::npos);
  server.request(HTTP_POST, "/api/select", "192.168.4.1", {{"rice", "0"}});
  assert(server.status == 409);
  testMillis = 100;
  Serial1.inject("W:0.0,C:");
  WebUI::tick();
  assert(!state.hasReadings); // Never apply partial lines.
  Serial1.inject("100,R:1\r\n");
  WebUI::tick();
  assert(state.hasReadings && state.creditsCentavos == 10000);
  server.request(HTTP_POST, "/api/select", "192.168.4.1", {{"rice", "0"}});
  assert(server.status == 200 && state.targetGrams == 2000);
  for (const char *rice : {"-1", "1.5", "3", "4294967296"}) {
    server.request(HTTP_POST, "/api/select", "192.168.4.1", {{"rice", rice}});
    assert(server.status == 400);
  }
  testMillis = 200;
  Serial1.inject("W:135.0,C:100,R:1\n");
  server.request(HTTP_POST, "/api/select", "192.168.4.1", {{"rice", "1"}});
  assert(server.status == 409); // Consume queued UART readings before selection.
  server.request(HTTP_GET, "/api/state");
  assert(server.body.find("\"progressPercent\":6.8") != String::npos);
  assert(server.body.find("\"currentGrams\":135") != String::npos);
  for (const char *path : {"/api/credits", "/api/weight", "/api/dispense", "/api/reset", "/api/unknown"}) {
    server.request(HTTP_POST, path, "192.168.4.1", {{"centavos", "10000"}});
    assert(server.status == 404 && server.headers.count("Location") == 0);
    assert(state.creditsCentavos == 10000 && state.currentGrams == 135);
  }
  Serial1.inject("bad data\n");
  WebUI::tick();
  assert(state.link == RiceMateState::CommunicationError && state.currentGrams == 135);
  std::string bad = "W:1.0,C:200,R:1";
  bad.push_back('\0'); bad += "junk\n";
  Serial1.inject(bad);
  WebUI::tick();
  assert(state.currentGrams == 135 && state.creditsCentavos == 10000);
  testMillis = 250;
  Serial1.inject("W:200.0,C:100,R:1\r");
  WebUI::tick();
  assert(state.currentGrams == 135);
  testMillis = 300;
  Serial1.inject("\nW:500.0,C:100,R:1\r\nW:1000.0,C:100,R:1\n");
  WebUI::tick();
  assert(state.link == RiceMateState::Connected && state.currentGrams == 1000);
  testMillis = 400;
  Serial1.inject("W:500");
  WebUI::tick();
  assert(state.currentGrams == 1000);
  testMillis = 899; WebUI::tick();
  assert(state.link == RiceMateState::Connected);
  testMillis = 900; WebUI::tick();
  assert(state.link == RiceMateState::CommunicationError && state.currentGrams == 1000);
  testMillis = 901;
  Serial1.inject("W:1500.0,C:100,R:1\r\n"); WebUI::tick();
  assert(state.link == RiceMateState::Connected && state.currentGrams == 1500);
  testMillis = 3901; WebUI::tick();
  assert(state.link == RiceMateState::Disconnected && state.currentGrams == 1500);
  testMillis = 3902;
  Serial1.inject("W:1500.0,C:100,R:1\r\n"); WebUI::tick();
  assert(state.link == RiceMateState::Connected); // Unchanged heartbeat recovers.
  Serial1.inject("W:0.0,C:200,R:0\n"); WebUI::tick();
  assert(state.creditsCentavos == 20000 && state.currentGrams == 1500 && state.readingsStale());
  // Drop a whole oversized line, then resynchronize at its newline.
  Serial1.inject(std::string(500, 'x') + "\nW:0.0,C:100,R:1\n");
  WebUI::tick();
  assert(Serial1.available() > 0); // Bounded work leaves HTTP time on noisy input.
  for (int i = 0; i < 10; ++i) WebUI::tick();
  assert(state.link == RiceMateState::Connected && state.currentGrams == 0);
  assert(state.creditsCentavos == 10000 && state.riceSelectionAllowed());
  // Partial-line timeout remains correct across millis() wrap.
  testMillis = UINT32_MAX - 200;
  Serial1.inject("W:"); WebUI::tick();
  testMillis = 299; WebUI::tick();
  assert(state.link == RiceMateState::CommunicationError);
  dnsServer.startSuccess = false;
  assert(WebUI::begin() && !dnsStarted);
  server.request(HTTP_GET, "/"); assert(server.status == 200);
  Serial1.startSuccess = false;
  assert(WebUI::begin() && state.link == RiceMateState::CommunicationError);
  server.request(HTTP_GET, "/"); assert(server.status == 200);
  std::cout << "Portal/UART/API tests passed: serial pins, fragments/CRLF, invalid and oversized lines, timeouts, heartbeat recovery, API locks.\n";
}
