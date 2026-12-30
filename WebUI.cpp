#include "WebUI.h"
#include "WebUIConfig.h"
#include "WebUIPage.h"
#include "RiceMateState.h"
#include "UARTModule.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

namespace {
WebServer server(80);
DNSServer dnsServer;
RiceMateState state(UART_COMMUNICATION_TIMEOUT_MS);
bool started = false;
bool dnsStarted = false;

String portalUrl() {
  return String("http://") + WiFi.softAPIP().toString() + "/";
}

void redirectToPortal() {
  // An absolute local URL keeps subsequent API requests on the ESP32 instead
  // of the connectivity-check host. Never report Internet access with a 204.
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Location", portalUrl());
  server.send(302, "text/plain; charset=utf-8", "Open the RICE MATE Wi-Fi page.");
}

void servePage() {
  const String host = server.hostHeader();
  const String address = WiFi.softAPIP().toString();
  if (host.length() && host != address && host != address + ":80") {
    redirectToPortal();
    return;
  }
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.send_P(200, "text/html; charset=utf-8", RICE_MATE_PAGE);
}

void sendJson(int code, const String &json) {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.send(code, "application/json; charset=utf-8", json);
}

void error(int code, const char *message) {
  sendJson(code, String("{\"error\":\"") + message + "\"}");
}

void processSensorData() {
  const RiceMateState::Link previous = state.link;
  SensorData::Reading reading;
  uint32_t receivedMs;
  SensorData::Result result;
  // Bound serial work per call so noisy input cannot monopolize the web server.
  for (uint8_t lines = 0; lines < 4 && UARTModule::read(reading, receivedMs, result); ++lines) {
    if (result == SensorData::Valid) {
      state.receive(reading, receivedMs);
#if UART_SERIAL_DEBUG
      if (reading.scaleReady) {
        Serial.print("Weight: ");
        Serial.print(reading.currentGrams);
        Serial.print(" g | ");
      } else {
        Serial.print("Scale not calibrated | ");
      }
      Serial.print("Credit: ");
      Serial.println(reading.creditsCentavos / 100);
#endif
    } else {
      state.invalidPacket(receivedMs);
      Serial.print("UART communication error: "); Serial.println(SensorData::errorName(result));
    }
  }
  state.tick(millis());
#if UART_SERIAL_DEBUG
  if (previous != state.link) {
    Serial.print("Arduino UART status: "); Serial.println(state.communicationName());
  }
#else
  (void)previous;
#endif
}

void sendState() {
  processSensorData();
  String json;
  json.reserve(480);
  json = "{\"creditsCentavos\":";
  json += state.creditsCentavos;
  json += ",\"targetGrams\":";
  json += state.targetGrams;
  json += ",\"currentGrams\":";
  json += state.currentGrams;
  json += ",\"progressPercent\":";
  json += state.progressTenths() / 10;
  json += ".";
  json += state.progressTenths() % 10;
  json += ",\"selectedRice\":";
  json += state.selectedRice;
  json += ",\"selectedRiceName\":\"";
  json += RiceMateState::riceName(state.selectedRice);
  json += "\",\"priceCentavosPerKg\":";
  json += RiceMateState::priceCentavos(state.selectedRice);
  json += ",\"phase\":\"";
  json += state.phaseName();
  json += "\",\"communication\":\"";
  json += state.communicationName();
  json += "\",\"hasReadings\":";
  json += state.hasReadings ? "true" : "false";
  json += ",\"hasWeight\":";
  json += state.hasWeight ? "true" : "false";
  json += ",\"scaleReady\":";
  json += state.scaleReady ? "true" : "false";
  json += ",\"readingsStale\":";
  json += state.readingsStale() ? "true" : "false";
  json += ",\"riceSelectionAllowed\":";
  json += state.riceSelectionAllowed() ? "true" : "false";
  json += "}";
  sendJson(200, json);
}

// Reject negatives, decimals, overflow, missing values and ambiguous duplicates.
bool numberArgument(const char *name, uint32_t maximum, uint32_t &value) {
  int count = 0;
  for (int i = 0; i < server.args(); ++i) if (server.argName(i) == name) ++count;
  if (count != 1) return false;
  const String text = server.arg(name);
  if (text.length() == 0 || text.length() > 10) return false;
  value = 0;
  for (unsigned int i = 0; i < text.length(); ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    const uint32_t digit = text[i] - '0';
    if (digit > maximum || value > (maximum - digit) / 10) return false;
    value = value * 10 + digit;
  }
  return true;
}

void registerRoutes() {
  server.on("/", HTTP_GET, servePage);
  // Common OS probes must see a captive response, not their expected Internet
  // success page. The fallback below also handles other HTTP probe paths.
  const char *probes[] = {
    "/generate_204", "/gen_204",                       // Android / ChromeOS
    "/hotspot-detect.html", "/library/test/success.html", // Apple
    "/connecttest.txt", "/ncsi.txt", "/redirect", "/fwlink", // Windows
    "/canonical.html", "/success.txt"                // Other clients
  };
  for (const char *probe : probes) server.on(probe, HTTP_GET, redirectToPortal);
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/select", HTTP_POST, []() {
    processSensorData();
    uint32_t rice;
    if (!numberArgument("rice", 2, rice)) return error(400, "Rice must be 0, 1, or 2.");
    if (!state.selectRice(rice)) return error(409, "Wait for a healthy Arduino connection and an empty or tared scale.");
    sendState();
  });
  server.onNotFound([]() {
    const String path = server.uri();
    // Keep API errors as JSON and never redirect a mutation request.
    if (server.method() == HTTP_GET && path != "/api" && !path.startsWith("/api/")) {
      redirectToPortal();
      return;
    }
    error(404, "Endpoint or HTTP method not found.");
  });
}
} // namespace

bool WebUI::begin() {
  WiFi.mode(WIFI_AP);
  const IPAddress address(192, 168, 4, 1);
  // Advertise the ESP32 as DNS through DHCP; serving wildcard DNS alone is
  // insufficient if clients were given a different resolver.
  if (!WiFi.softAPConfig(address, address, IPAddress(255, 255, 255, 0),
                         IPAddress(192, 168, 4, 2), address) ||
      !WiFi.softAP(RICE_MATE_AP_SSID, RICE_MATE_AP_PASSWORD)) return false;
  dnsServer.setTTL(30);
  dnsStarted = dnsServer.start(53, "*", WiFi.softAPIP());
  registerRoutes();
  server.begin();
  state.receiverAvailable(UARTModule::begin());
  if (state.link == RiceMateState::CommunicationError)
    Serial.println("UART startup failed. Web UI remains available; readings are unavailable.");
  else
    Serial.println("ESP32 UART receiver ready");
  started = true;
  Serial.print("RICE MATE: connect to ");
  Serial.println(RICE_MATE_AP_SSID);
  Serial.print("Open http://");
  Serial.println(WiFi.softAPIP());
  Serial.println(dnsStarted ? "Captive portal active: open the Wi-Fi sign-in prompt."
                            : "Captive DNS startup failed; use the direct web address above.");
  return true;
}

void WebUI::tick() {
  if (!started) return;
  processSensorData();
  // Required by older DNSServer implementations; a compatibility no-op in 3.3.7.
  if (dnsStarted) dnsServer.processNextRequest();
  server.handleClient();
}
