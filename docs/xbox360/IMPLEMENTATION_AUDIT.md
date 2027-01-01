# Xbox 360 implementation audit

Audited: 2026-12-31

This audit replaces the earlier progress claims where they disagree with the
tree. The branch contains OXDK research, standalone smoke and platform-module test
targets, verified runner builds of both small XEX titles, portable service
tests and documentation. It does not contain a playable Xbox 360 port.

## Branch and build state

- The fork `origin` is `radmanplays/LCEReborn`. The remote branch
  `feature/xbox360-oxdk-port` holds the Stage 5 work verified by run 26.
- There is no local `main` ref in this checkout. The port work starts after
  `a03324fb` and changes 19 files before this audit.
- The top-level `CMakeLists.txt` is PC-first. It requires staged third-party
  sources (`build/third_party`), downloads SDL3, Opus and RNNoise, builds PC
  audio, and compiles `source/platform/pc` plus shared Wii U memory/timing
  files. It cannot configure for Xbox 360 and must stay unchanged for PC.
- `cmake/xbox360/CMakeLists.txt` is a separate, `LANGUAGES NONE` wrapper around
  OXDK Makefiles. It produces `default.xex` from a 9-line C smoke title. It
  also exposes OXDK `abitest`, `d3dclear` and `title` sample targets.
- `.github/workflows/oxdk-xbox360.yml` is cache-only: it restores existing
  licensed-XDK and patched-LLVM caches and fails if they are absent. It never
  downloads or extracts an SDK. It prepares case aliases for the normalized
  cache and runs OXDK build, XEX2 validation and artifact upload.
- The module test XEX and smoke XEX were built with the real cached OXDK/XDK
  in GitHub Actions run 26. No game XEX was built or run.
- `scripts/prepare-xbox360-sdk.sh` previously contained a pinned SHA-256,
  hardcoded installer offsets and extraction logic. The installer was never
  available to verify those values. Extraction is now disabled; the script
  only validates a locally extracted XDK supplied by the developer.
- Portable unit tests pass on the host. The module test XEX and smoke XEX
  build and pass XEX2 structural checks on the runner. No emulator or console
  run was done. OXDK, its patched Xenon LLVM and a real XDK are unavailable
  locally.

## Existing implementation

| Area | Files | Actual state |
| --- | --- | --- |
| OXDK research | `docs/xbox360/OXDK.md`, `XDK_COMPATIBILITY.md` | Documents OXDK's Xenon ABI, `-fno-exceptions`, disabled standard threads, libc++ options, XDK layout and unknown SDK compatibility. No SDK is confirmed compatible. |
| Build wrapper | `cmake/xbox360/CMakeLists.txt` | Builds only OXDK samples and the smoke title. Requires an XDK marker file and local OXDK checkout. |
| Smoke title | `source/platform/xbox360/smoke/main.c`, `Makefile` | Prints one `DbgPrint` line, returns to firmware, uses `xapilib` and `libcmt`. No graphics, input, storage, audio or network. |
| Controller model | `source/platform/xbox360/Xbox360Platform.{hpp,cpp}` | Converts a raw 4-slot controller state into normalized sticks, triggers, buttons and connect/disconnect transitions. This is host code, not XInput polling. |
| Lifecycle model | `source/platform/xbox360/Xbox360Platform.{hpp,cpp}` | `PlatformRuntime` initializes eight abstract subsystems in order and rolls back on failure. It is not used by the game or by the smoke title. |
| Service contracts | `source/platform/xbox360/Xbox360Services.hpp` | Abstract graphics, audio, input, filesystem, storage, memory, threading, TCP/UDP/HTTPS and clock interfaces. Input polling and graphics clear/present now have concrete services (below); no service has an adapter to the game. |
| XInput service | `source/platform/xbox360/Xbox360Input.{hpp,cpp}` | Concrete `InputService`: polls four controllers with `XInputGetState` and maps raw state and connect/disconnect transitions through `ControllerStateMapper`. Host-tested and compiled/linked in the module test XEX; not wired to `C_4JInput`. |
| D3D9 clear/present service | `source/platform/xbox360/Xbox360Graphics.{hpp,cpp}` | Concrete `GraphicsService`: creates a 640x480 D3D9 device, clears color in `BeginFrame`, presents and releases. Host-tested and compiled/linked in the module test XEX; no triangle, texture, state or shader path; not wired to `C4JRender`. |
| Filesystem service | `source/platform/xbox360/Xbox360FileSystem.{hpp,cpp}` | Concrete `XboxFileSystemService` using XDK Win32 file calls for chunked read, atomic `.tmp`/`MoveFileExA` write, remove and directory creation. Host-tested and compiled/linked in the module test XEX; not wired to the game filesystem. |
| Portable tests | `tools/tests/xbox360_portable_test.cpp`, `tools/tests/xbox360_modules_test.cpp`, `tools/tests/xbox360_fake_sdk/`, `tools/tests/test_xbox360_game_build.py`, `tools/tests/test_xbox360_xdk_aliases.py` | Controller normalization and lifecycle tests; host tests of event, thread, critical-section, runtime-helper, filesystem, XInput and D3D9 clear/present modules against fake SDK headers; 9 source-plan preflight/staging tests; XDK alias helper test. |
| Thread/event/runtime modules | `source/platform/xbox360/C4JThreadImpl.*`, `C4JEventImpl.*`, `C4JEventArrayImpl.*`, `Runtime.*`, `CriticalSection.cpp`, `PlatformTiming.hpp`, `TLSStorage.hpp` | Concrete XDK Win32/XTL implementation: `CreateThread`, events, `WaitForMultipleObjects`, `XSetThreadProcessor`, TLS, `GetLastError`, critical sections. Compiled and linked with OXDK/XDK in the module test XEX; not wired to the game. |
| Build scripts | `scripts/build-xbox360.{sh,ps1}`, `scripts/prepare-xbox360-sdk.sh` | Configure the standalone CMake wrapper; SDK path is supplied locally and validated. |

## Missing implementation

- **Game entry and platform selection.** `source/platform/Platform.hpp` only
  recognizes PC and Wii U. `CInput.hpp`, `CStorage.hpp`, `FileApi.hpp`,
  `FileSystem.hpp`, `Runtime.hpp`, `CProfile.hpp`, `C4JThreadImpl.hpp`,
  `C4JEventArrayImpl.hpp` and `game/client/render/Renderer.hpp` only include
  PC or Wii U concrete classes. There is no Xbox 360 branch, entry point or
  shutdown path.
- **Real game target.** No target compiles `source/game/`, `source/vendor/`,
  shared `source/net/` or an Xbox platform layer. The smoke title is not the
  game. The top-level source list has 2,851 `source/game/*.cpp` units before
  exclusions; the PC build excludes Wii U middleware units and adds 12 vendor
  units. The shared tree also includes platform headers directly in many
  files, including PC/Wii U/switch paths that need guarded adapters.
- **Renderer/shaders.** `C4JRender` has a large contract covering matrices,
  command buffers, textures, states, viewports, thumbnails, memory buckets and
  D3D/2D drawing. PC OpenGL and Wii U GX2 backends cannot be reused. A
  clear/present service creates a D3D9 device, but there is no state
  translation, vertex/index buffer, triangle, texture or shader path, and it
  is not wired to `C4JRender`. PC shaders and Wii U shader data are not Xenon
  shaders.
- **Input.** A host-tested `XInputGetState` polling service exists, but there
  is no mapping into `C_4JInput`, four-player assignment, connection callback,
  keyboard/text entry, or split-screen profile mapping.
- **Audio.** No native audio device, mixer, voice decoder or sound-bank
  integration. The PC SDL/Opus/RNNoise audio stack is not an Xbox dependency.
- **Filesystem and saves.** No Xbox file API, mount/path mapping, directory
  enumeration, storage-device discovery, XContent/profile domain, safe atomic
  save replacement, save metadata/thumbnail support or DLC/pack access.
  `C4JStorage` remains selected to PC or Wii U only.
- **Threads, events and atomics.** Xbox modules for `C4JThread`, `C4JEvent*`,
  critical sections, TLS and runtime helpers exist (not compiled with the
  real XDK). The shared tree still has about 167 uses of `std::thread`,
  `std::mutex`, `std::condition_variable` or `std::atomic`. OXDK documents
  that its libc++ configuration disables standard threading; XDK thread
  primitives must replace the unsupported uses.
- **Memory and timing.** No Xenon heap/alignment policy or bounded memory
  plan. Wii U MEM1/MEM2 concepts do not apply. Timing uses the XDK clock
  declarations in `PlatformTiming.hpp`; no console or emulator timing test
  has run.
- **Networking.** `source/net/NetSocket.cpp` now has an Xbox XNet/Winsock
  backend for IPv4 TCP/UDP, DNS and title-IP discovery. The existing
  `CPlatformNetworkManagerLan`, `NetLink` framing and UDP beacon discovery
  provide direct LAN hosting and joining. This path does not use Xbox Live,
  QNet, account invites or the Wii U relay. Internet play beyond directly
  reachable addresses still depends on router/NAT configuration; no TLS/HTTPS
  service has been added to the Xbox target.
- **Live and cross-play.** No Xbox Live sign-in exists or should be added.
  No LCEReborn Live authentication, token storage, presence, friends,
  invitations, voice, matchmaking, relay or cross-play session has been
  implemented or tested on Xbox 360.

## Broken or incomplete integration

- `Xbox360Platform.*` and `Xbox360Services.hpp` are disconnected from all
  game call sites. Mapping them to `C4JRender`, `C_4JInput`, `C4JStorage`,
  `FileApi`/`FileSystem`, `C4JThread`/events, `NetSocket`/`NetLink` and the
  game sound engine has not started.
- The smoke Makefile uses `XENON_ABI=1` and `XDK_LIBS=xapilib,libcmt`, but
  this branch has never linked or executed it with a real XDK. A marker file
  check is not compatibility validation.
- The top-level `CMakeLists.txt` hard-codes `LCE_PLATFORM_PC` and desktop
  dependencies. It must not be reused directly for Xbox.
- Many shared game files include PC or Wii U headers under platform guards,
  and some legacy engine code still names Xbox-era PIX/XUser/XPARTY symbols.
  `source/game/core/PIXNamedEvents.cpp` provides no-op stubs for
  `XUserGetSigninInfo`, `XPartyGetUserList` and related calls. These are not
  services to connect to; the port must keep them disabled or replace them
  with local homebrew profile behavior. Existing asset/UI strings that mention
  Xbox are legacy content names, not network services.
- No port file contains an Xbox Live API call, Microsoft account endpoint or
  Microsoft-operated service URL. The removed workflow and prep script were
  the only port-side references to external SDK acquisition URLs. The Live
  functionality must use the project's own documented API/relay
  infrastructure only.

## Build blockers

1. **Missing local toolchain and legal SDK.** This workspace has no OXDK
   checkout, no patched Xenon LLVM, no extracted XDK and no hardware/devkit.
   The runner builds small XEX titles from existing caches, but the game build
   still cannot be compiled or executed.
2. **Limited SDK compatibility.** The cached XDK compiles, links and passes
   XEX2 structural checks for the module test and smoke XEX. It is not proven
   by an emulator or hardware run, and the game has not built with it.
3. **Unverified extraction.** The old installer hash and offsets could not be
   checked against the installer. Extraction has been disabled instead of
   keeping an unverifiable path.
4. **Missing Xbox platform classes.** `CInput`, `CStorage`, `CProfile`,
   `FileApi`, `FileSystem`, `Renderer` and `Main.cpp` are still missing, so
   platform selection cannot compile shared game code.
5. **No Xenon-compatible shaders/assets.** The game renderer needs a native
   shader pipeline and verified resource formats; PC/Wii U shader binaries
   are not interchangeable.
6. **Runtime audit incomplete.** C++ exceptions are globally unavailable under
   OXDK, standard threads/mutexes are disabled and 167 standard threading call
   sites still need replacement or exclusion. Large aggregate ABI calls and
   bitfield layouts need OXDK ABI checks.
7. **No third-party layout for Xbox.** The root build expects Boost, zlib,
   libpng and other PC staging. An Xbox dependency plan must identify only
   legal, Xenon-buildable sources needed by selected game units.
8. **No hardware/emulator verification.** The small XEX titles passed XEX2
   structural checks only. Game XEX execution, emulator checks where valid,
   and real console tests remain undone.

## Test status

| Check | Result |
| --- | --- |
| `python3 tools/tests/run_xbox360_portable_tests.py` | Passed on host (`c++`): platform tests, Xbox platform module tests against fake SDK headers, 9 source-plan tests and XDK alias test |
| `python3 tools/tests/test_xbox360_game_build.py` | Passed; 9 tests cover source listing, preflight blockers and staging behavior |
| `python3 tools/tests/test_xbox360_xdk_aliases.py` | Passed; mixed-case include aliases created only for existing lower-case files |
| Shell syntax checks of Xbox scripts | Passed |
| `python3 tools/xbox360/game_build.py list` | Passed; wrote 2,874 source entries (2,845 game, 12 vendor, 8 net, 9 platform) |
| CMake configure (4.5.2) with local OXDK and marker-only fake XDK | Passed for target generation; not a build test |
| `xbox360_game_plan` target | Passed earlier; it now uses the same 2,874-entry source plan |
| `xbox360_game` target / preflight | Stopped at preflight with 14 real blockers (7 missing platform modules and 7 missing third-party directories); no active PC/Wii U includes; OXDK was not invoked |
| Missing-XDK configure diagnostic | Failed as intended with the clear `XDK_DIR` message |
| OXDK `doctor` / ABI sample / D3D9 sample / module and smoke XEX | GitHub Actions run 26 (`53016520477`) on remote `feature/xbox360-oxdk-port` at commit `234c91ad` succeeded with cached SDK and patched LLVM: module test XEX and smoke XEX built, `xexcheck.py`/`xexdump.py` passed, artifacts uploaded. No emulator was run. Run 13 built only the smoke XEX. |
| Real game compile/link, XEX2 validation, emulator or console run | Not run; missing platform classes and third-party layout |
| PC/Wii U/Switch builds | Not rerun; changed files keep PC/Wii U paths behind their platform guards; should be unchanged |

## Recommended implementation order

1. Keep Stage 1 security cleanup complete: no automatic SDK download or
   unverified extraction; use a local XDK supplied by the developer.
2. Implement explicit Xbox source/dependency selection and a real game CMake
   target, with fail-fast diagnostics for missing OXDK/LLVM/XDK and a source
   audit that rejects SDL/PC/Wii U backends.
3. Add the concrete Xbox platform seam classes and native entry point, then
   compile a minimal game-core subset with clear unsupported-feature errors.
4. Implement D3D9/Xenos device creation, clear, triangle, texture and states,
   then adapt the `C4JRender` contract and native shaders.
5. Add XInput polling and map it to `C_4JInput`.
6. Add native audio output and the game sound path.
7. Add filesystem/storage/profile support with atomic save replacement and
   preserved world format.
8. Replace unsupported threading/atomics/exceptions and audit ABI boundaries.
9. Implement sockets, DNS, HTTPS/TLS with certificate verification, then
   LCEReborn Live authentication, social, relay and cross-play against PC or
   Wii U.
10. Verify with OXDK ABI/D3D samples, XEX2 checks and real hardware. Do not
    claim a completion level beyond what was actually executed.

## Homebrew boundary

Online features are optional. This port must not call Xbox Live, use a
consumer Microsoft account, use Microsoft-operated relays or contact
Microsoft service endpoints. The existing legacy `XUserGetSigninInfo` and
`XPartyGetUserList` stubs in `source/game/core/PIXNamedEvents.cpp` must not
be connected to any service. LCEReborn Live networking, when implemented, must
use the project's own compatible API and community-operated relay
infrastructure, with local homebrew profiles for local play.
