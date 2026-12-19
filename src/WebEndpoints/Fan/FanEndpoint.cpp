#include "WebEndpoints/Fan/FanEndpoint.hpp"

FanEndpoint::FanEndpoint(FanController &fanController,
                         std::function<void()> onSettingsChanged)
    : fanController_(fanController),
      onSettingsChanged_(onSettingsChanged)
{
}

void FanEndpoint::registerEndpoint(AsyncWebServer &server)
{
  // ESPAsyncWebServer also matches subpaths of /fan.
  server.on("/fan", HTTP_GET | HTTP_PUT, [this](AsyncWebServerRequest *request)
            { handleRequest(request); });
}

namespace {
bool parseNumber(const String &text, size_t limit, size_t &result)
{
  if (text.isEmpty()) return false;
  result = 0;
  for (size_t i = 0; i < text.length(); ++i)
  {
    if (text[i] < '0' || text[i] > '9') return false;
    const size_t digit = text[i] - '0';
    if (digit > limit || result > (limit - digit) / 10) return false;
    result = result * 10 + digit;
  }
  return true;
}
}

void FanEndpoint::handleRequest(AsyncWebServerRequest *request)
{
  size_t index = 0;
  const String &path = request->url();
  if (path != "/fan" &&
      (!path.startsWith("/fan/") || !path.endsWith("/") || path.length() < 7 ||
       !parseNumber(path.substring(5, path.length() - 1), fanController_.count() - 1, index)))
    return request->send(404, "text/plain", "Unknown fan");

  if (request->method() == HTTP_GET)
    return request->send(200, "text/plain", String(fanController_.getDutyCycle(index)));

  size_t duty;
  if (!request->hasParam("duty", true) ||
      !parseNumber(request->getParam("duty", true)->value(), fanController_.getMaxDutyCycle(), duty))
    return request->send(400, "text/plain", F("Invalid duty cycle"));

  if (!fanController_.setDutyCycle(duty, index))
    return request->send(503, "text/plain", "Fan write failed");

  request->send(200, "text/plain", "Set PWM to: " + String(duty));
  if (onSettingsChanged_)
    onSettingsChanged_();
}
