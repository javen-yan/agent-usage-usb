#include "ui/Ui.h"

#include "display/Display.h"
#include "generated/AgentUsageData.h"

namespace {
constexpr int16_t W = 240;
constexpr int16_t H = 320;
constexpr int16_t M = 10;
constexpr uint16_t BLACK = 0x0000;
constexpr uint16_t GRID = 0x0107;
constexpr uint16_t CYAN = 0x07FF;
constexpr uint16_t CYAN_DIM = 0x0492;
constexpr uint16_t CYAN_DARK = 0x10A2;
constexpr uint16_t PURPLE = 0x780F;
constexpr uint16_t GREEN = 0x07F0;
constexpr uint16_t ORANGE = 0xFD20;
constexpr uint16_t TEXT = 0xEFFF;
constexpr uint16_t TEXT_MUTED = 0xAEBF;

lgfx::LGFX_Sprite& statusCanvas() {
  static lgfx::LGFX_Sprite sprite(&display);
  return sprite;
}

lgfx::LGFX_Sprite& usageCanvas() {
  static lgfx::LGFX_Sprite sprite(&display);
  return sprite;
}

lgfx::LGFX_Sprite& waveCanvas() {
  static lgfx::LGFX_Sprite sprite(&display);
  return sprite;
}

lgfx::LGFX_Sprite& tickerCanvas() {
  static lgfx::LGFX_Sprite sprite(&display);
  return sprite;
}

uint16_t agentColor(uint8_t index) {
  switch (index % 4) {
    case 1:
      return PURPLE;
    case 2:
      return GREEN;
    case 3:
      return ORANGE;
    default:
      return CYAN;
  }
}

template <typename Gfx>
void drawCyberBox(Gfx& gfx, int16_t x, int16_t y, int16_t w, int16_t h, int16_t cut, uint16_t color) {
  gfx.drawFastHLine(x, y, w - cut, color);
  gfx.drawLine(x + w - cut, y, x + w, y + cut, color);
  gfx.drawFastVLine(x + w, y + cut, h - cut * 2, color);
  gfx.drawLine(x + w, y + h - cut, x + w - cut, y + h, color);
  gfx.drawFastHLine(x + cut, y + h, w - cut * 2, color);
  gfx.drawLine(x, y + h - cut, x + cut, y + h, color);
  gfx.drawFastVLine(x, y + cut, h - cut * 2, color);
  gfx.drawLine(x, y + cut, x + cut, y, color);
}

template <typename Gfx>
void drawCornerBox(Gfx& gfx, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  constexpr int16_t len = 14;
  gfx.drawFastHLine(x, y, len, color);
  gfx.drawFastVLine(x, y, len, color);
  gfx.drawFastHLine(x + w - len, y, len, color);
  gfx.drawFastVLine(x + w, y, len, color);
  gfx.drawFastHLine(x, y + h, len, color);
  gfx.drawFastVLine(x, y + h - len, len, color);
  gfx.drawFastHLine(x + w - len, y + h, len, color);
  gfx.drawFastVLine(x + w, y + h - len, len, color);
  gfx.fillRect(x - 1, y - 1, 3, 3, color);
  gfx.fillRect(x + w - 1, y - 1, 3, 3, color);
  gfx.fillRect(x - 1, y + h - 1, 3, 3, color);
  gfx.fillRect(x + w - 1, y + h - 1, 3, 3, color);
}

template <typename Gfx>
void drawSegments(Gfx& gfx, int16_t x, int16_t y, uint8_t percent, uint8_t segments, uint16_t color) {
  uint8_t active = map(constrain(percent, 0, 100), 0, 100, 0, segments);
  for (uint8_t i = 0; i < segments; ++i) {
    gfx.fillRect(x + i * 7, y, 5, 9, i < active ? color : CYAN_DARK);
  }
}

void drawAgentIconOn(lgfx::LGFX_Sprite& canvas, int16_t x, int16_t y, const String& name, uint16_t color) {
  canvas.drawRoundRect(x, y, 16, 14, 2, color);
  canvas.drawFastHLine(x + 4, y + 11, 8, color);
  canvas.setTextFont(1);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(color, BLACK);
  canvas.drawString(name.substring(0, 1), x + 8, y + 6);
  canvas.setTextDatum(top_left);
}

uint16_t hexSeed(uint32_t value) {
  return static_cast<uint16_t>((value * 1103515245UL + 12345UL) >> 16);
}
}  // namespace

void Ui::begin() {
  touch_.begin();
  tickerCanvas().setColorDepth(16);
  tickerCanvas().createSprite(224, 12);
  statusCanvas().setColorDepth(16);
  statusCanvas().createSprite(220, 54);
  usageCanvas().setColorDepth(16);
  usageCanvas().createSprite(216, 174);
  waveCanvas().setColorDepth(16);
  waveCanvas().createSprite(216, 54);

  usageCount_ = min(static_cast<uint8_t>(6), kAgentUsageCount);
  for (uint8_t i = 0; i < usageCount_; ++i) usages_[i] = usages[i];
  drawHome();
}

void Ui::loop() {
  handleTouch();

  if (page_ == Page::Home && usageCount_ > 2 && millis() - lastUsageRotateMs_ > 3500) {
    usageOffset_ = (usageOffset_ + 1) % usageCount_;
    usageDirty_ = true;
    lastUsageRotateMs_ = millis();
  }

  if (pageDirty_) {
    drawActivePage();
    pageDirty_ = false;
  }

  if (usageDirty_) {
    if (page_ == Page::Home) {
      drawStatus();
      drawUsage();
    } else if (page_ == Page::Detail) {
      drawDetailContent();
    } else if (page_ == Page::SysDiagnostic) {
      drawSysDiagnosticContent();
    } else if (page_ == Page::TokenMetrics) {
      drawTokenMetricsContent();
    } else {
      drawActivePage();
    }
    usageDirty_ = false;
  }

  if (page_ == Page::Home && millis() - lastTickerMs_ > 140) {
    drawTicker();
    lastTickerMs_ = millis();
  }

  if (page_ == Page::Home && millis() - lastLogMs_ > 2400) {
    appendHardcoreLog();
    drawUsage();
    lastLogMs_ = millis();
  }

  if (page_ == Page::Home && millis() - lastStreamMs_ > 850) {
    drawDataStream();
    lastStreamMs_ = millis();
  }

}

void Ui::setHostTime(const String& time, const String& date) {
  (void)time;
  (void)date;
  hostSeen_ = true;
  usageDirty_ = true;
}

void Ui::setSystem(uint8_t load, uint8_t mem, uint8_t disk, uint16_t ping, uint8_t statusCode) {
  sysLoad_ = constrain(load, 0, 100);
  sysMem_ = constrain(mem, 0, 100);
  sysDisk_ = constrain(disk, 0, 100);
  sysPing_ = ping;
  statusCode_ = statusCode;
  hostSeen_ = true;
  cpuHistory_[historyCursor_] = sysLoad_;
  memHistory_[historyCursor_] = sysMem_;
  historyCursor_ = (historyCursor_ + 1) % 22;
  appendHardcoreLog();
  usageDirty_ = true;
}

void Ui::setUsages(const AgentUsage* usages, uint8_t count, const String& window) {
  usageCount_ = min(static_cast<uint8_t>(6), count);
  for (uint8_t i = 0; i < usageCount_; ++i) usages_[i] = usages[i];
  usageWindow_ = window.length() > 0 ? window : "DAY";
  usageOffset_ = 0;
  usageDirty_ = true;
}

void Ui::drawHome() {
  drawStatic();
  drawTicker();
  drawStatus();
  drawUsage();
  drawDataStream();
}

void Ui::setPage(uint8_t page) {
  switch (page) {
    case 0:
      page_ = Page::Home;
      break;
    case 1:
      page_ = Page::SysDiagnostic;
      break;
    case 2:
      page_ = Page::TokenMetrics;
      break;
    case 3:
      page_ = Page::Home;
      break;
    default:
      return;
  }
  pageDirty_ = true;
}

void Ui::drawActivePage() {
  switch (page_) {
    case Page::Home:
      drawHome();
      break;
    case Page::SysDiagnostic:
      drawSysDiagnostic();
      break;
    case Page::TokenMetrics:
      drawTokenMetrics();
      break;
    case Page::Detail:
      drawDetail();
      break;
  }
}

void Ui::drawStatic() {
  display.fillScreen(BLACK);
  for (int16_t x = 20; x < W; x += 20) display.drawFastVLine(x, 0, H, GRID);
  for (int16_t y = 20; y < H; y += 20) display.drawFastHLine(0, y, W, GRID);
  display.drawRect(2, 2, W - 4, H - 4, CYAN_DIM);
  display.drawRect(5, 5, W - 10, H - 10, CYAN_DARK);
  drawHeader();

  for (int16_t x = 12; x < 228; x += 12) {
    display.drawLine(x, 86, x + 6, 92, PURPLE);
  }

  drawCyberBox(display, 10, 96, 220, 202, 8, CYAN);
  display.drawFastHLine(18, 121, 204, CYAN_DIM);
  display.drawFastHLine(10, 304, 220, CYAN_DARK);

  display.setTextFont(2);
  display.setTextDatum(top_left);
  display.setTextColor(TEXT, BLACK);
  display.drawString("[AGENT ACTIVITY]", 18, 103);
  staticDrawn_ = true;
  usageDirty_ = true;
}

void Ui::drawHeader() {
  display.fillRect(8, 8, 224, 18, BLACK);
  display.drawRect(8, 8, 224, 18, CYAN);
  display.drawFastHLine(10, 31, 220, CYAN);
}

void Ui::drawTicker() {
  auto& canvas = tickerCanvas();
  canvas.fillSprite(BLACK);
  const String ticker = "> CCUSAGE AGENT BUS OK >> AGENT ACTIVITY STREAM >> USB SERIAL LOCKED >> ";
  int16_t width = ticker.length() * 6;
  int16_t x = 224 - tickerOffset_;
  canvas.setTextFont(1);
  canvas.setTextDatum(top_left);
  canvas.setTextColor(CYAN, BLACK);
  canvas.drawString(ticker, x, 3);
  canvas.drawString(ticker, x + width, 3);
  tickerOffset_ = (tickerOffset_ + 1) % width;
  canvas.pushSprite(8, 11);
}

void Ui::drawStatus() {
  if (!staticDrawn_) return;
  auto& canvas = statusCanvas();
  canvas.fillSprite(BLACK);
  for (int16_t x = 8; x < 220; x += 14) canvas.drawPixel(x, 2, GRID);
  canvas.setTextFont(1);
  canvas.setTextDatum(top_left);

  uint16_t loadColor = sysLoad_ > 85 || statusCode_ > 0 ? ORANGE : CYAN;
  uint16_t diskColor = sysDisk_ > 88 ? ORANGE : GREEN;
  canvas.setTextColor(loadColor, BLACK);
  canvas.drawString("LOAD", 5, 5);
  drawSegments(canvas, 46, 4, sysLoad_, 18, loadColor);
  canvas.drawRightString(String(sysLoad_) + "%", 216, 4);

  canvas.setTextColor(PURPLE, BLACK);
  canvas.drawString("MEM", 5, 21);
  drawSegments(canvas, 46, 20, sysMem_, 18, PURPLE);
  canvas.drawRightString(String(sysMem_) + "%", 216, 20);

  canvas.setTextColor(diskColor, BLACK);
  canvas.drawString("DISK", 5, 37);
  drawSegments(canvas, 46, 36, sysDisk_, 18, diskColor);
  canvas.drawRightString(String(sysDisk_) + "%", 216, 36);
  canvas.drawFastHLine(0, 52, 220, CYAN_DARK);
  canvas.pushSprite(10, 34);
}

void Ui::drawUsage() {
  auto& canvas = usageCanvas();
  canvas.fillSprite(BLACK);
  for (int16_t x = 8; x < 216; x += 16) {
    for (int16_t y = 8; y < 168; y += 16) canvas.drawPixel(x, y, GRID);
  }
  drawWindowTabs();

  if (usageCount_ == 0) {
    canvas.setTextFont(2);
    canvas.setTextDatum(top_left);
    canvas.setTextColor(TEXT_MUTED, BLACK);
    canvas.drawString("> NO LOCAL AGENT DETECTED", 8, 38);
    canvas.pushSprite(12, 124);
    return;
  }

  for (uint8_t visible = 0; visible < min(static_cast<uint8_t>(3), usageCount_); ++visible) {
    uint8_t index = (usageOffset_ + visible) % usageCount_;
    const AgentUsage& usage = usages_[index];
    uint16_t color = agentColor(index);
    int16_t y = 6 + visible * 30;
    drawCyberBox(canvas, 6, y, 204, 25, 5, color);
    canvas.setTextFont(2);
    canvas.setTextDatum(top_left);
    drawAgentIconOn(canvas, 12, y + 5, usage.name, color);
    canvas.setTextColor(TEXT, BLACK);
    canvas.drawString(usage.name, 33, y + 4);
    canvas.setTextColor(TEXT_MUTED, BLACK);
    canvas.drawRightString(usage.status.substring(0, 8), 143, y + 4);
    canvas.setTextColor(TEXT, BLACK);
    canvas.drawRightString(String(usage.percent) + "%", 202, y + 4);
    canvas.fillRect(33, y + 18, 132, 4, CYAN_DARK);
    int16_t fillW = map(usage.percent, 0, 100, 0, 132);
    if (fillW > 0) canvas.fillRect(33, y + 18, fillW, 4, color);
  }

  if (usageCount_ > 2) {
    for (uint8_t i = 0; i < usageCount_; ++i) {
      canvas.fillCircle(206 - i * 8, 160, 2, i == usageOffset_ ? CYAN : CYAN_DARK);
    }
  }
  canvas.setTextFont(1);
  canvas.setTextColor(TEXT_MUTED, BLACK);
  for (uint8_t i = 0; i < 3; ++i) {
    canvas.drawString(logs_[i].substring(0, 25), 8, 102 + i * 10);
  }
  canvas.setTextColor(CYAN, BLACK);
  canvas.drawString("BUS:OK", 8, 154);
  canvas.drawString("RX:" + String(hostSeen_ ? 1 : 0), 72, 154);
  canvas.drawString("AGT:" + String(usageCount_), 122, 154);
  canvas.drawString("REL:" + String(averageUsage()) + "%", 170, 154);
  canvas.pushSprite(12, 124);
}

void Ui::drawWindowTabs() {
  const char* labels[] = {"DAY", "7D", "ALL"};
  const int16_t x0 = 118;
  const int16_t y = 102;
  const int16_t widths[] = {34, 28, 38};

  display.fillRect(x0 - 2, y - 1, 112, 18, BLACK);
  int16_t x = x0;
  for (uint8_t i = 0; i < 3; ++i) {
    String label(labels[i]);
    bool active = usageWindow_.equalsIgnoreCase(label);
    uint16_t color = label == "DAY" ? PURPLE : CYAN;
    uint16_t border = active ? color : CYAN_DARK;
    uint16_t bg = active ? color : BLACK;
    uint16_t fg = active ? BLACK : TEXT_MUTED;

    display.drawRect(x, y, widths[i], 15, border);
    if (active) {
      display.fillRect(x + 2, y + 2, widths[i] - 4, 11, bg);
      display.drawFastHLine(x + 2, y + 1, widths[i] - 4, TEXT);
    }
    display.setTextDatum(middle_center);
    display.setTextFont(1);
    display.setTextColor(fg, active ? bg : BLACK);
    display.drawString(label, x + widths[i] / 2, y + 7);
    x += widths[i] + 3;
  }
  display.setTextDatum(top_left);
  display.setTextFont(2);
}

void Ui::drawUsageRow(int16_t y, const AgentUsage& usage, uint16_t color) {
  drawCyberBox(display, 18, y, 204, 25, 5, color);
  display.setTextFont(2);
  display.setTextDatum(top_left);
  drawAgentIcon(24, y + 5, usage.name, color);
  display.setTextColor(TEXT, BLACK);
  display.drawString(usage.name, 45, y + 4);
  display.setTextColor(TEXT_MUTED, BLACK);
  display.drawRightString(usage.status.substring(0, 8), 155, y + 4);
  display.setTextColor(TEXT, BLACK);
  display.drawRightString(String(usage.percent) + "%", 214, y + 4);
  display.fillRect(45, y + 18, 132, 4, CYAN_DARK);
  int16_t fillW = map(usage.percent, 0, 100, 0, 132);
  if (fillW > 0) display.fillRect(45, y + 18, fillW, 4, color);
}

void Ui::drawAgentIcon(int16_t x, int16_t y, const String& name, uint16_t color) {
  display.drawRoundRect(x, y, 16, 14, 2, color);
  display.drawFastHLine(x + 4, y + 11, 8, color);
  display.setTextFont(1);
  display.setTextDatum(middle_center);
  display.setTextColor(color, BLACK);
  display.drawString(name.substring(0, 1), x + 8, y + 6);
  display.setTextDatum(top_left);
}

void Ui::drawMiniIcon(int16_t x, int16_t y, uint8_t type, uint16_t color, uint16_t bg) {
  (void)x;
  (void)y;
  (void)type;
  (void)color;
  (void)bg;
}

void Ui::drawDataStream() {
  display.fillRect(10, 305, 220, 13, BLACK);
  display.setTextFont(2);
  display.setTextDatum(top_left);
  display.setTextColor(TEXT_MUTED, BLACK);
  display.drawString(hostSeen_ ? "USB RX OK" : "WAIT USB", 14, 307);
  display.drawRightString("L:" + String(sysLoad_) + " D:" + String(sysDisk_), 228, 307);
}

void Ui::drawDetail() {
  display.fillScreen(BLACK);
  for (int16_t x = 20; x < W; x += 20) display.drawFastVLine(x, 0, H, GRID);
  for (int16_t y = 20; y < H; y += 20) display.drawFastHLine(0, y, W, GRID);
  display.drawRect(2, 2, W - 4, H - 4, CYAN_DIM);
  display.drawRect(5, 5, W - 10, H - 10, CYAN_DARK);

  String selectedName = usageCount_ > 0 ? usages_[min(selectedUsageIndex_, static_cast<uint8_t>(usageCount_ - 1))].name : String("Agent");
  drawSubpageHeader(selectedName + " DETAIL");

  drawCyberBox(display, 10, 45, 220, 110, 8, CYAN);
  drawCyberBox(display, 10, 172, 220, 94, 8, PURPLE);

  display.setTextColor(TEXT, BLACK);
  display.drawString("[HISTORY SIGNAL]", 24, 184);

  display.setTextFont(1);
  display.setTextColor(TEXT_MUTED, BLACK);
  display.drawString("ccusage local data source", 18, 286);
  display.drawString("not official remaining quota", 18, 298);

  renderedDetailIndex_ = 255;
  renderedDetailPercent_ = 255;
  renderedDetailWindow_ = "";
  renderedDetailStatus_ = "";
  drawDetailContent();
}

void Ui::drawDetailContent() {
  uint8_t safeIndex = usageCount_ > 0 ? min(selectedUsageIndex_, static_cast<uint8_t>(usageCount_ - 1)) : 0;
  String selectedName = usageCount_ > 0 ? usages_[safeIndex].name : String("Agent");
  String status = usageCount_ > 0 ? usages_[safeIndex].status : String("idle");
  uint8_t percent = usageCount_ > 0 ? usages_[safeIndex].percent : 0;
  uint16_t color = agentColor(safeIndex);
  if (renderedDetailIndex_ == safeIndex && renderedDetailPercent_ == percent && renderedDetailWindow_ == usageWindow_ &&
      renderedDetailStatus_ == status) {
    return;
  }

  display.fillRect(22, 56, 184, 82, BLACK);
  display.setTextFont(2);
  display.setTextDatum(top_left);
  display.setTextColor(TEXT, BLACK);
  display.drawString(selectedName, 24, 58);
  display.setTextColor(TEXT_MUTED, BLACK);
  display.drawString("WINDOW: " + usageWindow_, 24, 78);
  display.drawString("STATUS: " + status, 24, 98);
  display.setTextColor(color, BLACK);
  display.drawRightString(String(percent) + "%", 204, 98);
  display.fillRect(24, 124, 176, 8, CYAN_DARK);
  display.fillRect(24, 124, map(percent, 0, 100, 0, 176), 8, color);

  display.fillRect(22, 198, 184, 54, BLACK);
  for (uint8_t i = 0; i < 8; ++i) {
    uint8_t v = (percent + i * 13 + safeIndex * 9) % 100;
    int16_t h = map(v, 0, 100, 8, 48);
    display.fillRect(32 + i * 22, 250 - h, 12, h, i % 2 ? color : CYAN);
  }

  display.setTextFont(1);
  display.setTextColor(TEXT_MUTED, BLACK);
  display.fillRect(18, 266, 204, 14, BLACK);
  display.drawString("0x" + String(0x1000A000UL + safeIndex * 0x240UL, HEX) + ": " + selectedName.substring(0, 8) + "_ONLY", 18, 268);
  renderedDetailIndex_ = safeIndex;
  renderedDetailPercent_ = percent;
  renderedDetailWindow_ = usageWindow_;
  renderedDetailStatus_ = status;
}

void Ui::drawSubpageHeader(const String& title) {
  display.fillRect(8, 8, 224, 22, BLACK);
  display.drawRect(8, 8, 58, 18, CYAN);
  display.setTextFont(2);
  display.setTextDatum(top_left);
  display.setTextColor(CYAN, BLACK);
  display.drawString("< BACK", 13, 10);
  display.setTextColor(TEXT, BLACK);
  display.drawString("[" + title.substring(0, 15) + "]", 74, 10);
  display.drawFastHLine(10, 31, 220, CYAN);
}

void Ui::drawSysDiagnostic() {
  display.fillScreen(BLACK);
  for (int16_t x = 12; x < W; x += 12) {
    for (int16_t y = 28; y < H - 20; y += 12) display.drawPixel(x, y, GRID);
  }
  display.drawRect(2, 2, W - 4, H - 4, CYAN_DIM);
  drawSubpageHeader("SYS DIAGNOSTIC");

  display.setTextColor(TEXT, BLACK);
  display.drawString("[HISTORICAL INTERLACE]", 16, 120);
  drawCyberBox(display, 10, 138, 220, 150, 8, CYAN_DARK);
  display.setTextFont(1);
  display.setTextColor(TEXT_MUTED, BLACK);
  display.drawString("100|", 16, 146);
  display.drawString(" 50|", 16, 206);
  display.drawString("  0|", 16, 270);
  display.drawFastHLine(40, 270, 176, CYAN_DARK);

  renderedSysLoad_ = 255;
  renderedSysMem_ = 255;
  renderedSysDisk_ = 255;
  renderedSysHistoryCursor_ = 255;
  drawSysDiagnosticContent();

  display.setTextFont(2);
  display.setTextColor(TEXT_MUTED, BLACK);
  display.drawString("UPTIME: USB", 12, 303);
  display.drawRightString("CORE:" + String(ESP.getCpuFreqMHz() / 30), 228, 303);
}

void Ui::drawSysDiagnosticContent() {
  if (renderedSysLoad_ == sysLoad_ && renderedSysMem_ == sysMem_ && renderedSysDisk_ == sysDisk_ &&
      renderedSysHistoryCursor_ == historyCursor_) {
    return;
  }

  const char* labels[] = {"LOAD AVG", "MEM USED", "DISK USED"};
  uint8_t vals[] = {sysLoad_, sysMem_, sysDisk_};
  display.fillRect(12, 42, 216, 68, BLACK);
  display.setTextFont(2);
  display.setTextDatum(top_left);
  for (uint8_t r = 0; r < 3; ++r) {
    int16_t y = 44 + r * 22;
    uint16_t color = vals[r] > 85 ? ORANGE : (r == 1 ? PURPLE : CYAN);
    display.setTextColor(color, BLACK);
    display.drawString(labels[r], 14, y);
    drawSegments(display, 82, y + 3, vals[r], 20, color);
    display.drawRightString(String(vals[r]) + "%", 226, y);
  }

  display.fillRect(41, 146, 176, 122, BLACK);
  display.drawFastHLine(40, 270, 176, CYAN_DARK);
  for (uint8_t i = 1; i < 22; ++i) {
    uint8_t a = (historyCursor_ + i - 1) % 22;
    uint8_t b = (historyCursor_ + i) % 22;
    int16_t x1 = 42 + (i - 1) * 8;
    int16_t x2 = 42 + i * 8;
    display.drawLine(x1, 268 - map(cpuHistory_[a], 0, 100, 0, 116), x2, 268 - map(cpuHistory_[b], 0, 100, 0, 116), CYAN);
    display.drawLine(x1, 268 - map(memHistory_[a], 0, 100, 0, 116), x2, 268 - map(memHistory_[b], 0, 100, 0, 116), PURPLE);
  }

  renderedSysLoad_ = sysLoad_;
  renderedSysMem_ = sysMem_;
  renderedSysDisk_ = sysDisk_;
  renderedSysHistoryCursor_ = historyCursor_;
}

void Ui::drawTokenMetrics() {
  display.fillScreen(BLACK);
  for (int16_t x = 12; x < W; x += 12) {
    for (int16_t y = 28; y < H - 20; y += 12) display.drawPixel(x, y, GRID);
  }
  display.drawRect(2, 2, W - 4, H - 4, CYAN_DIM);
  drawSubpageHeader("TOKEN METRICS");

  display.setTextFont(2);
  display.setTextColor(TEXT, BLACK);
  display.drawString("LOAD", 118, 54);
  drawCyberBox(display, 10, 122, 220, 84, 8, CYAN);
  display.drawString("[INFERENCE SPECTRUM]", 20, 218);
  display.setTextColor(TEXT_MUTED, BLACK);
  display.drawString("AGENT STATUS: STREAM", 12, 303);

  renderedTokenIndex_ = 255;
  renderedTokenLoad_ = 255;
  renderedTokenWindow_ = "";
  drawTokenMetricsContent();
}

void Ui::drawTokenMetricsContent() {
  uint8_t focusIndex = selectedUsageIndex_;
  if (usageCount_ > 0) {
    focusIndex = min(focusIndex, static_cast<uint8_t>(usageCount_ - 1));
    for (uint8_t i = 0; i < usageCount_; ++i) {
      if (usages_[i].percent > 0) {
        focusIndex = i;
        break;
      }
    }
  }
  String focusAgent = usageCount_ > 0 ? usages_[focusIndex].name : String("Agent");
  uint8_t focusLoad = usageCount_ > 0 ? usages_[focusIndex].percent : 0;
  if (renderedTokenIndex_ == focusIndex && renderedTokenLoad_ == focusLoad && renderedTokenWindow_ == usageWindow_) {
    return;
  }

  display.fillRect(18, 42, 204, 76, BLACK);
  display.setTextFont(7);
  display.setTextColor(focusLoad > 85 ? ORANGE : CYAN, BLACK);
  display.drawString(String(focusLoad), 18, 42);
  display.setTextFont(2);
  display.setTextColor(TEXT, BLACK);
  display.drawString("LOAD", 118, 54);
  display.drawString("WINDOW " + usageWindow_, 118, 74);
  display.drawString(usageCount_ > 0 ? "ACTIVE " + focusAgent : "NO AGENT", 18, 100);

  display.fillRect(20, 136, 194, 62, BLACK);
  display.setTextFont(1);
  display.setTextColor(TEXT_MUTED, BLACK);
  for (uint8_t i = 0; i < 5; ++i) {
    display.drawString(logs_[i % 3].substring(0, 11) + " TOKEN_GEN [" + focusAgent.substring(0, 6) + "]", 20, 136 + i * 13);
  }

  display.fillRect(12, 232, 216, 60, BLACK);
  for (uint8_t i = 0; i < 12; ++i) {
    int16_t h = map((focusLoad + i * 17 + focusIndex * 11) % 100, 0, 100, 8, 58);
    display.fillRect(15 + i * 18, 290 - h, 10, h, PURPLE);
  }
  renderedTokenIndex_ = focusIndex;
  renderedTokenLoad_ = focusLoad;
  renderedTokenWindow_ = usageWindow_;
}

void Ui::handleTouch() {
  TouchPoint point = touch_.read();
  bool down = point.pressed;
  if (down && !touchWasDown_) {
    if (page_ == Page::Home) {
      if (point.y >= 34 && point.y <= 82) {
        page_ = Page::SysDiagnostic;
        pageDirty_ = true;
      } else if (point.x >= 18 && point.x <= 222 && point.y >= 130 && point.y <= 215 && usageCount_ > 0) {
        uint8_t visibleCount = min(static_cast<uint8_t>(3), usageCount_);
        int16_t row = point.y < 146 ? 0 : 1;
        if (point.y >= 184) row = 2;
        if (row >= visibleCount) return;
        int selected = usageOffset_ + static_cast<int>(row);
        selectedUsageIndex_ = constrain(selected, 0, usageCount_ - 1) % usageCount_;
        page_ = Page::Detail;
        pageDirty_ = true;
      } else if (point.y >= 96 && point.y <= 124) {
        page_ = Page::TokenMetrics;
        pageDirty_ = true;
      }
    } else {
      if (point.x <= 128 && point.y <= 58) {
        page_ = Page::Home;
        pageDirty_ = true;
      }
    }
  }
  touchWasDown_ = down;
}

void Ui::appendHardcoreLog() {
  static const char* verbs[] = {"FETCH SUCCESS", "CCUSAGE_SYNC", "TOKEN_SCAN", "CACHE_READ", "MODEL_TRACE", "FRAME_OK"};
  uint32_t seed = millis() ^ (static_cast<uint32_t>(sysLoad_) << 12) ^ (static_cast<uint32_t>(sysMem_) << 4);
  char line[32];
  snprintf(line, sizeof(line), "0x%08lX: %s", static_cast<unsigned long>(0x1000A000UL + (hexSeed(seed) * 16UL)), verbs[seed % 6]);
  logs_[logCursor_] = line;
  logCursor_ = (logCursor_ + 1) % 3;
}

uint8_t Ui::averageUsage() const {
  uint16_t total = 0;
  uint8_t known = 0;
  for (uint8_t i = 0; i < usageCount_; ++i) {
    total += usages_[i].percent;
    known++;
  }
  return known == 0 ? 0 : total / known;
}
