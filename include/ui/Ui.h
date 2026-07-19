#pragma once

#include <Arduino.h>

#include "touch/TouchInput.h"

struct AgentUsage {
  String name;
  uint8_t percent;
  String status;
};

class Ui {
 public:
  void begin();
  void loop();
  void setHostTime(const String& time, const String& date);
  void setSystem(uint8_t load, uint8_t mem, uint8_t disk, uint16_t ping, uint8_t statusCode);
  void setUsages(const AgentUsage* usages, uint8_t count, const String& window);
  void setPage(uint8_t page);

 private:
  void drawStatic();
  void drawHeader();
  void drawStatus();
  void drawUsage();
  void drawHome();
  void drawDetail();
  void drawDetailContent();
  void drawSubpageHeader(const String& title);
  void drawSysDiagnostic();
  void drawSysDiagnosticContent();
  void drawTokenMetrics();
  void drawTokenMetricsContent();
  void drawActivePage();
  void drawTicker();
  void drawWindowTabs();
  void drawUsageRow(int16_t y, const AgentUsage& usage, uint16_t color);
  void drawAgentIcon(int16_t x, int16_t y, const String& name, uint16_t color);
  void drawMiniIcon(int16_t x, int16_t y, uint8_t type, uint16_t color, uint16_t bg);
  void drawDataStream();
  void handleTouch();
  void appendHardcoreLog();
  uint8_t averageUsage() const;

  enum class Page : uint8_t { Home, SysDiagnostic, TokenMetrics, Detail };

  TouchInput touch_;
  AgentUsage usages_[6];
  uint8_t usageCount_ = 0;
  String usageWindow_ = "DAY";
  uint8_t sysLoad_ = 0;
  uint8_t sysMem_ = 0;
  uint8_t sysDisk_ = 0;
  uint16_t sysPing_ = 0;
  uint8_t statusCode_ = 0;
  bool hostSeen_ = false;
  Page page_ = Page::Home;
  bool touchWasDown_ = false;
  bool pageDirty_ = true;
  uint32_t lastTickerMs_ = 0;
  uint32_t lastStreamMs_ = 0;
  uint32_t lastUsageRotateMs_ = 0;
  uint32_t lastLogMs_ = 0;
  uint8_t tickerOffset_ = 0;
  uint8_t usageOffset_ = 0;
  uint8_t selectedUsageIndex_ = 0;
  String logs_[3] = {"0x0000FF10: CCUSAGE_INIT", "0x7FFF4E2A: FETCH SUCCESS", "0x00A4F2C0: TOKEN_LOAD"};
  uint8_t cpuHistory_[22] = {};
  uint8_t memHistory_[22] = {};
  uint8_t historyCursor_ = 0;
  uint8_t logCursor_ = 0;
  uint8_t renderedDetailIndex_ = 255;
  uint8_t renderedDetailPercent_ = 255;
  String renderedDetailWindow_;
  String renderedDetailStatus_;
  uint8_t renderedTokenIndex_ = 255;
  uint8_t renderedTokenLoad_ = 255;
  String renderedTokenWindow_;
  uint8_t renderedSysLoad_ = 255;
  uint8_t renderedSysMem_ = 255;
  uint8_t renderedSysDisk_ = 255;
  uint8_t renderedSysHistoryCursor_ = 255;
  bool staticDrawn_ = false;
  bool usageDirty_ = true;
};
