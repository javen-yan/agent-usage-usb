#pragma once

#include <LovyanGFX.hpp>

class LcdWikiDisplay : public lgfx::LGFX_Device {
 public:
  LcdWikiDisplay();

 private:
  lgfx::Bus_SPI bus_;
#if defined(LCD_DRIVER_ST7789)
  lgfx::Panel_ST7789 panel_;
#else
  lgfx::Panel_ILI9341 panel_;
#endif
};

extern LcdWikiDisplay display;

const char* driverName();
void initDisplay();
