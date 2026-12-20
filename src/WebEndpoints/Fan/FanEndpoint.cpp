#include "WebEndpoints/Fan/FanEndpoint.hpp"

FanEndpoint::FanEndpoint(FanController &fanController,
                         std::function<void()> onSettingsChanged)
    : fanController_(fanController),
      onSettingsChanged_(onSettingsChanged)
{
}

void FanEndpoint::registerEndpoint(AsyncWebServer &server)
{
  server.on("/fans", HTTP_GET, [this](AsyncWebServerRequest *request)
            { handleList(request); });
  // ESPAsyncWebServer also matches subpaths of /fan.
  server.on("/fan", HTTP_GET | HTTP_PUT, [this](AsyncWebServerRequest *request)
            { handleRequest(request); });
}

void FanEndpoint::writeDutyState(JsonObject object, const Fan &fan)
{
  object["duty"] = fan.getDutyCycle();
  object["percent"] = fan.getDutyCyclePercent();
  object["minDuty"] = fan.getMinDutyCycle();
}

void FanEndpoint::sendJson(AsyncWebServerRequest *request, const JsonDocument &document)
{
  String json;
  serializeJson(document, json);
  request->send(200, "application/json", json);
}

void FanEndpoint::handleList(AsyncWebServerRequest *request) const
{
  JsonDocument document;
  const size_t count = fanController_.count();
  document["count"] = count;
  JsonArray fans = document["fans"].to<JsonArray>();

  for (size_t index = 0; index < count; ++index)
  {
    const Fan &fan = *fanController_.getFan(index);
    JsonObject entry = fans.add<JsonObject>();
    entry["index"] = index;
    entry["name"] = fan.name();
    writeDutyState(entry, fan);
  }

  sendJson(request, document);
}

bool FanEndpoint::parseNumber(const String &text, size_t limit, size_t &result)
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

void FanEndpoint::handleRequest(AsyncWebServerRequest *request)
{
  size_t index = 0;
  const String &path = request->url();
  if (path != "/fan" &&
      (!path.startsWith("/fan/") || !path.endsWith("/") || path.length() < 7 ||
       !parseNumber(path.substring(5, path.length() - 1), fanController_.count(), index)))
    return request->send(404, "text/plain", "Unknown fan");

  const Fan *fan = fanController_.getFan(index);
  if (!fan)
    return request->send(404, "text/plain", "Unknown fan");

  if (request->method() == HTTP_GET)
  {
    const auto *format = request->getParam("format");
    if (format && format->value() == "json")
    {
      JsonDocument document;
      writeDutyState(document.to<JsonObject>(), *fan);
      return sendJson(request, document);
    }
    return request->send(200, "text/plain", String(fan->getDutyCycle()));
  }

  const auto *duty = request->getParam("duty", true);
  const auto *percent = request->getParam("percent", true);
  if (bool(duty) == bool(percent))
    return request->send(400, "text/plain", F("Specify either duty or percent"));

  size_t value;
  if (!parseNumber((percent ? percent : duty)->value(),
                   percent ? 100 : fanController_.getMaxDutyCycle(), value) ||
      (duty && value < size_t(fan->getMinDutyCycle())))
    return request->send(400, "text/plain", F("Invalid duty cycle"));

  const bool updated = percent ? fanController_.setDutyCyclePercent(value, index)
                               : fanController_.setDutyCycle(value, index);
  if (!updated)
    return request->send(503, "text/plain", "Fan write failed");

  request->send(200, "text/plain", "Set PWM to: " + String(fan->getDutyCycle()));
  if (onSettingsChanged_)
    onSettingsChanged_();
}
