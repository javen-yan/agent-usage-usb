package main

import (
	"bufio"
	"context"
	"encoding/json"
	"flag"
	"fmt"
	"math"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"time"

	"go.bug.st/serial"
)

const defaultBaud = 115200
const defaultInterval = 5 * time.Second

var version = "dev"

type Agent struct {
	Name    string `json:"name"`
	Source  string `json:"source"`
	Percent int    `json:"percent"`
	Status  string `json:"status"`
}

type Payload struct {
	Type   string  `json:"type"`
	Time   string  `json:"time"`
	Date   string  `json:"date"`
	Window string  `json:"window"`
	Load   int     `json:"load"`
	Mem    int     `json:"mem"`
	Disk   int     `json:"disk"`
	Ping   int     `json:"ping"`
	Status int     `json:"status"`
	Agents []Agent `json:"agents"`
}

type Config struct {
	Port     string
	Baud     int
	Interval time.Duration
	Window   string
}

func main() {
	configPath := flag.String("config", defaultConfigPath(), "config file path")
	port := flag.String("port", "", "serial port, for example COM3 or /dev/cu.usbserial-120")
	baud := flag.Int("baud", 0, "serial baud rate")
	interval := flag.Duration("interval", 0, "send interval")
	window := flag.String("window", "", "usage window: CYCLE, DAY, 7D, ALL")
	page := flag.Int("page", -1, "page to show: -1 keep current, 0 dashboard, 1 sys, 2 token")
	initConfig := flag.Bool("init-config", false, "write a sample config file and exit")
	listPorts := flag.Bool("list-ports", false, "list serial ports and exit")
	showVersion := flag.Bool("version", false, "print version and exit")
	once := flag.Bool("once", false, "print one payload and exit")
	flag.Parse()

	if *showVersion {
		fmt.Println(version)
		return
	}

	if *initConfig {
		if err := writeSampleConfig(*configPath); err != nil {
			fmt.Fprintf(os.Stderr, "write config: %v\n", err)
			os.Exit(1)
		}
		fmt.Printf("wrote config: %s\n", *configPath)
		return
	}

	if *listPorts {
		ports, err := serial.GetPortsList()
		if err != nil {
			fmt.Fprintf(os.Stderr, "list ports: %v\n", err)
			os.Exit(1)
		}
		for _, name := range ports {
			fmt.Println(name)
		}
		return
	}

	config := loadConfig(*configPath)
	if *port != "" {
		config.Port = *port
	}
	if *baud > 0 {
		config.Baud = *baud
	}
	if *interval > 0 {
		config.Interval = *interval
	}
	if *window != "" {
		config.Window = *window
	}
	config.applyDefaults()

	if *once {
		payload := collect(normalizeWindow(config.Window, 0))
		fmt.Println(frame(payload))
		return
	}

	mode := &serial.Mode{BaudRate: config.Baud}
	serialPort, err := serial.Open(config.Port, mode)
	if err != nil {
		fmt.Fprintf(os.Stderr, "open serial %q: %v\n", config.Port, err)
		os.Exit(1)
	}
	defer serialPort.Close()

	writer := bufio.NewWriter(serialPort)
	if *page >= 0 {
		time.Sleep(1200 * time.Millisecond)
		_, _ = writer.WriteString(fmt.Sprintf("$PAGE,%d\n", clamp(*page, 0, 2)))
		_ = writer.Flush()
		time.Sleep(120 * time.Millisecond)
	}
	tick := 0
	for {
		payload := collect(normalizeWindow(config.Window, tick))
		_, _ = writer.WriteString(frame(payload) + "\n")
		_ = writer.Flush()
		tick++
		time.Sleep(config.Interval)
	}
}

func (c *Config) applyDefaults() {
	if c.Port == "" {
		c.Port = defaultPort()
	}
	if c.Baud <= 0 {
		c.Baud = defaultBaud
	}
	if c.Interval <= 0 {
		c.Interval = defaultInterval
	}
	if c.Window == "" {
		c.Window = "CYCLE"
	}
}

func defaultPort() string {
	switch runtime.GOOS {
	case "windows":
		return "COM3"
	case "linux":
		return "/dev/ttyUSB0"
	default:
		return "/dev/cu.usbserial-120"
	}
}

func defaultConfigPath() string {
	if runtime.GOOS == "windows" {
		base := os.Getenv("APPDATA")
		if base == "" {
			base = "."
		}
		return filepath.Join(base, "AgentDeck", "config.env")
	}
	home, err := os.UserHomeDir()
	if err != nil {
		return "agentdeck.env"
	}
	return filepath.Join(home, ".agentdeck", "config.env")
}

func loadConfig(path string) Config {
	config := Config{}
	file, err := os.Open(path)
	if err != nil {
		return config
	}
	defer file.Close()

	scanner := bufio.NewScanner(file)
	for scanner.Scan() {
		line := strings.TrimSpace(scanner.Text())
		if line == "" || strings.HasPrefix(line, "#") {
			continue
		}
		key, value, ok := strings.Cut(line, "=")
		if !ok {
			continue
		}
		key = strings.ToLower(strings.TrimSpace(key))
		value = strings.TrimSpace(value)
		switch key {
		case "port":
			config.Port = value
		case "baud":
			if parsed, err := strconv.Atoi(value); err == nil {
				config.Baud = parsed
			}
		case "interval":
			if parsed, err := time.ParseDuration(value); err == nil {
				config.Interval = parsed
			}
		case "window":
			config.Window = value
		}
	}
	return config
}

func writeSampleConfig(path string) error {
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		return err
	}
	sample := strings.Join([]string{
		"# AgentDeck TFT host config",
		"# Windows example: port=COM3",
		"# macOS example: port=/dev/cu.usbserial-120",
		"# Linux example: port=/dev/ttyUSB0",
		"port=" + defaultPort(),
		fmt.Sprintf("baud=%d", defaultBaud),
		"interval=2s",
		"window=CYCLE",
		"",
	}, "\n")
	return os.WriteFile(path, []byte(sample), 0o644)
}

func normalizeWindow(window string, tick int) string {
	value := strings.ToUpper(strings.TrimSpace(window))
	if value == "" || value == "CYCLE" || value == "AUTO" {
		windows := []string{"DAY", "7D", "ALL"}
		return windows[(tick/4)%len(windows)]
	}
	if value == "5H" || value == "24H" || value == "TODAY" {
		return "DAY"
	}
	if value == "WEEK" || value == "7DAY" {
		return "7D"
	}
	switch value {
	case "ALL", "DAY", "7D":
		return value
	default:
		return "DAY"
	}
}

func collect(window string) Payload {
	now := time.Now()
	return Payload{
		Type:   "usage",
		Time:   now.Format("15:04:05"),
		Date:   now.Format("2006-01-02"),
		Window: strings.ToUpper(window),
		Load:   hostLoadPercent(),
		Mem:    hostMemPercent(),
		Disk:   hostDiskPercent(),
		Ping:   0,
		Status: 0,
		Agents: detectAgents(window),
	}
}

func frame(payload Payload) string {
	parts := []string{fmt.Sprintf("$USG,%s,%d,%d,%d,%d,%d",
		payload.Window,
		clamp(payload.Load, 0, 100),
		clamp(payload.Mem, 0, 100),
		max(payload.Ping, 0),
		clamp(payload.Status, 0, 2),
		clamp(payload.Disk, 0, 100),
	)}
	for _, agent := range payload.Agents {
		parts = append(parts, fmt.Sprintf("%s=%d", strings.ToUpper(agent.Source), clamp(agent.Percent, 0, 100)))
	}
	return strings.Join(parts, ",")
}

func detectAgents(window string) []Agent {
	agents := make([]Agent, 0, 6)
	seen := map[string]bool{}
	for _, source := range ccusageDetectedSources() {
		agents = append(agents, Agent{Name: titleAgent(source), Source: source, Percent: usagePercent(source, window), Status: "ccusage"})
		seen[source] = true
		if len(agents) >= 6 {
			return agents
		}
	}
	for _, candidate := range supportedAgents() {
		if len(agents) >= 6 {
			break
		}
		if seen[candidate.Source] {
			continue
		}
		if candidate.Installed() {
			agents = append(agents, Agent{Name: candidate.Name, Source: candidate.Source, Percent: usagePercent(candidate.Source, window), Status: "installed"})
			seen[candidate.Source] = true
		}
	}
	return agents
}

type agentCandidate struct {
	Name    string
	Source  string
	Bin     string
	AppPath string
}

func (a agentCandidate) Installed() bool {
	return installed(a.Bin, a.AppPath)
}

func supportedAgents() []agentCandidate {
	return []agentCandidate{
		{Name: "Codex", Source: "codex", Bin: "codex", AppPath: "/Applications/ChatGPT.app/Contents/Resources/codex"},
		{Name: "Claude", Source: "claude", Bin: "claude"},
		{Name: "OpenCode", Source: "opencode", Bin: "opencode"},
		{Name: "Gemini", Source: "gemini", Bin: "gemini"},
		{Name: "Qwen", Source: "qwen", Bin: "qwen"},
		{Name: "Copilot", Source: "copilot", Bin: "copilot"},
		{Name: "Amp", Source: "amp", Bin: "amp"},
		{Name: "Goose", Source: "goose", Bin: "goose"},
		{Name: "Kimi", Source: "kimi", Bin: "kimi"},
		{Name: "Droid", Source: "droid", Bin: "droid"},
		{Name: "Trae", Source: "trae", Bin: "trae", AppPath: "/Applications/Trae.app"},
	}
}

func titleAgent(source string) string {
	for _, candidate := range supportedAgents() {
		if candidate.Source == source {
			return candidate.Name
		}
	}
	if source == "" {
		return "Agent"
	}
	return strings.ToUpper(source[:1]) + source[1:]
}

func usagePercent(source string, window string) int {
	path, err := exec.LookPath("ccusage")
	if err != nil {
		return 0
	}
	return usageFromCcusage(path, source, window)
}

func ccusageDetectedSources() []string {
	path, err := exec.LookPath("ccusage")
	if err != nil {
		return nil
	}
	ctx, cancel := context.WithTimeout(context.Background(), 1500*time.Millisecond)
	defer cancel()
	cmd := exec.CommandContext(ctx, path, "daily", "--json", "--by-agent", "--offline")
	out, err := cmd.Output()
	if err != nil {
		return nil
	}
	var report struct {
		Daily []struct {
			Agents []struct {
				Agent       string `json:"agent"`
				TotalTokens int64  `json:"totalTokens"`
			} `json:"agents"`
			Metadata struct {
				Agents []string `json:"agents"`
			} `json:"metadata"`
		} `json:"daily"`
	}
	if json.Unmarshal(out, &report) != nil {
		return nil
	}
	totals := map[string]int64{}
	for _, day := range report.Daily {
		for _, agent := range day.Agents {
			if agent.Agent != "" {
				totals[agent.Agent] += agent.TotalTokens
			}
		}
		for _, agent := range day.Metadata.Agents {
			if _, ok := totals[agent]; !ok {
				totals[agent] = 0
			}
		}
	}
	sources := make([]string, 0, len(totals))
	for _, candidate := range supportedAgents() {
		if _, ok := totals[candidate.Source]; ok {
			sources = append(sources, candidate.Source)
		}
	}
	return sources
}

func installed(bin string, appPath string) bool {
	if bin != "" {
		if _, err := exec.LookPath(bin); err == nil {
			return true
		}
	}
	if runtime.GOOS == "darwin" && appPath != "" {
		if _, err := os.Stat(appPath); err == nil {
			return true
		}
	}
	return false
}

type ccusageDailyReport struct {
	Daily  []ccusageDay `json:"daily"`
	Totals ccusageDay   `json:"totals"`
}

type ccusageDay struct {
	Date        string  `json:"date"`
	Period      string  `json:"period"`
	TotalTokens int64   `json:"totalTokens"`
	TotalCost   float64 `json:"totalCost"`
	CostUSD     float64 `json:"costUSD"`
	Agents      []struct {
		Agent       string `json:"agent"`
		TotalTokens int64  `json:"totalTokens"`
	} `json:"agents"`
}

func usageFromCcusage(path string, source string, window string) int {
	ctx, cancel := context.WithTimeout(context.Background(), 1500*time.Millisecond)
	defer cancel()

	args := []string{source, "daily", "--json", "--offline"}
	cmd := exec.CommandContext(ctx, path, args...)
	cmd.Dir = filepath.Dir(os.Args[0])
	out, err := cmd.Output()
	if err != nil {
		return 0
	}
	var report ccusageDailyReport
	if json.Unmarshal(out, &report) != nil {
		return 0
	}
	return percentFromDaily(report, window)
}

func percentFromDaily(report ccusageDailyReport, window string) int {
	if len(report.Daily) == 0 {
		return 0
	}

	today := time.Now().Format("2006-01-02")
	var todayTokens int64
	var weekTokens int64
	var monthTokens int64
	var maxDayTokens int64
	var maxWeekTokens int64
	var maxMonthTokens int64
	cutoff := time.Now().AddDate(0, 0, -6)
	monthCutoff := time.Now().AddDate(0, 0, -29)

	for i, day := range report.Daily {
		tokens := day.TotalTokens
		if tokens > maxDayTokens {
			maxDayTokens = tokens
		}
		dayValue := day.Date
		if dayValue == "" {
			dayValue = day.Period
		}
		if dayValue == today {
			todayTokens = tokens
		}
		if parsed, err := time.Parse("2006-01-02", dayValue); err == nil {
			if !parsed.Before(cutoff) {
				weekTokens += tokens
			}
			if !parsed.Before(monthCutoff) {
				monthTokens += tokens
			}
		}
		var rolling int64
		for j := max(0, i-6); j <= i; j++ {
			rolling += report.Daily[j].TotalTokens
		}
		if rolling > maxWeekTokens {
			maxWeekTokens = rolling
		}
		var rollingMonth int64
		for j := max(0, i-29); j <= i; j++ {
			rollingMonth += report.Daily[j].TotalTokens
		}
		if rollingMonth > maxMonthTokens {
			maxMonthTokens = rollingMonth
		}
	}

	totalTokens := report.Totals.TotalTokens
	if totalTokens == 0 {
		for _, day := range report.Daily {
			totalTokens += day.TotalTokens
		}
	}

	switch strings.ToUpper(window) {
	case "DAY":
		return percentOf(todayTokens, maxDayTokens)
	case "7D":
		return percentOf(weekTokens, maxWeekTokens)
	case "ALL":
		return percentOf(monthTokens, maxMonthTokens)
	default:
		return percentOf(todayTokens, maxDayTokens)
	}
}

func percentOf(value int64, maxValue int64) int {
	if value <= 0 || maxValue <= 0 {
		return 0
	}
	return clamp(int(math.Round(float64(value)/float64(maxValue)*100)), 0, 100)
}

func hostLoadPercent() int {
	switch runtime.GOOS {
	case "darwin":
		return darwinLoadPercent()
	case "linux":
		return linuxLoadPercent()
	case "windows":
		return windowsPercent(`$v=(Get-CimInstance Win32_Processor | Measure-Object -Property LoadPercentage -Average).Average; [math]::Round($v)`)
	default:
		return 0
	}
}

func darwinLoadPercent() int {
	out, err := exec.Command("sysctl", "-n", "vm.loadavg").Output()
	if err != nil {
		return 0
	}
	fields := strings.Fields(strings.Trim(string(out), "{} \n\t"))
	if len(fields) == 0 {
		return 0
	}
	load, err := strconv.ParseFloat(fields[0], 64)
	if err != nil {
		return 0
	}
	cores := runtime.NumCPU()
	if cores <= 0 {
		cores = 1
	}
	return clamp(int(math.Round(load/float64(cores)*100)), 0, 100)
}

func hostMemPercent() int {
	switch runtime.GOOS {
	case "darwin":
		return darwinMemPercent()
	case "linux":
		return linuxMemPercent()
	case "windows":
		return windowsPercent(`$os=Get-CimInstance Win32_OperatingSystem; [math]::Round((($os.TotalVisibleMemorySize-$os.FreePhysicalMemory)/$os.TotalVisibleMemorySize)*100)`)
	default:
		return 0
	}
}

func darwinMemPercent() int {
	out, err := exec.Command("vm_stat").Output()
	if err != nil {
		return 0
	}
	var pageSize int64 = 4096
	var active, inactive, wired, compressed, speculative, free int64
	for _, line := range strings.Split(string(out), "\n") {
		fields := strings.Fields(strings.TrimRight(line, "."))
		if len(fields) < 2 {
			continue
		}
		value, err := strconv.ParseInt(strings.TrimRight(fields[len(fields)-1], "."), 10, 64)
		if err != nil {
			continue
		}
		key := strings.TrimSuffix(line[:strings.Index(line, ":")+1], ":")
		switch key {
		case "Pages active":
			active = value
		case "Pages inactive":
			inactive = value
		case "Pages wired down":
			wired = value
		case "Pages occupied by compressor":
			compressed = value
		case "Pages speculative":
			speculative = value
		case "Pages free":
			free = value
		}
	}
	used := active + wired + compressed
	total := used + inactive + speculative + free
	if total <= 0 {
		_ = pageSize
		return 0
	}
	return clamp(int(used*100/total), 0, 100)
}

func hostDiskPercent() int {
	if runtime.GOOS == "windows" {
		return windowsPercent(`$d=Get-CimInstance Win32_LogicalDisk -Filter "DeviceID='C:'"; [math]::Round((($d.Size-$d.FreeSpace)/$d.Size)*100)`)
	}
	out, err := exec.Command("df", "-k", "/").Output()
	if err != nil {
		return 0
	}
	lines := strings.Split(strings.TrimSpace(string(out)), "\n")
	if len(lines) < 2 {
		return 0
	}
	fields := strings.Fields(lines[len(lines)-1])
	if len(fields) < 5 {
		return 0
	}
	percent, err := strconv.Atoi(strings.TrimSuffix(fields[4], "%"))
	if err != nil {
		return 0
	}
	return clamp(percent, 0, 100)
}

func linuxLoadPercent() int {
	out, err := os.ReadFile("/proc/loadavg")
	if err != nil {
		return 0
	}
	fields := strings.Fields(string(out))
	if len(fields) == 0 {
		return 0
	}
	load, err := strconv.ParseFloat(fields[0], 64)
	if err != nil {
		return 0
	}
	cores := runtime.NumCPU()
	if cores <= 0 {
		cores = 1
	}
	return clamp(int(math.Round(load/float64(cores)*100)), 0, 100)
}

func linuxMemPercent() int {
	out, err := os.ReadFile("/proc/meminfo")
	if err != nil {
		return 0
	}
	values := map[string]int64{}
	for _, line := range strings.Split(string(out), "\n") {
		fields := strings.Fields(line)
		if len(fields) < 2 {
			continue
		}
		value, err := strconv.ParseInt(fields[1], 10, 64)
		if err != nil {
			continue
		}
		values[strings.TrimSuffix(fields[0], ":")] = value
	}
	total := values["MemTotal"]
	available := values["MemAvailable"]
	if total <= 0 || available < 0 {
		return 0
	}
	return clamp(int((total-available)*100/total), 0, 100)
}

func windowsPercent(script string) int {
	ctx, cancel := context.WithTimeout(context.Background(), 2500*time.Millisecond)
	defer cancel()
	out, err := exec.CommandContext(ctx, "powershell", "-NoProfile", "-NonInteractive", "-Command", script).Output()
	if err != nil {
		return 0
	}
	value, err := strconv.Atoi(strings.TrimSpace(string(out)))
	if err != nil {
		return 0
	}
	return clamp(value, 0, 100)
}

func clamp(value, minValue, maxValue int) int {
	if value < minValue {
		return minValue
	}
	if value > maxValue {
		return maxValue
	}
	return value
}
