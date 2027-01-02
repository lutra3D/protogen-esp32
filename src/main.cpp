#define MAIN
#ifdef MAIN
#include <Arduino.h>

#include "FileManager.hpp"
#include "DisplayManager.hpp"
#include "EarController.hpp"
#include "Configuration/Display/EarDisplayInit.hpp"
#include "EmotionState.hpp"
#include "Configuration/Fan/FanConfig.hpp"
#include "FanController.hpp"
#include "SettingsStorage.hpp"
#include "ScreenStream.hpp"
#include "TiltController.hpp"
#include "SystemPowerController.hpp"
#include "WebServerManager.hpp"
#include "BLEController.hpp"
#include "Capabilities/CapabilityManager.hpp"
#include "config.hpp"

LedBrightnessController ledBrightnessController;

#if defined(FACE_NEOPIXEL_OUT_L) && defined(FACE_NEOPIXEL_OUT_R) && defined(FACE_NEOPIXEL_PANEL_WIDTH) && defined(FACE_NEOPIXEL_PANEL_HEIGHT)
#include "FaceDisplay/NeopixelFaceDisplay.hpp"
NeopixelFaceDisplay faceDisplay(FACE_NEOPIXEL_OUT_L, FACE_NEOPIXEL_OUT_R, FACE_NEOPIXEL_PANEL_WIDTH, FACE_NEOPIXEL_PANEL_HEIGHT, ledBrightnessController);
#elif defined(PANEL_RES_X) && defined(PANEL_RES_Y) && defined(PANEL_CHAIN)
#include "FaceDisplay/P3MatrixFaceDisplay.hpp"
P3MatrixFaceDisplay faceDisplay(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN);
#else
#error "No valid face display configuration found. Please define either Neopixel or HUB75 display parameters in config.hpp."
#endif

EmotionState emotionState;
FanController fanController = FanConfig::createController();
EarController earController(ledBrightnessController);
TiltController tiltController(emotionState, earController, PIN_SDA, PIN_SCL);
SystemPowerController systemPowerController(PIN_SDA, PIN_SCL);
FileManager fileManager;
SettingsStorage settingsStorage(emotionState, fanController, ledBrightnessController, earController);

void onSettingsChanged()
{
  settingsStorage.save();
}
CapabilityManager capabilityManager(ledBrightnessController, fanController, onSettingsChanged);
WebServerManager webServerManager(emotionState, fanController, earController, ledBrightnessController,
                                  tiltController, systemPowerController, fileManager,
                                  capabilityManager,
                                  onSettingsChanged, 
                                  ALLOW_ALL_FILE_CHANGES);
DisplayManager displayManager(PIN_SDA, PIN_SCL, emotionState, fanController, ledBrightnessController, systemPowerController);
BLEController bleController(emotionState, capabilityManager, earController);

void onStreamingChanged(bool active)
{
  StreamingListener *const listeners[] = {
      &earController, &displayManager, &fanController, &ledBrightnessController,
      &tiltController, &systemPowerController, &bleController};
  for (auto *listener : listeners) listener->onStreamingChanged(active);
}

ScreenStream screenStream(Serial, faceDisplay, onStreamingChanged);

void setup() {
  screenStream.begin();

  tiltController.begin();
  systemPowerController.begin();

  if (!fileManager.begin()) {
    while (true) {
      delay(1000);
    }
  }


  if (!faceDisplay.begin()) {
    while (true) {
      delay(1000);
    }
  }

  fileManager.printEmotions();

  fanController.begin();

  EarDisplayInit::initialize(earController);
  if (!earController.begin()) {
    Serial.println(F("[E] Starting LED driver failed"));
  }

  if (!settingsStorage.load())
  {
    Serial.println(F("[W] Continuing with default settings due to load error."));
  }

  webServerManager.begin(WIFI_NAME, WIFI_PASS);

  displayManager.begin();

  if(!bleController.begin(BLE_NAME)) {
      Serial.println(F("[E] An Error has occurred while starting BLE!"));
    }

  Serial.println(F("[I] Init done"));
}

void loop() {
  webServerManager.loop();
  tiltController.update();
  if (!screenStream.update())
    faceDisplay.playEmotion(emotionState.getCurrentEmotion());
  earController.update();
  displayManager.update();
}
#endif
