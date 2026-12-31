#!/usr/bin/env python3
"""Add mixed-case header symlinks to a lowercased XDK tree."""

from __future__ import annotations

import os
from pathlib import Path
import re
import sys


INCLUDE = re.compile(r"#\s*include\s*[<\"]([^>\"]+)[>\"]")


def add_aliases(sdk: Path) -> int:
    by_lower: dict[str, Path] = {}
    for path in sdk.rglob("*"):
        if path.is_file() and not path.is_symlink():
            by_lower.setdefault(path.name.lower(), path)

    created = 0
    for path in sdk.rglob("*.h"):
        try:
            text = path.read_text(errors="ignore")
        except OSError:
            continue
        for name in INCLUDE.findall(text):
            base = name.replace("\\", "/").rsplit("/", 1)[-1]
            if not any(character.isupper() for character in base):
                continue
            lower = by_lower.get(base.lower())
            if lower is None or lower.parent != path.parent:
                continue
            alias = lower.with_name(base)
            if not alias.exists() and not alias.is_symlink():
                os.symlink(lower.name, alias)
                created += 1
    return created


def main() -> int:
    if len(sys.argv) != 2:
        print("Usage: prepare_xdk_aliases.py /path/to/extracted/XDK", file=sys.stderr)
        return 2
    sdk = Path(sys.argv[1])
    if not sdk.is_dir():
        print(f"Not a directory: {sdk}", file=sys.stderr)
        return 2
    print(f"Created {add_aliases(sdk)} XDK header case aliases")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
