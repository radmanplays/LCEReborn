# Xbox 360 build status and instructions

The Xbox 360 build is currently an isolated OXDK smoke XEX, not a port of the
game. It tests only that a locally supplied OXDK/XDK can compile and link a
small native title using the Xenon ABI. No proprietary SDK or game assets are
included.

## Prerequisites

- A legally obtained Xbox 360 XDK, supplied locally (not in Git).
- A local OXDK checkout with its required Xenon ABI LLVM toolchain built or
  otherwise configured. See [OXDK.md](OXDK.md) and the
  [OXDK setup guide](https://github.com/Horrible-Dev/OXDK/blob/main/docs/xbox360.md).
- CMake 3.24+, GNU Make, and Python 3 as needed by OXDK.
- A compatible Xbox 360 development environment or console for execution.
  Hardware execution is not available/verified in this project environment.

The XDK root must contain `lib/xbox/xboxkrnl.lib`. Point `OXDK_DIR` and
`XDK_DIR` at your local paths; do not add those paths or files to the project.

## Configure and build

```sh
cmake -S cmake/xbox360 -B build/xbox360 \
  -DOXDK_DIR=/path/to/OXDK \
  -DXDK_DIR=/path/to/extracted/XDK
cmake --build build/xbox360 --target xbox360_smoke
```

Or use the convenience script:

```sh
OXDK_DIR=/path/to/OXDK XDK_DIR=/path/to/extracted/XDK scripts/build-xbox360.sh
```

PowerShell:

```powershell
$env:OXDK_DIR="C:\path\to\OXDK"
$env:XDK_DIR="C:\path\to\XDK"
.\scripts\build-xbox360.ps1
```

Locally supplied SDK installer preparation:

```sh
XDK_INSTALLER=/absolute/path/to/"XBOX360 SDK 21256.3.exe" \
scripts/prepare-xbox360-sdk.sh
```

Or pass a locally downloaded ZIP using `XDK_ARCHIVE=/path/to/sdk.zip`. The
script never downloads SDK files; you must obtain the installer/archive
yourself under the applicable Microsoft license.

The supplied preparation script accepts only the pinned installer SHA-256
`efec946c7b4436d53a6c41bb6bcff8373387ec97557e92f0ef672c85eadc4bc7`.
Extracted SDK files stay under `/tmp` or `LCE_XBOX360_SDK_CACHE` and are never
copied into Git. If you have already obtained the installer under the relevant
Microsoft license, set `XDK_INSTALLER` to that local file.

The preparation script requires Python 3, `7z`, `dd`, `sha256sum`, and `find`;
for case-sensitive Linux hosts, set `OXDK_DIR` so the script can use
OXDK's filename normalizer after extraction.

SDK-independent controller/lifecycle service tests can run on a host with a
C++14 compiler:

```sh
python3 tools/tests/run_xbox360_portable_tests.py
```

These tests cover controller normalization and connect/disconnect transitions,
subsystem ordering/rollback and invalid configuration. They do not compile
against OXDK or validate native Xbox 360 APIs.

## Optional GitHub Actions smoke build

`.github/workflows/oxdk-xbox360.yml` runs for Xbox 360 source changes on the
feature branch or can be manually dispatched, using a self-hosted Linux runner
labeled `xbox360`. Configure repository variables `XDK_DIR` and `OXDK_LLVM` to
point to a locally provisioned, appropriately licensed SDK and Xenon-patched
LLVM build on that runner. The
workflow does not download, cache, or publish SDK/compiler files; it checks out
a pinned OXDK revision and uploads only the generated smoke-test XEX files.
This tests the smoke title and OXDK ABI sample, not the LCEReborn game port or
console behavior.

The generated `build/xbox360/default.xex` is a minimal boot/runtime smoke
test. It logs a line through the XDK debug channel and returns to firmware; it
does not initialize graphics, audio, storage, controller input or networking.
The title ID is unset, and it must not be treated as a save-capable game.

The standalone CMake project intentionally does not configure or alter the
top-level PC build. Do not use `-DLCE_PLATFORM_PC` or substitute Wii U source
files to make this smoke target into a game build. The next build milestones
are OXDK ABI sample verification, SDK-specific subsystem tests, then an
explicit Xbox game source set and platform backends.

## Verification status

| Test | Status |
| --- | --- |
| CMake smoke-project configure | Configures with a marker-layout test XDK; real SDK still unverified |
| `./oxdk doctor` | Ran against the temporary OXDK checkout; patched LLVM and a real XDK were missing |
| OXDK ABI test | Not run |
| Minimal XEX compile/link | Attempted; OXDK stopped before compilation because patched LLVM is unavailable |
| XEX boot on Xbox 360 | Not run; no console/development environment available |
| Graphics, audio, controller, storage, networking and game initialization | Not implemented |
| World load/save and Live multiplayer/cross-play | Not implemented or tested |
| Existing PC/Wii U builds | Not rerun; changes are isolated docs and a standalone CMake target |
