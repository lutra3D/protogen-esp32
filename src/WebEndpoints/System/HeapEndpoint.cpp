#include "WebEndpoints/System/HeapEndpoint.hpp"

#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <inttypes.h>

namespace {
constexpr uint32_t kHeapCapabilities = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
constexpr uint64_t kSampleIntervalUs = 5000000;
constexpr size_t kJsonEnvelopeBytes = sizeof("{\"minimumFreeBytes\":4294967295,\"samples\":[]}") - 1;
constexpr size_t kJsonSampleBytes = sizeof(",[4294967295,4294967295,4294967295,4294967295]") - 1;
constexpr size_t kJsonLineBytes = kJsonEnvelopeBytes > kJsonSampleBytes ? kJsonEnvelopeBytes : kJsonSampleBytes;
}

void HeapEndpoint::registerEndpoint(AsyncWebServer &server)
{
  // ESPAsyncWebServer picks the first match, and /heap also matches child paths.
  server.on("/heap/samples", HTTP_GET, [this](AsyncWebServerRequest *request)
            { handleGetSamples(request); });
  server.on("/heap", HTTP_GET, [this](AsyncWebServerRequest *request)
            { handleGet(request); });
}

void HeapEndpoint::beginSampling()
{
  sample();

  esp_timer_create_args_t timerConfig{};
  timerConfig.callback = [](void *context) { static_cast<HeapEndpoint *>(context)->sample(); };
  timerConfig.arg = this;
  timerConfig.name = "heap-sample";
  timerConfig.skip_unhandled_events = true;
  esp_timer_handle_t timer;
  if (esp_timer_create(&timerConfig, &timer) == ESP_OK)
  {
    if (esp_timer_start_periodic(timer, kSampleIntervalUs) == ESP_OK)
    {
      return;
    }
    esp_timer_delete(timer);
  }
  Serial.println(F("[W] Could not start heap sampling timer."));
}

void HeapEndpoint::sample()
{
  const uint32_t now = static_cast<uint32_t>(esp_timer_get_time() / 1000000);
  multi_heap_info_t info;
  heap_caps_get_info(&info, kHeapCapabilities);
  const uint32_t freeInternalRamBytes = ESP.getFreeHeap();

  portENTER_CRITICAL(&samplesLock_);
  samples_[nextSample_] = {now, static_cast<uint32_t>(info.total_free_bytes),
                          static_cast<uint32_t>(info.largest_free_block), freeInternalRamBytes};
  nextSample_ = (nextSample_ + 1) % kSampleCapacity;
  if (sampleCount_ < kSampleCapacity)
  {
    ++sampleCount_;
  }
  portEXIT_CRITICAL(&samplesLock_);
}

void HeapEndpoint::handleGet(AsyncWebServerRequest *request)
{
  request->send(200, "text/plain", String(ESP.getFreeHeap()));
}

void HeapEndpoint::handleGetSamples(AsyncWebServerRequest *request)
{
  HeapSample snapshot[kSampleCapacity];
  portENTER_CRITICAL(&samplesLock_);
  const size_t count = sampleCount_;
  const size_t oldest = (nextSample_ + kSampleCapacity - count) % kSampleCapacity;
  for (size_t i = 0; i < count; ++i)
  {
    snapshot[i] = samples_[(oldest + i) % kSampleCapacity];
  }
  portEXIT_CRITICAL(&samplesLock_);

  // Each sample is [uptime seconds, free heap bytes, largest block bytes, free internal RAM bytes].
  const uint32_t minimumFreeBytes = heap_caps_get_minimum_free_size(kHeapCapabilities);
  auto *response = request->beginResponseStream("application/json", kJsonEnvelopeBytes + count * kJsonSampleBytes);
  char text[kJsonLineBytes + 1];
  size_t expected = snprintf(text, sizeof(text), "{\"minimumFreeBytes\":%" PRIu32 ",\"samples\":[", minimumFreeBytes);
  size_t written = response->print(text);
  for (size_t i = 0; i < count; ++i)
  {
    const HeapSample &sample = snapshot[i];
    expected += snprintf(text, sizeof(text), "%s[%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 "]",
                         i == 0 ? "" : ",", sample.uptimeSeconds, sample.freeBytes,
                         sample.largestFreeBlockBytes, sample.freeInternalRamBytes);
    written += response->print(text);
  }
  written += response->print("]}");
  if (written != expected + 2)
  {
    delete response;
    request->send(503, "text/plain", F("Insufficient heap to serve samples."));
    return;
  }

  response->addHeader("Cache-Control", "no-store");
  request->send(response);
}
