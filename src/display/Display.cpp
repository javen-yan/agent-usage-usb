#include "display/Display.h"

#include <Arduino.h>

#include "pins.h"

LcdWikiDisplay display;

LcdWikiDisplay::LcdWikiDisplay() {
  auto bus_cfg = bus_.config();
  bus_cfg.spi_host = VSPI_HOST;
  bus_cfg.spi_mode = 0;
  bus_cfg.freq_write = 40000000;
  bus_cfg.freq_read = 16000000;
  bus_cfg.spi_3wire = false;
  bus_cfg.use_lock = true;
  bus_cfg.dma_channel = 1;
  bus_cfg.pin_sclk = pins::TFT_SCLK;
  bus_cfg.pin_mosi = pins::TFT_MOSI;
  bus_cfg.pin_miso = pins::TFT_MISO;
  bus_cfg.pin_dc = pins::TFT_DC;
  bus_.config(bus_cfg);
  panel_.setBus(&bus_);

  auto panel_cfg = panel_.config();
  panel_cfg.pin_cs = pins::TFT_CS;
  panel_cfg.pin_rst = -1;
  panel_cfg.pin_busy = -1;
  panel_cfg.memory_width = 240;
  panel_cfg.memory_height = 320;
  panel_cfg.panel_width = 240;
  panel_cfg.panel_height = 320;
  panel_cfg.offset_x = 0;
  panel_cfg.offset_y = 0;
  panel_cfg.offset_rotation = 0;
  panel_cfg.dummy_read_pixel = 8;
  panel_cfg.dummy_read_bits = 1;
  panel_cfg.readable = true;
  panel_cfg.invert = false;
  panel_cfg.rgb_order = false;
  panel_cfg.dlen_16bit = false;
  panel_cfg.bus_shared = true;
  panel_.config(panel_cfg);

  setPanel(&panel_);
}

const char* driverName() {
#if defined(LCD_DRIVER_ST7789)
  return "ST7789";
#else
  return "ILI9341";
#endif
}

void initDisplay() {
  pinMode(pins::TFT_BL, OUTPUT);
  digitalWrite(pins::TFT_BL, HIGH);
  display.init();
  display.setRotation(0);
}
