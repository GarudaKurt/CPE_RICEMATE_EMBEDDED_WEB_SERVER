#pragma once
#include "Arduino.h"
#include <functional>
#include <map>
#include <utility>
#include <vector>

enum HTTPMethod { HTTP_GET, HTTP_POST, HTTP_HEAD };
class WebServer {
  using Handler = std::function<void()>;
  std::map<std::pair<std::string, HTTPMethod>, Handler> routes;
  Handler notFound;
  String requestPath, requestHost;
  HTTPMethod requestMethod = HTTP_GET;
  std::vector<std::pair<String, String>> arguments;
public:
  int status = 0;
  String contentType, body;
  std::map<std::string, String> headers;
  explicit WebServer(int) {}
  void begin() {}
  void handleClient() {}
  void on(const char *path, HTTPMethod method, Handler handler) { routes[{path, method}] = handler; }
  void onNotFound(Handler handler) { notFound = handler; }
  void sendHeader(const char *name, const String &value) { headers[name] = value; }
  void send(int code, const char *type, const String &content) {
    status = code; contentType = type; body = content;
  }
  void send_P(int code, const char *type, const char *content) { send(code, type, content); }
  String hostHeader() const { return requestHost; }
  String uri() const { return requestPath; }
  HTTPMethod method() const { return requestMethod; }
  int args() const { return static_cast<int>(arguments.size()); }
  String argName(int index) const { return arguments.at(index).first; }
  String arg(const char *name) const {
    for (const auto &argument : arguments) if (argument.first == name) return argument.second;
    return "";
  }
  void request(HTTPMethod method, const char *path, const char *host = "192.168.4.1",
               std::vector<std::pair<String, String>> fields = {}) {
    requestMethod = method; requestPath = path; requestHost = host; arguments = fields;
    status = 0; headers.clear(); body.clear(); contentType.clear();
    auto route = routes.find({path, method});
    if (route != routes.end()) route->second(); else notFound();
  }
};
