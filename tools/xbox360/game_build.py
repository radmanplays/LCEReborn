#!/usr/bin/env python3
"""List, check and stage the explicit Xbox 360 game source plan.

This runs on the host without OXDK or a proprietary XDK. It does not claim
that the selected sources compile for Xenon; preflight only validates the
source plan and reports unresolved platform dependencies.
"""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import re
import shutil
import sys

# Same middleware exclusions as the PC game object library.
GAME_EXCLUSIONS = {
    "game/client/audio/EventSystem.cpp",
    "game/client/audio/FalloffGraph.cpp",
    "game/client/audio/PlatformSoundEngineImpl.cpp",
    "game/core/PODHandleArray.cpp",
    "game/util/LegacyUtilityFunctions.cpp",
    "game/core/NS_JobConnectEndPoint_CPP.cpp",
    "game/core/NS_Job_CPP.cpp",
    "game/core/NS_SystemChecker_CPP__SystemCheckFunctor.cpp",
    "game/core/SampleNotificationEventHandler.cpp",
    "game/network/INQRNetworkManagerListener.cpp",
    "game/ui/UIScene_AvatarSelectMenu.cpp",
}

VENDOR_SOURCES = [
    "vendor/_ConnectionProgressParams.cpp",
    "vendor/_LoadingInputParams.cpp",
    "vendor/_MapDataMappings.cpp",
    "vendor/_MapDataMappings_old.cpp",
    "vendor/_NetworkGameInitData.cpp",
    "vendor/_Polygon.cpp",
    "vendor/_SaveListDetails.cpp",
    "vendor/_SkinAdjustments.cpp",
    "vendor/_TutorialPopupInfo.cpp",
    "vendor/_XPARTY_USER_INFO.cpp",
    "vendor/_XUSER_SIGNIN_INFO.cpp",
    "vendor/stb_truetype.cpp",
]

# Headers selected by the shared platform seams when LCE_PLATFORM_XBOX360 is 1.
REQUIRED_PLATFORM_FILES = [
    "source/platform/xbox360/CInput.hpp",
    "source/platform/xbox360/CStorage.hpp",
    "source/platform/xbox360/CProfile.hpp",
    "source/platform/xbox360/C4JThreadImpl.hpp",
    "source/platform/xbox360/C4JEventArrayImpl.hpp",
    "source/platform/xbox360/C4JEventImpl.hpp",
    "source/platform/xbox360/FileApi.hpp",
    "source/platform/xbox360/FileSystem.hpp",
    "source/platform/xbox360/Runtime.hpp",
    "source/platform/xbox360/PlatformTiming.hpp",
    "source/platform/xbox360/TLSStorage.hpp",
    "source/platform/xbox360/Renderer.hpp",
    "source/platform/xbox360/Main.cpp",
]

PLATFORM_SOURCE_CANDIDATES = [
    "source/platform/xbox360/Main.cpp",
    "source/platform/xbox360/Runtime.cpp",
    "source/platform/xbox360/System.cpp",
    "source/platform/xbox360/CInput.cpp",
    "source/platform/xbox360/CStorage.cpp",
    "source/platform/xbox360/CProfile.cpp",
    "source/platform/xbox360/FileApi.cpp",
    "source/platform/xbox360/FileSystem.cpp",
    "source/platform/xbox360/C4JThreadImpl.cpp",
    "source/platform/xbox360/C4JEventImpl.cpp",
    "source/platform/xbox360/C4JEventArrayImpl.cpp",
    "source/platform/xbox360/PlatformTiming.cpp",
    "source/platform/xbox360/TLSStorage.cpp",
    "source/platform/xbox360/CriticalSection.cpp",
    "source/platform/xbox360/Renderer.cpp",
    "source/platform/xbox360/PlatformSoundEngineImpl.cpp",
    "source/platform/xbox360/Xbox360Platform.cpp",
    "source/platform/xbox360/Xbox360Input.cpp",
    "source/platform/xbox360/Xbox360Graphics.cpp",
    "source/platform/xbox360/Xbox360FileSystem.cpp",
]

FORBIDDEN_INCLUDE = re.compile(
    r"^#\s*include\s*[<\"](?:"
    r"SDL[^>\"]*|"
    r"platform/(?:pc|wiiu|switch)/[^>\"]*|"
    r"cafe/[^>\"]*|nn/[^>\"]*|"
    r"curl/[^>\"]*|mbedtls/[^>\"]*|openssl/[^>\"]*|"
    r"windows\.h|winsock2?\.h|wininet\.h|dbghelp\.h"
    r")[>\"]"
)

# Preprocessor defines for the Xbox target as OXDK's xbox360.mk configures it.
# Only macros defined for the Xbox target belong here. Other platform macros
# are absent, so defined(...) and #ifdef evaluate false for them.
XBOX_MACROS = {
    "LCE_PLATFORM_XBOX360": "1",
    "_XBOX": "1",
    "_XENON": "1",
    "XBOX": "1",
}

THIRD_PARTY_DIRS = [
    "boost/boost",
    "curl/include",
    "stb",
    "zlib",
    "libpng",
    "libpng-wiiu",
    "rapidxml",
]


def evaluate_condition(expression: str) -> bool:
    expression = re.sub(r"/\*.*?\*/", "", expression)
    expression = expression.split("//", 1)[0].strip()
    if not expression:
        return False
    expression = re.sub(
        r"defined\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)",
        lambda match: "1" if match.group(1) in XBOX_MACROS else "0",
        expression,
    )
    expression = re.sub(
        r"defined\s+([A-Za-z_][A-Za-z0-9_]*)",
        lambda match: "1" if match.group(1) in XBOX_MACROS else "0",
        expression,
    )
    expression = re.sub(
        r"\b(?!and\b|or\b|not\b)[A-Za-z_][A-Za-z0-9_]*\b",
        lambda match: XBOX_MACROS.get(match.group(0), "0"),
        expression,
    )
    expression = expression.replace("&&", " and ").replace("||", " or ")
    expression = re.sub(r"!(?!=)", " not ", expression)
    if re.search(r"[^0-9\s()<>=!&|+\-*/%andornot]", expression):
        return False
    try:
        return bool(eval(expression, {"__builtins__": {}}, {}))
    except (SyntaxError, NameError, TypeError, ValueError):
        return False


def scan_preprocessor(path: Path) -> tuple[list[tuple[int, str]], list[str]]:
    hits: list[tuple[int, str]] = []
    local_includes: list[str] = []
    stack: list[list[bool]] = []  # [current branch active, any branch taken]
    for number, raw in enumerate(path.read_text(errors="ignore").splitlines(), 1):
        line = raw.strip()
        if re.match(r"#\s*if\b", line):
            value = evaluate_condition(re.sub(r"^#\s*if\b", "", line))
            stack.append([value, value])
        elif re.match(r"#\s*ifdef\b", line):
            name = line.split()[1]
            value = name in XBOX_MACROS
            stack.append([value, value])
        elif re.match(r"#\s*ifndef\b", line):
            name = line.split()[1]
            value = name not in XBOX_MACROS
            stack.append([value, value])
        elif re.match(r"#\s*elif\b", line):
            if stack:
                parent = all(entry[0] for entry in stack[:-1])
                value = parent and not stack[-1][1] and evaluate_condition(
                    re.sub(r"^#\s*elif\b", "", line)
                )
                stack[-1][0] = value
                stack[-1][1] = stack[-1][1] or value
        elif re.match(r"#\s*else\b", line):
            if stack:
                parent = all(entry[0] for entry in stack[:-1])
                value = parent and not stack[-1][1]
                stack[-1][0] = value
                stack[-1][1] = stack[-1][1] or value
        elif re.match(r"#\s*endif\b", line):
            if stack:
                stack.pop()
        elif all(entry[0] for entry in stack):
            if FORBIDDEN_INCLUDE.search(line):
                hits.append((number, line))
                continue
            match = re.match(r"^#\s*include\s*\"([^\"]+)\"", line)
            if match:
                local_includes.append(match.group(1))
    return hits, local_includes


def game_sources(repo: Path) -> list[str]:
    root = repo / "source"
    game = sorted(
        path.relative_to(root).as_posix()
        for path in (root / "game").rglob("*.cpp")
        if path.relative_to(root).as_posix() not in GAME_EXCLUSIONS
    )
    net = sorted(
        path.relative_to(root).as_posix()
        for path in (root / "net").glob("*.cpp")
    )
    platform = [
        path for path in PLATFORM_SOURCE_CANDIDATES if (repo / path).is_file()
    ]
    return (
        [f"source/{path}" for path in game]
        + [f"source/{path}" for path in VENDOR_SOURCES]
        + [f"source/{path}" for path in net]
        + platform
    )


def write_source_list(repo: Path, output: Path | None) -> list[str]:
    sources = game_sources(repo)
    text = "\n".join(sources) + "\n"
    if output is None:
        sys.stdout.write(text)
    else:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(text)
        print(f"Wrote {len(sources)} Xbox 360 game sources to {output}")
    return sources


def read_source_list(path: Path) -> list[str]:
    return [
        line.strip()
        for line in path.read_text().splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    ]


def is_allowed_source(path: str) -> bool:
    return any(
        path.startswith(prefix)
        for prefix in (
            "source/game/",
            "source/vendor/",
            "source/net/",
            "source/platform/xbox360/",
        )
    )


def collect_scan_roots(repo: Path, sources: list[str]) -> tuple[list[Path], list[tuple[Path, int, str]]]:
    """Follow active local includes so shared headers are checked on Xbox."""
    pending = [repo / source for source in sources]
    seen: set[Path] = set()
    forbidden: list[tuple[Path, int, str]] = []
    source_root = repo / "source"
    repo_resolved = repo.resolve()
    while pending:
        path = pending.pop()
        try:
            resolved = path.resolve()
        except OSError:
            continue
        if resolved in seen or not resolved.is_file():
            continue
        seen.add(resolved)
        hits, includes = scan_preprocessor(resolved)
        forbidden.extend((resolved, number, line) for number, line in hits)
        for include in includes:
            candidates = [
                resolved.parent / include,
                source_root / include,
                repo / include,
            ]
            for candidate in candidates:
                if not candidate.is_file():
                    continue
                try:
                    candidate.resolve().relative_to(repo_resolved)
                except ValueError:
                    break
                pending.append(candidate)
                break
    return sorted(seen), forbidden


def preflight(repo: Path, sources_path: Path, third_party: Path | None) -> int:
    sources = read_source_list(sources_path)
    blockers: list[str] = []
    seen: set[str] = set()
    counts = {"game": 0, "vendor": 0, "net": 0, "platform": 0}

    if not sources:
        blockers.append("The game source list is empty.")

    for source in sources:
        if source in seen:
            blockers.append(f"Duplicate source: {source}")
            continue
        seen.add(source)
        if not is_allowed_source(source):
            blockers.append(f"Source is outside the allowed Xbox source trees: {source}")
        if not (repo / source).is_file():
            blockers.append(f"Missing source file: {source}")
            continue
        if "/platform/xbox360/" in source:
            counts["platform"] += 1
        elif source.startswith("source/game/"):
            counts["game"] += 1
        elif source.startswith("source/vendor/"):
            counts["vendor"] += 1
        elif source.startswith("source/net/"):
            counts["net"] += 1

    for required in REQUIRED_PLATFORM_FILES:
        if not (repo / required).is_file():
            blockers.append(f"Missing Xbox platform module: {required}")

    if third_party is not None:
        for directory in THIRD_PARTY_DIRS:
            if not (third_party / directory).is_dir():
                blockers.append(
                    f"Missing Xbox third-party directory: {third_party / directory}"
                )

    scan_paths, forbidden = collect_scan_roots(
        repo, [source for source in sources if (repo / source).is_file()]
    )
    for path, number, line in forbidden:
        relative = path.relative_to(repo.resolve()).as_posix()
        blockers.append(f"Forbidden platform include in {relative}:{number}: {line}")

    print(
        "Xbox 360 game source plan: "
        f"{len(sources)} translation units "
        f"({counts['game']} game, {counts['vendor']} vendor, "
        f"{counts['net']} net, {counts['platform']} platform)"
    )
    print(f"Scanned {len(scan_paths)} source/header files for active platform includes.")

    if blockers:
        print(f"Preflight failed with {len(blockers)} blocker(s):")
        for blocker in blockers:
            print(f"- {blocker}")
        return 1

    print("Xbox 360 game preflight passed.")
    return 0


def stage(repo: Path, sources_path: Path, destination: Path) -> int:
    sources = read_source_list(sources_path)
    if destination.exists():
        marker = destination / ".xbox360-game-stage"
        if not marker.is_file():
            print(
                f"Refusing to replace non-stage directory: {destination}",
                file=sys.stderr,
            )
            return 1
        shutil.rmtree(destination)
    destination.mkdir(parents=True)

    for source in sources:
        if not is_allowed_source(source):
            print(f"Unsafe staged source path: {source}", file=sys.stderr)
            return 1
        target = repo / source
        if not target.is_file():
            print(f"Missing source file: {source}", file=sys.stderr)
            return 1
        staged = destination / source
        staged.parent.mkdir(parents=True, exist_ok=True)
        os.symlink(target.resolve(), staged)

    makefile = repo / "source/platform/xbox360/game/Makefile"
    shutil.copy2(makefile, destination / "Makefile")
    relative_sources = "\n".join(f"    {source} \\" for source in sources)
    (destination / "game-sources.mk").write_text(
        "# Generated by tools/xbox360/game_build.py. Do not edit.\n"
        f"SRCS := \\\n{relative_sources.rstrip(' \\')}\n"
    )
    (destination / ".xbox360-game-stage").write_text("generated\n")
    print(f"Staged {len(sources)} sources in {destination}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[2])
    subparsers = parser.add_subparsers(dest="command", required=True)

    list_parser = subparsers.add_parser("list", help="write the explicit source list")
    list_parser.add_argument("--output", type=Path)

    preflight_parser = subparsers.add_parser("preflight", help="check game sources")
    preflight_parser.add_argument("--sources", type=Path, required=True)
    preflight_parser.add_argument("--third-party", type=Path)

    stage_parser = subparsers.add_parser("stage", help="symlink sources for OXDK make")
    stage_parser.add_argument("--sources", type=Path, required=True)
    stage_parser.add_argument("--dest", type=Path, required=True)

    args = parser.parse_args()
    repo = args.repo.resolve()
    if args.command == "list":
        write_source_list(repo, args.output.resolve() if args.output else None)
        return 0
    if args.command == "preflight":
        return preflight(
            repo,
            args.sources.resolve(),
            args.third_party.resolve() if args.third_party else None,
        )
    return stage(repo, args.sources.resolve(), args.dest.resolve())


if __name__ == "__main__":
    raise SystemExit(main())
