#include "serial/SerialProtocol.h"

namespace {
constexpr uint8_t kMaxAgents = 6;

int boundedPercent(const char* value) {
  int parsed = atoi(value);
  if (parsed < -1) return -1;
  if (parsed > 100) return 100;
  return parsed;
}

String displayName(const char* raw) {
  String value(raw);
  value.trim();
  value.toLowerCase();
  if (value == "codex") return "Codex";
  if (value == "claude") return "Claude";
  if (value == "opencode") return "OpenCode";
  if (value == "gemini") return "Gemini";
  if (value == "qwen") return "Qwen";
  if (value == "copilot") return "Copilot";
  if (value == "amp") return "Amp";
  if (value == "goose") return "Goose";
  if (value == "kimi") return "Kimi";
  if (value == "droid") return "Droid";
  return value.substring(0, 10);
}
}  // namespace

void SerialProtocol::begin() {
  Serial.println("$HELLO,agent-deck,1");
}

void SerialProtocol::loop() {
  while (Serial.available() > 0) {
    char ch = static_cast<char>(Serial.read());
    if (ch == '\n') {
      handleLine(buffer_);
      buffer_ = "";
    } else if (ch != '\r' && buffer_.length() < 480) {
      buffer_ += ch;
    }
  }
}

void SerialProtocol::handleLine(const String& line) {
  if (line.startsWith("$PAGE,")) {
    ui_.setPage(constrain(line.substring(6).toInt(), 0, 3));
    return;
  }

  if (!line.startsWith("$USG,")) return;

  char frame[481];
  line.toCharArray(frame, sizeof(frame));

  char* cursor = frame;
  char* token = strtok(cursor, ",");
  if (token == nullptr || strcmp(token, "$USG") != 0) return;

  token = strtok(nullptr, ",");
  if (token == nullptr) return;
  String window(token);

  token = strtok(nullptr, ",");
  if (token == nullptr) return;
  uint8_t load = constrain(atoi(token), 0, 100);

  token = strtok(nullptr, ",");
  if (token == nullptr) return;
  uint8_t mem = constrain(atoi(token), 0, 100);

  token = strtok(nullptr, ",");
  if (token == nullptr) return;
  uint16_t ping = max(0, atoi(token));

  token = strtok(nullptr, ",");
  if (token == nullptr) return;
  uint8_t statusCode = constrain(atoi(token), 0, 2);

  uint8_t disk = 0;
  AgentUsage rows[kMaxAgents];
  uint8_t count = 0;
  while (count < kMaxAgents) {
    token = strtok(nullptr, ",");
    if (token == nullptr) break;
    char* equal = strchr(token, '=');
    if (equal == nullptr) {
      disk = constrain(atoi(token), 0, 100);
      continue;
    }
    *equal = '\0';
    const char* name = token;
    const char* value = equal + 1;
    int percent = boundedPercent(value);
    if (percent < 0) continue;
    rows[count].name = displayName(name);
    rows[count].percent = percent;
    rows[count].status = percent > 0 ? "active" : "idle";
    count++;
  }

  ui_.setSystem(load, mem, disk, ping, statusCode);
  ui_.setUsages(rows, count, window);
}
