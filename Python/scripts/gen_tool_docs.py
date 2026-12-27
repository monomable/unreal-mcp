"""Regenerate Docs/Tools/TOOL_REFERENCE.md from the actual source.

The hand-written docs under Docs/Tools/ drift: tools get added to Python without a
doc entry, and names stay in the docs after the tool is renamed or disabled. This
script reads the truth out of the source instead:

  * every function registered with @mcp.tool() in Python/tools/*.py
  * every command string the Python layer actually sends
  * every command string UnrealMCPBridge.cpp accepts

and writes a reference plus a mismatch report.

Run it from the repo root (or anywhere; paths are resolved relative to this file):

    python Python/scripts/gen_tool_docs.py

It only writes Docs/Tools/TOOL_REFERENCE.md. Nothing else is touched.
"""

from __future__ import annotations

import ast
import re
from datetime import date
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
PY_TOOLS = REPO / "Python" / "tools"
BRIDGE = (
    REPO
    / "MCPGameProject"
    / "Plugins"
    / "UnrealMCP"
    / "Source"
    / "UnrealMCP"
    / "Private"
    / "UnrealMCPBridge.cpp"
)
OUT = REPO / "Docs" / "Tools" / "TOOL_REFERENCE.md"

# Commands the bridge handles that are not meant to be tools.
INTERNAL_COMMANDS = {"ping"}


def is_mcp_tool(node: ast.FunctionDef) -> bool:
    for dec in node.decorator_list:
        target = dec.func if isinstance(dec, ast.Call) else dec
        if isinstance(target, ast.Attribute) and target.attr == "tool":
            return True
    return False


def signature(node: ast.FunctionDef) -> str:
    args = [a.arg for a in node.args.args if a.arg not in ("ctx", "self")]
    return ", ".join(args)


def summary(node: ast.FunctionDef) -> str:
    doc = ast.get_docstring(node) or ""
    for line in doc.splitlines():
        line = line.strip()
        if line:
            return line
    return "(설명 없음)"


def commands_sent(source: str, start: int, end: int) -> list[str]:
    body = "\n".join(source.splitlines()[start - 1 : end])
    return re.findall(r'send_command\(\s*["\']([a-z0-9_]+)["\']', body)


def collect_python() -> tuple[dict[str, list[dict]], set[str], list[tuple[str, str]]]:
    by_file: dict[str, list[dict]] = {}
    sent: set[str] = set()
    disabled: list[tuple[str, str]] = []

    for path in sorted(PY_TOOLS.glob("*.py")):
        source = path.read_text(encoding="utf-8")
        tree = ast.parse(source)
        entries: list[dict] = []

        for node in ast.walk(tree):
            if not isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
                continue
            if node.name.startswith("_") or node.name.startswith("register_"):
                continue

            end = getattr(node, "end_lineno", node.lineno)
            cmds = commands_sent(source, node.lineno, end)

            if is_mcp_tool(node):
                entries.append(
                    {
                        "name": node.name,
                        "args": signature(node),
                        "summary": summary(node),
                        "commands": sorted(set(cmds)),
                    }
                )
                sent.update(cmds)
            elif cmds:
                disabled.append((path.name, node.name))

        if entries:
            by_file[path.name] = sorted(entries, key=lambda e: e["name"])

    return by_file, sent, disabled


def collect_bridge() -> set[str]:
    if not BRIDGE.exists():
        return set()
    text = BRIDGE.read_text(encoding="utf-8", errors="replace")
    return set(re.findall(r'CommandType == TEXT\("([a-z0-9_]+)"\)', text))


def main() -> None:
    by_file, sent, disabled = collect_python()
    bridge = collect_bridge()

    tool_count = sum(len(v) for v in by_file.values())
    orphan_cpp = sorted(bridge - sent - INTERNAL_COMMANDS)

    lines: list[str] = []
    lines.append("# 도구 레퍼런스 (자동 생성)")
    lines.append("")
    lines.append(
        f"**이 파일은 손으로 고치지 마세요.** `python Python/scripts/gen_tool_docs.py`로 다시 만듭니다."
    )
    lines.append("")
    lines.append(f"생성일 {date.today().isoformat()} · 등록된 도구 **{tool_count}개** · 플러그인이 받는 커맨드 **{len(bridge)}개**")
    lines.append("")
    lines.append(
        "Docs/Tools/ 아래의 나머지 md 문서는 포크 시점(2026-07)에 멈춰 있습니다. "
        "실제로 부를 수 있는 것이 무엇인지는 이 파일이 기준입니다."
    )
    lines.append("")

    for filename, entries in sorted(by_file.items()):
        lines.append(f"## {filename} ({len(entries)}개)")
        lines.append("")
        lines.append("| 도구 | 인자 | 설명 |")
        lines.append("|---|---|---|")
        for e in entries:
            args = f"`{e['args']}`" if e["args"] else "—"
            lines.append(f"| `{e['name']}` | {args} | {e['summary']} |")
        lines.append("")

    lines.append("## 어긋난 것")
    lines.append("")

    if orphan_cpp:
        lines.append("### 플러그인에는 있는데 Python 래퍼가 없는 커맨드")
        lines.append("")
        lines.append("C++은 이 커맨드를 받을 준비가 되어 있지만, 부를 방법이 없어 **도구 목록에 나오지 않습니다.**")
        lines.append("")
        for name in orphan_cpp:
            lines.append(f"- `{name}`")
        lines.append("")

    if disabled:
        lines.append("### 코드에는 있지만 도구로 등록되지 않은 Python 함수")
        lines.append("")
        lines.append("`@mcp.tool()`이 빠져 있어 호출할 수 없습니다. 일부러 꺼 둔 것도 있습니다.")
        lines.append("")
        for filename, name in sorted(disabled):
            lines.append(f"- `{name}` ({filename})")
        lines.append("")

    if not orphan_cpp and not disabled:
        lines.append("어긋난 것이 없습니다.")
        lines.append("")

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {OUT}")
    print(f"  tools={tool_count} bridge_commands={len(bridge)} orphan_cpp={len(orphan_cpp)} unregistered_py={len(disabled)}")


if __name__ == "__main__":
    main()
