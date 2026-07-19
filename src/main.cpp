#include <Arduino.h>

#include "display/Display.h"
#include "serial/SerialProtocol.h"
#include "ui/Ui.h"

Ui ui;
SerialProtocol serialProtocol(ui);

void setup() {
  Serial.begin(115200);
  delay(300);

  initDisplay();
  ui.begin();
  serialProtocol.begin();
  Serial.println("Agent Usage USB TFT boot");
}

void loop() {
  serialProtocol.loop();
  ui.loop();
  delay(20);
}
