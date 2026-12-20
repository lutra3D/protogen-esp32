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
  server.on("/fan/*", HTTP_GET | HTTP_PUT, [this](AsyncWebServerRequest *request)
            { handleRequest(request); });
}

void FanEndpoint::sendJson(AsyncWebServerRequest *request, const JsonDocument &document, int status)
{
  String json;
  serializeJson(document, json);
  request->send(status, "application/json", json);
}

void FanEndpoint::sendError(AsyncWebServerRequest *request, int status, const char *message)
{
  JsonDocument document;
  document["error"] = message;
  sendJson(request, document, status);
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
    fan.serialize(entry, Fan::JsonFormat::Api);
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
  if (!path.endsWith("/") || path.length() < 7 ||
      !parseNumber(path.substring(5, path.length() - 1), fanController_.count(), index))
    return sendError(request, 404, "Unknown fan");

  const Fan *fan = fanController_.getFan(index);
  if (!fan)
    return sendError(request, 404, "Unknown fan");

  const bool write = request->method() == HTTP_PUT;
  if (write)
  {
    const auto *duty = request->getParam("duty", true);
    const auto *percent = request->getParam("percent", true);
    if (bool(duty) == bool(percent))
      return sendError(request, 400, "Specify either duty or percent");

    size_t value;
    if (!parseNumber((percent ? percent : duty)->value(),
                     percent ? 100 : fanController_.getMaxDutyCycle(), value) ||
        (duty && value < size_t(fan->getMinDutyCycle())))
      return sendError(request, 400, "Invalid duty cycle");

    const bool updated = percent ? fanController_.setDutyCyclePercent(value, index)
                                 : fanController_.setDutyCycle(value, index);
    if (!updated)
      return sendError(request, 503, "Fan write failed");
  }

  JsonDocument document;
  fan->serialize(document.to<JsonObject>(), Fan::JsonFormat::Api);
  sendJson(request, document);
  if (write && onSettingsChanged_)
    onSettingsChanged_();
}
