#include "touch/TouchInput.h"

#include "pins.h"

namespace {
constexpr int kScreenW = 240;
constexpr int kScreenH = 320;
}  // namespace

void TouchInput::begin() {
  pinMode(pins::TOUCH_CS, OUTPUT);
  digitalWrite(pins::TOUCH_CS, HIGH);
  pinMode(pins::TOUCH_IRQ, INPUT);
  spi_.begin(pins::TOUCH_CLK, pins::TOUCH_DO, pins::TOUCH_DIN, pins::TOUCH_CS);
}

TouchPoint TouchInput::read() {
  TouchPoint point = readRawPoint();
  if (!point.pressed) return point;

  point.x = constrain(map(point.rawX, calibration_.maxRawX, calibration_.minRawX, 0, kScreenW - 1), 0, kScreenW - 1);
  point.y = constrain(map(point.rawY, calibration_.minRawY, calibration_.maxRawY, 0, kScreenH - 1), 0, kScreenH - 1);
  return point;
}

TouchPoint TouchInput::readRawPoint() {
  TouchPoint point;
  point.pressed = digitalRead(pins::TOUCH_IRQ) == LOW;
  if (!point.pressed) return point;

  uint32_t sumX = 0;
  uint32_t sumY = 0;
  constexpr int samples = 5;
  for (int i = 0; i < samples; ++i) {
    sumX += readRaw(0xD0);
    sumY += readRaw(0x90);
    delay(2);
  }
  point.rawX = sumX / samples;
  point.rawY = sumY / samples;
  return point;
}

void TouchInput::setCalibration(const TouchCalibration& calibration) {
  calibration_ = calibration;
}

uint16_t TouchInput::readRaw(uint8_t command) {
  spi_.beginTransaction(SPISettings(2500000, MSBFIRST, SPI_MODE0));
  digitalWrite(pins::TOUCH_CS, LOW);
  spi_.transfer(command);
  uint16_t value = spi_.transfer16(0x0000) >> 3;
  digitalWrite(pins::TOUCH_CS, HIGH);
  spi_.endTransaction();
  return value;
}
