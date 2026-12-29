#ifndef WEB_ENDPOINTS_SYSTEM_HEAP_ENDPOINT_HPP
#define WEB_ENDPOINTS_SYSTEM_HEAP_ENDPOINT_HPP

#include <ESPAsyncWebServer.h>

#include <Arduino.h>

class HeapEndpoint {
public:
  void registerEndpoint(AsyncWebServer &server);
  void beginSampling();

private:
  struct HeapSample {
    uint32_t uptimeSeconds;
    uint32_t freeBytes;
    uint32_t largestFreeBlockBytes;
    uint32_t freeInternalRamBytes;
  };

  static constexpr size_t kSampleCapacity = 60;

  void sample();
  void handleGet(AsyncWebServerRequest *request);
  void handleGetSamples(AsyncWebServerRequest *request);

  HeapSample samples_[kSampleCapacity]{};
  size_t nextSample_ = 0;
  size_t sampleCount_ = 0;
  portMUX_TYPE samplesLock_ = portMUX_INITIALIZER_UNLOCKED;
};

#endif // WEB_ENDPOINTS_SYSTEM_HEAP_ENDPOINT_HPP
