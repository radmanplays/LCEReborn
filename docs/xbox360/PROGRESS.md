# Xbox 360 port progress

Updated: 2026-12-29

## Completed

- Inspected the clean worktree, fork remote (`origin`), and existing branch;
  created `feature/xbox360-oxdk-port`. No separate upstream remote is configured.
- Mapped the existing CMake targets, PC/Wii U platform contracts, game
  lifecycle, render/audio/input/storage/threading/networking, launcher and
  Live components. See [ARCHITECTURE.md](ARCHITECTURE.md).
- Reviewed current OXDK README, Xbox 360 guide, make configuration, LLVM ABI
  patches/notes, diagnostics and samples. See [OXDK.md](OXDK.md).
- Investigated the three requested platform references and recorded the
  licensing/provenance restrictions; no external game code was reused. See
  [REFERENCE_RESEARCH.md](REFERENCE_RESEARCH.md).
- Recorded the 2.0.21119 and 2.0.21256.3 evidence and explicitly left both
  compatibility results unverified. See [XDK_COMPATIBILITY.md](XDK_COMPATIBILITY.md).
- Added an isolated CMake-to-OXDK minimal title smoke target and build guide.
  It does not select or claim to implement an Xbox game backend.
- The smoke C source passes host `cc -std=c11 -Wall -Wextra -Werror
  -fsyntax-only`; the build script passes `sh -n`, and the documented source
  paths exist. These checks do not test OXDK, XEX generation or Xbox behavior.
- CMake 3.28.3 and Ninja 1.11.1 were installed for validation. A current
  OXDK checkout was cloned outside the worktree and `./oxdk doctor` confirmed
  that the host is Linux/x86_64 and reported only missing patched LLVM and
  XDK components. The standalone CMake project and build script both reject
  a missing XDK with the expected clear diagnostic.
- With a marker-only fake XDK layout, the standalone CMake project configured
  successfully and the `xbox360_doctor` target reached OXDK discovery. The
  smoke build reached OXDK and stopped at missing patched LLVM; no SDK or
  compiler binary was copied or committed.
- The supplied archive.org hostname remained unresolvable in this environment,
  so the 21256.3 archive was not downloaded or inspected. Independent public
  build notes corroborate the 21256.3/Jul12 layout but remain untested with
  OXDK.
- A final automated acquisition attempt using the supplied archive URL failed
  at DNS resolution for `archive.org`; no fallback mirror was used because
  the task requires legitimate SDK provenance and the mirror risk was not
  acceptable.
- Added `scripts/prepare-xbox360-sdk.sh` to extract the hash-pinned 21256.3
  installer outside the repository and normalize the resulting XDK tree. It
  requires a locally supplied installer/archive, refuses unknown installer
  bytes, and never downloads or adds SDK files to Git.
- CMake now exposes `xbox360_abitest`, `xbox360_d3dclear`, `xbox360_title`,
  `xbox360_smoke`, and `xbox360_doctor` targets. The targets are configured
  and listed successfully; execution still requires patched LLVM and a real XDK.
- Exercised SDK preparation using a synthetic ZIP: the expected installer was
  extracted, then rejected by the SHA-256 guard before any SDK contents were
  unpacked. An empty cache also exits with a clear message and does not fetch.
- Audited the OXDK sample integration against the checked-out OXDK Makefiles.
  Sample sources are copied into the build tree (their compile rules emit
  object files in the working directory), OXDK/XDK/output/ABI settings are
  passed as make command-line variables, and only the assembly-shim
  `d3dclear` sample uses SysV ABI. The smoke title explicitly selects Xenon ABI.
- Added host-buildable controller normalization and platform subsystem
  lifecycle/rollback code plus preliminary graphics, audio, input, filesystem,
  storage, memory, threading, networking and clock service contracts.
- Added SDK-independent tests for controller deadzone/scaling, button and
  trigger mapping, connection transitions, subsystem initialization order,
  failure rollback and invalid configuration. `python3
  tools/tests/run_xbox360_portable_tests.py` passes with the host compiler.
- Removed the unused SDK endpoint-check GitHub Actions workflow; SDK acquisition
  remains local-only and no CI workflow is used as a proxy.
- Pulled the newly added OXDK build workflow from the fork and changed it to a
  manual build on a self-hosted `xbox360` runner. It requires local runner
  variables for the licensed XDK and Xenon-patched LLVM, pins OXDK, and no
  longer downloads/caches SDK contents from an external archive.

## Blockers and unverified work

- OXDK is available only in `/tmp` for this environment and is not vendored;
  Xenon-patched LLVM and a legal XDK are still unavailable. The smoke XEX
  cannot be built here.
- No Xbox 360 hardware/devkit or supported execution environment is available;
  boot, ABI, graphics and performance are untested.
- No SDK version is confirmed compatible with OXDK.
- The new lifecycle coordinator and service contracts have no native XDK
  adapters and are not wired into the game. The Xbox renderer/shaders, audio,
  input polling, storage/profile, filesystem, threads, memory, timing, sockets,
  TLS and Live services remain unimplemented. Existing PC/Wii U paths remain
  unchanged.
- No Xbox-to-PC/Wii U Live session or multiplayer protocol compatibility has
  been demonstrated.

## Changed files

- `docs/xbox360/ARCHITECTURE.md`
- `docs/xbox360/OXDK.md`
- `docs/xbox360/XDK_COMPATIBILITY.md`
- `docs/xbox360/REFERENCE_RESEARCH.md`
- `docs/xbox360/BUILDING.md`
- `docs/xbox360/PROGRESS.md`
- `cmake/xbox360/CMakeLists.txt`
- `source/platform/xbox360/smoke/Makefile`
- `source/platform/xbox360/smoke/main.c`
- `source/platform/xbox360/Xbox360Platform.cpp`
- `source/platform/xbox360/Xbox360Platform.hpp`
- `source/platform/xbox360/Xbox360Services.hpp`
- `tools/tests/xbox360_portable_test.cpp`
- `tools/tests/run_xbox360_portable_tests.py`
- `scripts/build-xbox360.sh`
- `scripts/build-xbox360.ps1`
- `scripts/prepare-xbox360-sdk.sh`
- `docs/architecture.md`

## Next actions

1. Integrate host-tested service contracts with existing interfaces only after
   mapping each contract to actual engine call sites; define unsupported
   features/errors explicitly.
2. With a legally supplied SDK and OXDK tree, run `oxdk doctor`, OXDK's ABI
   and D3D9 samples, then build this repository's smoke XEX. Update the SDK
   matrix only with recorded results.
3. Verify XDK title ID/storage behavior and native input/audio/network APIs.
4. Add platform selection and OS shims, then build an explicit Xbox game-core
   target without changing PC/Wii U targets. Implement the renderer from the
   shared `C4JRender` contract before advancing world, Live or cross-play work.

No console behavior, valid XEX output, completed port feature, or multiplayer
compatibility is claimed.
