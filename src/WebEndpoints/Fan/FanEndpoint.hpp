#ifndef WEB_ENDPOINTS_DEVICES_FAN_ENDPOINT_HPP
#define WEB_ENDPOINTS_DEVICES_FAN_ENDPOINT_HPP

#include <ESPAsyncWebServer.h>
#include <functional>

#include "FanController.hpp"

class FanEndpoint {
public:
  FanEndpoint(FanController &fanController, std::function<void()> onSettingsChanged);

  void registerEndpoint(AsyncWebServer &server);

private:
  static bool parseNumber(const String &text, size_t limit, size_t &result);
  static void sendJson(AsyncWebServerRequest *request, const JsonDocument &document, int status = 200);
  static void sendError(AsyncWebServerRequest *request, int status, const char *message);
  void handleList(AsyncWebServerRequest *request) const;
  void handleRequest(AsyncWebServerRequest *request);

  FanController &fanController_;
  std::function<void()> onSettingsChanged_;
};

#endif // WEB_ENDPOINTS_DEVICES_FAN_ENDPOINT_HPP
