#pragma once

#include <Arduino.h>

#include "ui/Ui.h"

class SerialProtocol {
 public:
  explicit SerialProtocol(Ui& ui) : ui_(ui) {}
  void begin();
  void loop();

 private:
  void handleLine(const String& line);

  Ui& ui_;
  String buffer_;
};
