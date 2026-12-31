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

## Verification in this environment

- `python3 tools/tests/run_xbox360_portable_tests.py` passes after the
  platform-wrapper changes.
- Host syntax checks and shell syntax checks pass for the changed smoke and
  script files.
- `python3 tools/xbox360/game_build.py list` writes the 2,866-entry plan.
- CMake 4.5.2 configured the standalone project with a local OXDK checkout
  and a marker-only fake XDK. `xbox360_game_plan` passed; `xbox360_game`
  stopped at preflight with 27 expected blockers (13 missing platform modules,
  7 missing third-party directories, 7 active PC/Wii U includes). No compile
  or link was attempted.
- Missing-XDK configure failed with the intended clear diagnostic.
- No real game compile, XEX link, XEX2 inspection, emulator run or console run
  was possible: OXDK, patched Xenon LLVM, an extracted XDK and hardware are
  absent.

## Blockers and unverified work

- No Xbox platform implementation exists yet: entry point, D3D9 renderer,
  shaders, audio, XInput polling, storage/profiles, filesystem, threads,
  memory/timing, sockets and TLS/Live adapters all remain unimplemented.
- The engine still selects PC or Wii U concrete classes in shared headers and
  contains unguarded PC/Wii U/switch includes. About 167 standard threading
  call sites, exception usage and Xenon ABI/bitfield boundaries need an audit.
- No SDK version is confirmed compatible with OXDK. No smoke XEX or real game
  XEX was built in this environment.
- No Xbox-to-PC/Wii U Live or multiplayer session has been tested. Cross-play
  and Live features remain unimplemented on Xbox 360.

## Next actions

1. Add concrete Xbox 360 platform headers/implementations for `C4JThread`,
   events, filesystem and clock, then compile a small game-core subset with
   OXDK once a legal local SDK and patched LLVM are available.
2. Implement the native entry point and D3D9 clear/triangle path behind
   `C4JRender`; validate with OXDK's `abitest` and `d3dclear` samples.
3. Continue the dependency audit report to remove or adapt the remaining
   unguarded platform includes before enabling full game compilation.

No console behavior, valid XEX output, completed port feature or multiplayer
compatibility is claimed.
