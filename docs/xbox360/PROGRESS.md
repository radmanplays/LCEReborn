# Xbox 360 port progress

Updated: 2027-01-01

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

## Stage 5 (native module build verified on runner, include guards)

- Added concrete `XboxFileSystemService` (`Xbox360FileSystem.*`) using XDK
  Win32 file calls with chunked read/write, `.tmp` plus `MoveFileExA` atomic
  replacement, remove and recursive directory creation. Host-tested with the
  fake SDK.
- Added `source/platform/xbox360/modules_test/` and its OXDK Makefile. It
  compiles and links `Runtime`, thread, event, event-array, critical-section,
  platform, input, graphics and filesystem modules into a small native test
  XEX using `XENON_ABI=1`, libc++ headers and XDK `xapilib,d3d9,libcMT`.
- Restored `.github/workflows/oxdk-xbox360.yml` as a cache-only workflow. It
  restores the existing licensed-XDK and patched-LLVM caches and never
  downloads or extracts an SDK. It adds case aliases for the lowercased cache
  (`TechPreview`, mixed-case XDK headers, `libcMT.lib`), exposes the patched
  LLVM tools on `PATH`, compiles/links the module XEX, builds the smoke XEX,
  runs `xexcheck.py` and `xexdump.py`, and uploads both XEX artifacts.
- Fixed native compile and link errors found on the real toolchain:
  XDK mixed-case header aliases; XDK `Rtl*CriticalSection` macro collision;
  duplicate `InterlockedCompareExchangeRelease*` definitions that the XDK
  already provides; missing `llvm-objcopy`/`llvm-ar`/`llvm-nm` on `PATH`;
  and the `libcMT.lib` case mismatch in the normalized cache.
- GitHub Actions run 26 (`53016520477`) at commit `234c91ad` succeeded on the
  runner with the real OXDK/XDK toolchain: module XEX and smoke XEX built,
  XEX2 structural checks passed, and artifacts uploaded. This is a build and
  structural check only; no emulator or console run was done.
- Guarded the seven active PC/Wii U includes in shared game files so they are
  selected only for their platform. Added disabled Xbox branches for Live
  social UI/avatar functions that have no Xbox networking yet. Preflight no
  longer reports active PC/Wii U includes.
- Added `tools/xbox360/prepare_xdk_aliases.py` with a host test for the
  mixed-case header symlink scan.

## Verification in this environment

- `python3 tools/tests/run_xbox360_portable_tests.py` passes: platform tests,
  Xbox platform module tests (thread, event, runtime, input, graphics,
  filesystem), 9 source-plan preflight/staging tests and the XDK alias test.
- Host syntax checks and shell syntax checks pass for the changed smoke and
  script files.
- `python3 tools/xbox360/game_build.py list` writes the 2,874-entry plan
  (2,845 game, 12 vendor, 8 net, 9 platform).
- `python3 tools/xbox360/game_build.py preflight` reports 14 blockers (7
  missing platform modules, 7 missing third-party directories) and no active
  PC/Wii U includes.
- GitHub Actions run 26 (`53016520477`) of `oxdk-xbox360.yml` succeeded on the
  remote `feature/xbox360-oxdk-port` commit `234c91ad`: native module test XEX
  and smoke XEX built with OXDK/XDK, XEX2 checks passed, artifacts uploaded.
  It used the already cached licensed XDK and patched LLVM.
- No real game compile, game XEX link, emulator run or console run was
  possible locally or on the runner: OXDK and XDK are absent locally, the game
  modules and third-party layout are incomplete, and hardware is absent.

## Blockers and unverified work

- The thread, event, critical-section, runtime-helper, filesystem, XInput
  polling and D3D9 clear/present modules compile and link with OXDK/XDK in the
  module test XEX. They are not wired into the game. The entry point,
  `C4JRender` game renderer, shaders, audio, storage/profiles, sockets and
  TLS/Live adapters remain unimplemented.
- The engine still selects missing Xbox platform classes in shared headers.
  About 167 standard threading call sites, exception usage and Xenon
  ABI/bitfield boundaries need an audit.
- No SDK version is confirmed compatible beyond this cached XDK compile, link
  and XEX2 structural check. No real game XEX was built.
- No Xbox-to-PC/Wii U Live or multiplayer session has been tested. Xbox Live
  features remain disabled and cross-play remains unimplemented on Xbox 360.

## Next actions

1. Add the native entry point and remaining Xbox platform wrappers
   (`CInput`, `CStorage`, `CProfile`, `FileApi`, `FileSystem`, `Renderer`),
   plus the third-party Xbox layout, before enabling full game compilation.
2. Wire XInput into `C4JInput` and D3D9 clear/triangle into `C4JRender`;
   validate with OXDK's `abitest` and `d3dclear` samples.
3. Add native audio, networking and homebrew storage/profile adapters; keep
   Xbox Live disabled and use only LCEReborn Live infrastructure for online
   play.

No console behavior, valid XEX output, completed port feature or multiplayer
compatibility is claimed.

## Stage 6 (platform adapter wrappers and module XEX link)

- Added concrete Xbox 360 adapter wrappers:
  - `FileApi.hpp`/`FileApi.cpp`: XDK file-handle wrappers and aliases over
    `XboxFileSystemService`.
  - `CInput.hpp`/`CInput.cpp`: concrete adapter over `XboxInputService`.
  - `CProfile.hpp`/`CProfile.cpp`: minimal offline/local profile adapter stubs
    generated from the shared `CProfile` interface.
  - `CStorage.hpp`/`CStorage.cpp`: minimal storage adapter stubs generated
    from the shared `CStorage` interface.
- Added the new wrappers to `source/platform/xbox360/modules_test/Makefile`
  and the module link smoke test.
- Host portable tests pass: `python3 tools/tests/run_xbox360_portable_tests.py`.
- GitHub Actions run (commit `67a0cec9`) completed successfully: module test XEX
  and smoke XEX built and linked with the real OXDK/XDK toolchain.
  `CProfile` and `CStorage` remain compile/link stubs only; real local
  profile and save behavior is not implemented. Renderer, audio, storage
  integration, sockets, TLS, Live and multiplayer remain unimplemented.

## Stage 7 (minimal real storage and offline profile behavior)

- `CStorage` now performs real file-based save/load through the XDK file wrappers:
  Init, DoesSaveExist, GetSaveState, AllocateSaveData, SetSaveDataSize,
  GetSaveData, SaveSaveData and LoadSaveData.
- `CProfile` now reports an offline guest profile: IsSignedIn, IsGuest,
  GetPrimaryPad, GetMiiName, GetGamertag and GetDisplayName return offline
  values; GetXUID zeroes the output without requiring PlayerUID construction.
- GitHub Actions run (commit `258ea60a`) completed successfully.
