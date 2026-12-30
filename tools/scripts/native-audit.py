#!/usr/bin/env python3
"""Report source lines that may depend on GBA addresses, layout or ARM code."""

import argparse
from collections import Counter
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
BASE = "b2fe5ae1"
DIRS = ("include", "src", "gameinfo", "gamedata", "contents", "platform")
BACKENDS = ("include/hal/", "include/gba", "include/attributes.h",
            "include/defines.h", "include/macro.h", "platform/gba/",
            "src/Common/crt0/", "src/Core/SaveData/hw-ops/")
RULES = {
    "address": r"\b0[xX]0?[2-9a-eA-E][\da-fA-F]{6}\b",
    "cast32": r"\(\s*(?:u32|i32|s32|int|unsigned int|u?int32_t)\s*\)",
    "asm": r"\b(?:__asm__|__asm|asm|NAKEDFUNC)\b|^\s*\.(?:arm|thumb|cpu)\b",
    "header": r'^\s*#\s*include\s*[<"](?:gba(?:io|svc|sram|flash)?|defines|macro)\.h[>"]',
    "layout": r"\b(?:STRUCT_PAD|PROC_HEADER\w*)\b|\(\s*(?:u8|char)\s*\*\s*\)\s*\w+\s*\+\s*0x",
    "attribute": r"\b(?:EWRAM_\w+|IWRAM_\w+|SECTION|long_call|naked|section)\b",
    "register": r"\bREG_\w+",
}
PATTERNS = {name: re.compile(expr) for name, expr in RULES.items()}


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def sources(raw):
    return {p for p in raw.decode().split("\0")
            if p.endswith((".c", ".h", ".s", ".S", ".inc"))}


def matches(text):
    for number, line in enumerate(text.splitlines(), 1):
        for name, pattern in PATTERNS.items():
            if pattern.search(line):
                yield number, (name, line.strip())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", default=BASE, help="Git revision for comparison")
    parser.add_argument("--all", action="store_true", help="include existing findings")
    parser.add_argument("--backend", action="store_true", help="also show backend lines")
    parser.add_argument("--summary", action="store_true", help="print counts only")
    args = parser.parse_args()
    base = git("rev-parse", "--verify", "--end-of-options",
               args.base + "^{commit}").decode().strip()
    paths = sources(git("ls-files", "-z", "--cached", "--others",
                        "--exclude-standard", "--", *DIRS))
    old_paths = sources(git("ls-tree", "-rz", "--name-only", base, "--", *DIRS))
    changed = sources(git("diff", "--name-only", "-z", "--no-renames", base, "--", *DIRS))
    before, now, added = Counter(), Counter(), Counter()

    for path in sorted(paths | old_paths):
        backend = path.startswith(BACKENDS)
        if backend and not args.backend:
            continue
        file = ROOT / path
        lines = list(matches(file.read_text(errors="replace"))) if file.is_file() else []
        if path not in old_paths:
            previous = Counter()
        elif path in changed:
            data = git("show", f"{base}:{path}").decode(errors="replace")
            previous = Counter(key for _, key in matches(data))
        else:
            previous = Counter(key for _, key in lines)
        for (name, _), count in previous.items():
            before[name] += count
        for number, key in lines:
            name, line = key
            now[name] += 1
            new = previous[key] == 0
            if new:
                added[name] += 1
            else:
                previous[key] -= 1
            if not args.summary and (args.all or new):
                area = "backend" if backend else "shared"
                mark = "+" if new else " "
                print(f"{path}:{number}: {mark} [{area}/{name}] {line}")

    print(f"rule          {base[:8]}  current  added")
    for name in RULES:
        print(f"{name:12} {before[name]:9} {now[name]:8} {added[name]:6}")


if __name__ == "__main__":
    main()
