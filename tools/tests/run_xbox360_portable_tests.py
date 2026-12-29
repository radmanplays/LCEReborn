#!/usr/bin/env python3
import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]
COMPILER = os.environ.get("CXX", "c++")


def main() -> int:
    with tempfile.TemporaryDirectory(prefix="lce-xbox360-tests-") as temporary:
        executable = Path(temporary) / "xbox360-portable-tests"
        subprocess.run(
            [
                COMPILER,
                "-std=c++14",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-pedantic",
                "-I",
                str(ROOT / "source"),
                str(ROOT / "source/platform/xbox360/Xbox360Platform.cpp"),
                str(ROOT / "tools/tests/xbox360_portable_test.cpp"),
                "-o",
                str(executable),
            ],
            check=True,
        )
        subprocess.run([str(executable)], check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
