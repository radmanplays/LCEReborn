#!/usr/bin/env python3
import os
from pathlib import Path
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[2]
COMPILER = os.environ.get("CXX", "c++")
COMMON_FLAGS = ["-std=c++14", "-Wall", "-Wextra", "-Werror", "-pedantic"]


def compile_and_run(executable: Path, flags: list[str], sources: list[Path]) -> None:
    subprocess.run(
        [COMPILER, *flags, *[str(source) for source in sources], "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)


def main() -> int:
    with tempfile.TemporaryDirectory(prefix="lce-xbox360-tests-") as temporary:
        directory = Path(temporary)

        compile_and_run(
            directory / "xbox360-portable-tests",
            [*COMMON_FLAGS, "-I", str(ROOT / "source")],
            [
                ROOT / "source/platform/xbox360/Xbox360Platform.cpp",
                ROOT / "tools/tests/xbox360_portable_test.cpp",
            ],
        )

        compile_and_run(
            directory / "xbox360-system-tests",
            [
                *COMMON_FLAGS,
                "-DLCE_PLATFORM_XBOX360=1",
                "-I",
                str(ROOT / "source"),
                "-I",
                str(ROOT / "tools/tests/xbox360_fake_sdk"),
            ],
            [
                ROOT / "source/platform/xbox360/System.cpp",
                ROOT / "tools/tests/xbox360_system_test.cpp",
            ],
        )

        # Compiles the Xbox modules on the host against a fake <xtl.h> so the
        # event, thread and critical-section logic is exercised before a real
        # XDK build. This does not replace a real XDK compile or console run.
        compile_and_run(
            directory / "xbox360-module-tests",
            [
                *COMMON_FLAGS,
                "-pthread",
                "-Wno-unused-parameter",
                "-DLCE_PLATFORM_XBOX360=1",
                "-I",
                str(ROOT / "source"),
                "-I",
                str(ROOT / "tools/tests/xbox360_fake_sdk"),
            ],
            [
                ROOT / "source/platform/xbox360/C4JEventImpl.cpp",
                ROOT / "source/platform/xbox360/C4JEventArrayImpl.cpp",
                ROOT / "source/platform/xbox360/C4JThreadImpl.cpp",
                ROOT / "source/platform/xbox360/CriticalSection.cpp",
                ROOT / "source/platform/xbox360/Runtime.cpp",
                ROOT / "source/platform/xbox360/System.cpp",
                ROOT / "source/platform/xbox360/Xbox360Input.cpp",
                ROOT / "source/platform/xbox360/Xbox360Graphics.cpp",
                ROOT / "source/platform/xbox360/Renderer.cpp",
                ROOT / "source/platform/xbox360/PlatformSoundEngineImpl.cpp",
                ROOT / "source/platform/xbox360/Xbox360FileSystem.cpp",
                ROOT / "source/platform/xbox360/FileApi.cpp",
                ROOT / "source/platform/xbox360/FileSystem.cpp",
                ROOT / "source/platform/xbox360/CInput.cpp",
                ROOT / "source/platform/xbox360/CProfile.cpp",
                ROOT / "source/platform/xbox360/CStorage.cpp",
                ROOT / "tools/tests/xbox360_profile_test_support.cpp",
                ROOT / "source/platform/xbox360/Xbox360Platform.cpp",
                ROOT / "tools/tests/xbox360_modules_test.cpp",
            ],
        )

    subprocess.run(
        [sys.executable, str(ROOT / "tools/tests/test_build_deps.py")],
        check=True,
    )
    subprocess.run(
        [sys.executable, str(ROOT / "tools/tests/test_xbox360_game_build.py")],
        check=True,
    )
    subprocess.run(
        [sys.executable, str(ROOT / "tools/tests/test_xbox360_xdk_aliases.py")],
        check=True,
    )
    subprocess.run(
        [sys.executable, str(ROOT / "tools/tests/test_xbox360_network_backend.py")],
        check=True,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
