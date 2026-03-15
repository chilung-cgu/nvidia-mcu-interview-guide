#!/usr/bin/env python3
"""Generate FACT_BACKLOG.md by scanning tracked Markdown for the '待查證標記'.

Design goals:
- Only scan tracked files (git ls-files) so output is stable.
- Ignore fenced code blocks (``` / ~~~) to avoid templates triggering backlog.
- Ignore inline code spans wrapped in single backticks to reduce false positives.
- Keep original line numbers.

This repo intentionally keeps the exact marker string inside fact_check_walkthrough.md
(as a template), so ignoring code fences is important.
"""

from __future__ import annotations

import subprocess
from dataclasses import dataclass
from pathlib import Path

MARKER = "⚠️ 待查證"
OUT_FILE = "FACT_BACKLOG.md"


@dataclass(frozen=True)
class Hit:
    path: str
    line: int
    context: str


def _git_ls_files_md(repo_root: Path) -> list[str]:
    res = subprocess.run(
        ["git", "ls-files", "*.md", "*.markdown"],
        cwd=repo_root,
        check=True,
        text=True,
        capture_output=True,
    )
    return [p for p in res.stdout.splitlines() if p.strip()]


def _is_fence_start(line: str) -> bool:
    s = line.lstrip()
    return s.startswith("```") or s.startswith("~~~")


def _strip_inline_code(line: str) -> str:
    """Remove content inside single-backtick inline code spans.

    This is a best-effort implementation that targets the common pattern: `code`.
    It intentionally does not try to fully implement Markdown parsing.
    """

    out: list[str] = []
    in_code = False
    i = 0
    while i < len(line):
        ch = line[i]
        if ch == "`":
            in_code = not in_code
            i += 1
            continue
        if not in_code:
            out.append(ch)
        i += 1
    return "".join(out)


def scan_file(repo_root: Path, rel_path: str) -> list[Hit]:
    p = repo_root / rel_path
    try:
        text = p.read_text(encoding="utf-8")
    except UnicodeDecodeError:
        text = p.read_text(encoding="utf-8", errors="replace")

    hits: list[Hit] = []
    in_fence = False

    for idx, raw in enumerate(text.splitlines(), start=1):
        line = raw
        if _is_fence_start(line):
            in_fence = not in_fence
            continue
        if in_fence:
            continue

        hay = _strip_inline_code(line)
        if MARKER in hay:
            ctx = hay.strip()
            if len(ctx) > 160:
                ctx = ctx[:157] + "..."
            hits.append(Hit(path=rel_path, line=idx, context=ctx))

    return hits


def render(hits: list[Hit]) -> str:
    lines: list[str] = []
    lines.append("# FACT_BACKLOG（待補來源清單）")
    lines.append("")
    lines.append("本檔案由 `tools/generate_fact_backlog.py` 自動生成。")
    lines.append("掃描範圍：git tracked 的 Markdown（忽略 fenced code blocks 與 inline code）。")
    lines.append("標記格式與處理 SOP：請見 [fact_check_walkthrough.md](fact_check_walkthrough.md)。")
    lines.append("")

    if not hits:
        lines.append("## 目前狀態")
        lines.append("")
        lines.append("- ✅ 目前掃描不到任何『待查證標記』。")
        lines.append("")
        return "\n".join(lines) + "\n"

    lines.append("## 條目")
    lines.append("")
    lines.append(f"共 {len(hits)} 條：")
    lines.append("")
    lines.append("| 檔案 | 行號 | 片段（去除 inline code 後） |")
    lines.append("|---|---:|---|")
    for h in hits:
        esc = h.context.replace("|", "\\|")
        lines.append(f"| {h.path} | {h.line} | {esc} |")
    lines.append("")
    return "\n".join(lines) + "\n"


def main() -> int:
    repo_root = Path(__file__).resolve().parents[1]
    md_files = _git_ls_files_md(repo_root)

    hits: list[Hit] = []
    for rel in md_files:
        if rel == OUT_FILE:
            continue
        hits.extend(scan_file(repo_root, rel))

    hits_sorted = sorted(hits, key=lambda h: (h.path, h.line))
    out = render(hits_sorted)
    (repo_root / OUT_FILE).write_text(out, encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
