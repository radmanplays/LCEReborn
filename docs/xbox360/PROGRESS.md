# Xbox 360 port progress

Updated: 2026-12-31

## Completed before this pass

- Created `feature/xbox360-oxdk-port` on the fork and mapped the existing
  PC/Wii U platform contracts, game lifecycle and Live components.
- Reviewed OXDK, its Xenon ABI patches, Makefile and samples; recorded that no
  SDK version is confirmed compatible.
- Recorded the reference-project provenance and licensing restrictions; no
  external game code was reused.
- Added the isolated OXDK/CMake smoke target, SDK-independent controller and
  lifecycle code, portable tests and build scripts.
- `python3 tools/tests/run_xbox360_portable_tests.py` passed on the host.
  The smoke source passed host C syntax checking. No XEX was built or run.

## This pass (Stage 1 audit and security repair)

- Audited the branch against the prepared OXDK Makefile and the actual engine
  source tree. See [IMPLEMENTATION_AUDIT.md](IMPLEMENTATION_AUDIT.md).
- Confirmed the earlier progress claim that SDK acquisition was local-only was
  false: `.github/workflows/oxdk-xbox360.yml` still downloaded an external SDK
  archive and an unpinned extraction script. Removed the workflow.
- Removed installer extraction from `scripts/prepare-xbox360-sdk.sh`. The
  script no longer contains a hash, hardcoded offsets, archive URL or download
  path. It validates a developer-supplied, already-extracted XDK only.
- Updated `scripts/build-xbox360.sh` to require a local `XDK_DIR`; it no longer
  selects an archive or installer path.
- Updated build and compatibility docs to match the code. Recorded the homebrew
  boundary: no Xbox Live or Microsoft online service dependencies in the port.
- Audited existing engine references: `PIXNamedEvents.cpp` has local no-op
  stubs for legacy PIX/XUser/XPARTY symbols. They must stay offline stubs or be
  replaced with local profile behavior. No port file calls an Xbox Live API or
  a Microsoft service endpoint.

## Stage 2 (explicit game build foundation)

- Added `LCE_PLATFORM_XBOX360` selection and Xbox branches in the shared
  platform wrappers (`CInput`, `CStorage`, `CProfile`, `FileApi`,
  `FileSystem`, `Runtime`, threading/event, timing, TLS storage and renderer).
  The concrete Xbox classes do not exist yet, so the preflight reports them.
- Added `tools/xbox360/game_build.py`: it computes the explicit 2,866-unit
  source plan (2,845 game, 12 vendor, 8 net, 1 existing platform unit),
  checks active includes against the Xbox macro set, checks required platform
  modules and staged third-party directories, and can stage symlinks for OXDK.
- Added a separate `xbox360_game` CMake/Make target and `xbox360_game_plan`.
  Smoke and OXDK sample targets stay independent. The game target fails before
  OXDK when preflight finds unresolved dependencies.
- Changed the smoke Makefile library name to `libcMT`, matching OXDK's sample
  Makefiles. This is not a build result; the smoke XEX still has not been built.

## Stage 3 (thread, event and runtime modules)

- Dispatched the existing `oxdk-xbox360.yml` workflow on the remote
  `feature/xbox360-oxdk-port` branch (run 13). It completed with success. The
  run reused the cached SDK and patched LLVM, built the smoke XEX and passed
  the XEX2 structural checks. The workflow does not run an emulator and it
  builds only the smoke source at commit `c98d3216`; it does not compile the
  new modules below. The workflow file is still deleted on this branch from
  Stage 1, so the remote workflow remains the old auto-downloading version.
- Added concrete Xbox 360 modules under `source/platform/xbox360/`:
  `C4JThreadImpl`, `C4JEventImpl`, `C4JEventArrayImpl`, `Runtime` and
  `CriticalSection`, plus `Runtime.hpp`, `PlatformTiming.hpp` and
  `TLSStorage.hpp`. They use the XDK's Win32/XTL calls (`CreateThread`,
  `CreateEvent`, `WaitForSingleObject`/`WaitForMultipleObjects`,
  `XSetThreadProcessor`, TLS, `GetLastError`).
- Added the Xbox branch to `game/core/CriticalSection.hpp` (Win32
  `CRITICAL_SECTION` wrapper) and listed the new sources in
  `tools/xbox360/game_build.py`.
- Added a host test for the new modules. It compiles them against a small
  fake `<xtl.h>` (`tools/tests/xbox360_fake_sdk/xtl.h`) and checks event
  modes, timeouts, event-array waits, thread completion/exit codes and
  critical sections. This is host logic testing, not an XDK compile.

## Stage 4 (platform services, source-plan tests and docs repair)

- Fixed the stale source-plan command in `docs/xbox360/BUILDING.md`; it now
  names `tools/xbox360/game_build.py`.
- Added `tools/tests/test_xbox360_game_build.py` (9 host tests) for source
  listing, preflight (missing platform module, missing third-party directory,
  forbidden includes, local include following) and staging (symlinks, marker,
  Makefile, replacement refusal, outside-tree rejection). The portable test
  runner now runs it.
- Kept the concrete `PlatformTiming` and `Runtime` modules from Stage 3 as
  the Xbox timing/runtime layer: `<xtl.h>` clocks and Win32 runtime calls,
  `GetLastFileErrorCodeForViewer`, `SetThreadName` and the interlocked
  helpers. The host module test covers the runtime helpers.
- Added `XboxInputService` (`Xbox360Input.*`): polls four controllers with
  `XInputGetState` and maps buttons, sticks and triggers through the existing
  `ControllerStateMapper`.
- Added `XboxGraphicsService` (`XboxGraphics.*`): creates a 640x480 D3D9
  device with `Direct3D_CreateDevice`, clears in `BeginFrame` with
  `D3DDevice_Clear`, presents with `D3DDevice_Present` and releases with
  `D3DDevice_Release`.
- Extended the host fake SDK (`<xinputdefs.h>`, `<d3d9.h>`) and the module
  test. This is host logic testing only; the new services were not compiled
  with the real XDK and are not wired into the game or
  `C_4JInput`/`C4JRender`.

## Verification in this environment

- `python3 tools/tests/run_xbox360_portable_tests.py` passes: the platform
  tests, the Xbox platform module tests (thread, event, runtime, input,
  graphics clear/present) and 9 source-plan preflight/staging tests run.
- Host syntax checks and shell syntax checks pass for the changed smoke and
  script files.
- `python3 tools/xbox360/game_build.py list` writes the 2,873-entry plan
  (2,845 game, 12 vendor, 8 net, 8 platform).
- `python3 tools/xbox360/game_build.py preflight` now reports 21 blockers
  (7 missing platform modules, 7 missing third-party directories, 7 active
  PC/Wii U includes). Earlier it reported 27.
- GitHub Actions run 13 of `oxdk-xbox360.yml` succeeded on the remote
  `feature/xbox360-oxdk-port` commit `c98d3216`: smoke XEX build, XEX2
  checks and artifact upload. It used the already cached SDK and LLVM.
- The new modules have not been compiled with OXDK/XDK. No real game compile,
  XEX link, emulator run or console run was possible locally: OXDK, patched
  Xenon LLVM, an extracted XDK and hardware are absent.

## Blockers and unverified work

- The thread, event, critical-section, runtime-helper, XInput polling and
  D3D9 clear/present modules exist, but the entry point, `C4JRender` game
  renderer, shaders, audio, storage/profiles, filesystem, sockets and
  TLS/Live adapters remain unimplemented. The new modules are untested
  against the real XDK and are not wired into the game.
- The engine still selects PC or Wii U concrete classes in shared headers and
  contains unguarded PC/Wii U/switch includes. About 167 standard threading
  call sites, exception usage and Xenon ABI/bitfield boundaries need an audit.
- No SDK version is confirmed compatible with OXDK. No smoke XEX or real game
  XEX was built in this environment.
- No Xbox-to-PC/Wii U Live or multiplayer session has been tested. Cross-play
  and Live features remain unimplemented on Xbox 360.

## Next actions

1. Compile the new Xbox modules and a small game-core subset with OXDK on a
   runner or local setup with a legal XDK; add the native entry point.
2. Wire XInput into `C4JInput` and D3D9 clear/triangle into `C4JRender`;
   validate with OXDK's `abitest` and `d3dclear` samples.
3. Add filesystem/file-API and storage/profile modules, guard the seven
   remaining active PC/Wii U includes and add the seven missing platform
   modules before enabling full game compilation.

No console behavior, valid XEX output, completed port feature or multiplayer
compatibility is claimed.
