#pragma once

#ifdef WEB_COM
#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

class WiFiScan;

class WebCom {
 public:
  void begin();
  void poll(WiFiScan& scanner);
  void armTimedAction(uint16_t seconds);
  bool takeRepeatRequest();
  void append(uint8_t byte);
  bool takeCommand(String& command, uint16_t& seconds);

 private:
  static constexpr size_t logSize = 8192;
  AsyncWebServer server{8080};
  portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
  char log[logSize] = {};
  uint32_t nextByte = 0;
  char pending[256] = {};
  uint16_t pendingSeconds = 10;
  bool hasPending = false;
  bool actionTimerActive = false;
  uint32_t actionStartedAt = 0;
  uint32_t actionDurationMs = 10000;
  bool repeatRequested = false;
  bool repeatButtonWasDown = false;
  uint32_t repeatButtonChangedAt = 0;
};

extern WebCom webCom;

// Console stream lives only in RAM and is read through the browser.
class WebComSerial : public Stream {
 public:
  size_t write(uint8_t byte) override {
    webCom.append(byte);
    return 1;
  }
  size_t write(const uint8_t* data, size_t size) override {
    for (size_t i = 0; i < size; ++i) webCom.append(data[i]);
    return size;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
  using Print::write;
};

extern WebComSerial webComSerial;
#endif
