#pragma once

#include <Arduino.h>
#include <SPI.h>

struct TouchPoint {
  int16_t x = 0;
  int16_t y = 0;
  uint16_t rawX = 0;
  uint16_t rawY = 0;
  bool pressed = false;
};

struct TouchCalibration {
  uint16_t minRawX = 300;
  uint16_t maxRawX = 3800;
  uint16_t minRawY = 300;
  uint16_t maxRawY = 3800;
  bool valid = false;
};

class TouchInput {
 public:
  void begin();
  TouchPoint read();
  TouchPoint readRawPoint();
  void setCalibration(const TouchCalibration& calibration);
  TouchCalibration calibration() const { return calibration_; }

 private:
  uint16_t readRaw(uint8_t command);
  TouchCalibration calibration_;
  SPIClass spi_ = SPIClass(HSPI);
};
