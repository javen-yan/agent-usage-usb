from pathlib import Path
import shutil

Import("env")

ROOT = Path(env.subst("$PROJECT_DIR"))
OUT = ROOT / "include" / "generated" / "AgentUsageData.h"


def installed_codex():
    return shutil.which("codex") or Path("/Applications/ChatGPT.app/Contents/Resources/codex").exists()


def installed_claude():
    return shutil.which("claude")


def installed_trae():
    return shutil.which("trae") or Path("/Applications/Trae.app").exists()


agents = []
if installed_codex():
    agents.append(("Codex", 0, "installed"))
if installed_claude():
    agents.append(("Claude", 0, "installed"))
if installed_trae():
    agents.append(("Trae", 0, "installed"))

OUT.parent.mkdir(parents=True, exist_ok=True)
rows = ",\n".join(f'    {{"{name}", {percent}, "{status}"}}' for name, percent, status in agents)
if not rows:
    rows = '    {"No Agent", 0, "not detected"}'

OUT.write_text(
    "#pragma once\n\n"
    f"constexpr uint8_t kAgentUsageCount = {max(1, len(agents))};\n"
    "AgentUsage usages[] = {\n"
    f"{rows}\n"
    "};\n",
    encoding="utf-8",
)

print(f"Generated {OUT} with {max(1, len(agents))} row(s)")
