# Xbox 360 build status and instructions

The Xbox 360 build is still an isolated OXDK smoke XEX, not a port of the
game. It tests that a locally supplied OXDK/XDK can compile and link a small
native title using the Xenon ABI. No proprietary SDK or game assets are
included in this repository.

See [IMPLEMENTATION_AUDIT.md](IMPLEMENTATION_AUDIT.md) for the verified state
of the port and remaining blockers.

## Prerequisites

- A locally obtained, already-extracted Xbox 360 XDK supplied by the
  developer under its applicable license. Do not add SDK files to Git.
- A local OXDK checkout with its required Xenon ABI LLVM toolchain built or
  configured. See [OXDK.md](OXDK.md) and the
  [OXDK setup guide](https://github.com/Horrible-Dev/OXDK/blob/main/docs/xbox360.md).
- CMake 3.24+, GNU Make, and Python 3 as needed by OXDK.
- A compatible Xbox 360 development environment or console for execution.
  Hardware execution is not available or verified in this environment.

The XDK root must contain `lib/xbox/xboxkrnl.lib`. Point `OXDK_DIR` and
`XDK_DIR` at local paths; do not commit those paths or files.

## Prepare a local XDK

This repository does not download, unpack or redistribute Xbox 360 SDK files.
Obtain the SDK under its license and extract it with your own tools. OXDK's
[guide](https://github.com/Horrible-Dev/OXDK/blob/main/docs/xbox360.md)
describes the expected extracted layout. On a case-sensitive host, run OXDK's
`xbox/tools/normalize-xdk.sh` once on the extracted tree.

Validate the extracted root with:

```sh
scripts/prepare-xbox360-sdk.sh /path/to/extracted/XDK
```

The script only checks the path and marker file. It does not extract installers
or perform network requests. The old installer-offset extraction path was
removed because its hash and offsets could not be verified and it encouraged
downloading an unverified SDK archive.

## Configure and build

```sh
cmake -S cmake/xbox360 -B build/xbox360 \
  -DOXDK_DIR=/path/to/OXDK \
  -DXDK_DIR=/path/to/extracted/XDK
cmake --build build/xbox360 --target xbox360_smoke
```

Or use the convenience script:

```sh
OXDK_DIR=/path/to/OXDK XDK_DIR=/path/to/extracted/XDK \
  scripts/build-xbox360.sh xbox360_smoke
```

PowerShell:

```powershell
$env:OXDK_DIR="C:\path\to\OXDK"
$env:XDK_DIR="C:\path\to\XDK"
.\scripts\build-xbox360.ps1 -Target xbox360_smoke
```

The generated `build/xbox360/default.xex` is a minimal boot/runtime smoke
test. It logs one line through the XDK debug channel and returns to firmware.
It does not initialize graphics, audio, storage, controller input or
networking. The title ID is unset, so it is not a save-capable game.

The standalone CMake project intentionally does not configure or alter the
top-level PC build. Do not use `-DLCE_PLATFORM_PC` or substitute Wii U source
files to make this smoke target into a game build.

## Real game target status

`xbox360_game` is the explicit target for the real game source set. It uses a
separate source list, excludes PC/Wii U/Switch backends, and fails with a clear
diagnostic when OXDK, its patched LLVM, a local XDK or Xbox platform classes
are missing. It is not expected to compile until those dependencies and the
native Xbox backends exist. The smoke target remains independent and
unchanged.

No GitHub Actions workflow downloads an SDK. Automatic SDK acquisition and
the unpinned extraction helper were removed. CI should only build on a runner
where the developer has provisioned OXDK and a licensed XDK explicitly.

## Portable tests

```sh
python3 tools/tests/run_xbox360_portable_tests.py
```

These tests cover controller normalization, connect/disconnect transitions,
subsystem ordering/rollback and invalid configuration, the Xbox thread and
event modules against a fake `<xtl.h>`, and the source-plan preflight and
staging tool. They run on the host and do not compile against OXDK or
validate native Xbox 360 APIs.

The source-plan check can run without an SDK:

```sh
python3 tools/xbox360/game_build.py list --output build/xbox360-game-sources.txt
python3 tools/xbox360/game_build.py preflight \
  --sources build/xbox360-game-sources.txt \
  --third-party build/third_party
```

## Verification status

| Test | Status |
| --- | --- |
| OXDK ABI test | Not run; toolchain and XDK not available here |
| Minimal XEX compile/link | Passed in GitHub Actions run 13 on the remote `feature/xbox360-oxdk-port` branch (commit `c98d3216`) using the cached SDK and patched LLVM. Not rerun locally; no emulator or console run |
| Platform module host tests | Passed against fake `<xtl.h>`, `<xinputdefs.h>` and `<d3d9.h>`; not a real XDK build |
| XEX boot on Xbox 360 | Not run; no console/development environment available |
| Real game compile/link | Not run; target infrastructure only, platform classes missing |
| Graphics clear/present, XInput polling | Concrete Xbox services exist and pass host tests; not wired to the game and not compiled with the XDK |
| Full graphics, audio, storage, networking and game initialization | Not implemented |
| World load/save and Live multiplayer/cross-play | Not implemented or tested |
| Existing PC/Wii U/Switch builds | Not rerun; Xbox changes are isolated |
