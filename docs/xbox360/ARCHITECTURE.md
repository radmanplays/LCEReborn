# Xbox 360 port: current architecture

Status: research snapshot of the current LCEReborn tree. The Xbox 360 code in
this branch is currently a standalone OXDK smoke test, not a game backend.
Paths below are repository-relative.

## Existing project

The game core is `source/game/` (about 2,850 C++ translation units). Its
renderer, world, UI, save formats, game networking and sound-event logic are
shared code. It is not currently independent of its platform backends: shared
headers select concrete PC or Wii U classes at compile time, and some shared
interfaces expose platform-specific types.

The existing `CMakeLists.txt`:

- Builds the game core as `lce_game` object files, excluding Wii U-only units
  such as `PlatformSoundEngineImpl.cpp` and NEX/NQR networking.
- Builds the PC platform sources in `source/platform/pc/`, shared LAN code in
  `source/net/`, and Wii U `Memory.cpp` and `System.cpp`.
- Builds PC audio from `source/platform/pc/audio/`, linked to SDL3, Opus,
  RNNoise, and game/vendor sources. It also builds zlib and libpng.
- Produces a PC client and dedicated server. The normal configure requires
  staged third-party code at `build/third_party`; the Switch path additionally
  uses devkitPro/WUT and Wii U Live service files.
- Does not currently expose a Wii U build through this root CMake project.
  The Wii U build uses `tools/build.py` and the RedHills toolchain.

`source/platform/Platform.hpp` defaults to `LCE_PLATFORM_PC` or
`LCE_PLATFORM_WIIU`; only those platforms are currently recognized.
`source/platform/{CInput,CStorage,FileApi}.hpp` select concrete implementations
with preprocessor branches. `source/platform/C4JThread.hpp`,
`C4JEvent.hpp`, `C4JStorage.hpp`, and `C4JInput.hpp` are useful shared
interfaces, although the storage and input implementations retain substantial
per-platform behavior.

## Platform replacement inventory

The following are concrete platform seams or dependencies that must be
implemented/removed from the Xbox game target. This is a source audit, not a
claim that every transitive use has been eliminated from the game core.

| Area | Current selection / direct dependency | Xbox replacement required |
| --- | --- | --- |
| Platform selection | `source/platform/Platform.hpp` now recognizes `LCE_PLATFORM_XBOX360`; the shared wrappers route to `source/platform/xbox360/*`, but those concrete headers and classes do not exist yet. PC/Wii U branches are unchanged. | Implement the missing Xbox concrete classes; audit shared headers that expose Wii U-only types such as `nn::fp::GameMode` |
| Entry and app lifecycle | `source/platform/pc/Main.cpp`; `source/platform/wiiu/Main.cpp`; Wii U Cafe callbacks and `CConsoleMinecraftApp` | XDK CRT/title entry, initialization ordering, fatal-error presentation and orderly shutdown |
| Graphics | PC OpenGL (`source/platform/pc/Renderer.*`, `GlApi.*`, `RenderShaders.*`); Wii U GX2 (`source/platform/wiiu/Renderer.*`, prepared Cafe shaders) | New XDK D3D9/Xenos device, GPU resources, render states and Xbox-native shaders; neither existing shader bytecode is portable |
| Audio | `source/platform/pc/audio/` relies on SDL3, Opus and RNNoise plus game/vendor decoders; Wii U excludes several game sound-engine units | Native audio output/mixer and asset decoder support, or proven portable decoder builds with an XDK-compatible output path |
| Input | PC `CInput` and keyboard/mouse helpers use SDL; Wii U `CInput` uses VPAD/KPAD/system UI; common `C_4JInput` is not a raw-input backend | XDK controller polling, four-player assignment, state transitions, keyboard policy and common action mapping |
| Filesystem | PC `platform/pc/FileApi.hpp`, `PcPaths.*`, `std::filesystem`; Wii U `WiiU_FileCache` and Cafe FS calls | Console mount/path model, bounded I/O, robust errors, and user/data-device routing |
| Saves/profile | PC file-backed `CStorage`; Wii U `CStorage`, NN profile/save APIs and storage workers | XContent/device enumeration, user/profile association, interrupted-save safety and world serialization compatibility |
| Threading/synchronization | PC `std::thread`, `std::mutex`, atomics and SDL; Wii U Cafe OS thread/mutex/event wrappers | XDK thread, wait/event/mutex/atomic implementations and auditing every caller's stack, priority and shutdown assumptions |
| Memory/timing | Shared allocation hooks plus Wii U MEM1/MEM2/bucket-specific assumptions; desktop heap behavior | Xenon-compatible allocation/alignment, bounded pools, timing and full-game memory budget |
| Sockets/LAN | `source/net/NetSocket.*` has Win32, POSIX, Wii U and Switch implementations; `NetLink.*` carries shared framing; `NetDiscovery.*` uses LAN discovery | Native Xbox socket startup, TCP/UDP, DNS, broadcast and cancellation while preserving existing framing |
| Live/auth/TLS | PC launcher local-file bridge; Wii U Live service clients, relay/TLS code, BearSSL/curl integration; shared game links in `source/net/` | Native authenticated HTTP/TLS and credential storage, device sessions, social/presence/invites, relay and compatible game transport; no security shortcuts |
| Build/runtime dependencies | Top-level CMake currently configures host dependencies (SDL3, zlib, libpng, Opus/RNNoise, Qt launcher, Boost and staged vendor code); Switch/Wii U use separate SDK toolchains and dependencies | A curated Xbox source/third-party list with versions, licenses, target ABI and no accidental desktop/Wii U linkage |
| C++ runtime | Shared sources use C++14 and C++17; OXDK documents `-fno-exceptions` and its libc++ configuration disables standard threading primitives | Audit/replace exceptions, thread/mutex/condition-variable use, unsupported library symbols, atomics and ABI assumptions before selecting game sources |

The SDK-independent code added so far lives in `source/platform/xbox360/`:
`Xbox360Platform.*` normalizes raw controller states and provides a
failure-reporting subsystem startup/rollback coordinator;
`Xbox360Services.hpp` specifies preliminary lifecycle, graphics, audio, input,
filesystem, storage, memory, threading, TCP, networking and clock contracts.
These contracts are not yet adapters for `C4JRender`, `C_4JInput`,
`C4JStorage`, `NetSocket`, or the game's audio engine. Their public shape is
host-tested, but XDK behavior and full-game integration remain unimplemented.

## Source map and runtime

| Concern | Existing implementation and entry points |
| --- | --- |
| Startup and shutdown | `source/platform/pc/Main.cpp` (`main`, game initialization and loop); `source/platform/wiiu/Main.cpp` (Cafe lifecycle, callbacks and loop); `source/game/core/ShutdownManager.*`; Wii U `CConsoleMinecraftApp.cpp` |
| Game loop | PC `Main.cpp` calls input/profile/storage/network/render ticks, `Minecraft::run_middle`, UI render, and `gRenderer->Present`; Wii U `Main.cpp` provides the Cafe-specific lifecycle |
| Render contract | `source/game/client/render/C4JRender.hpp` defines the large renderer contract; `source/game/client/render/Renderer.hpp` selects a platform renderer |
| PC graphics | `source/platform/pc/Renderer.{hpp,cpp}`, `GlApi.*`, and `RenderShaders.*`; OpenGL device/resources, command buffers and shader state |
| Wii U graphics | `source/platform/wiiu/Renderer.{hpp,cpp}` and prepared `shaders/RendererShaders.inc`; GX2 resources and Wii U shader binaries |
| Shader formats | PC shaders are generated/managed by the PC renderer and shader-pack code. Wii U consumes prepared Cafe/GX2 shader data. Neither is an Xbox 360 shader format. |
| Audio | Shared sound event and game logic in `source/game/client/audio/`; PC mixer/decoder in `source/platform/pc/audio/` (SDL, Opus, RNNoise and Bink decoding); the Wii U build excludes a number of sound-engine game units. |
| Input | `C_4JInput` in `source/platform/C4JInput.hpp`; PC `source/platform/pc/CInput.*` uses SDL and keyboard/mouse helpers; Wii U `source/platform/wiiu/CInput.*` maps VPAD/KPAD controllers and system UI. |
| Files | `source/platform/FileApi.hpp` selects PC file APIs or Wii U file cache; PC paths are in `PcPaths.*`; Wii U filesystem helpers and Cafe FS calls are under `source/platform/wiiu/`. |
| Saves and profiles | `C4JStorage` and `C_4JProfile` shared contracts; PC `CStorage.*` uses host files and `std::filesystem`; Wii U `CStorage.*` uses Cafe FS, NN save/profile APIs, dedicated storage workers and profile-associated data. |
| Threads and synchronization | `C4JThread`, `C4JEvent` and `CriticalSection` contracts; PC implementations use `std::thread`, `std::mutex` and atomics; Wii U uses Cafe OS thread/mutex/event APIs and explicit stacks. |
| Memory and timing | Wii U `Memory.cpp` and `System.cpp` are shared into PC where applicable; `C4JRender` also exposes MEM1/MEM2/bucket allocation hooks. PC renderer has large streaming buffers and command-buffer structures requiring a memory-budget review. |
| LAN/world networking | `source/net/NetSocket.*`, `NetLink.*`, `NetDiscovery.*` and `CPlatformNetworkManagerLan.*`; default game port is 25570. `NetLink` implements framed TCP links and uses the thread/event contracts. Socket code currently has Windows, POSIX, Wii U and Switch branches, not Xbox 360. |
| Live | PC account and social services are mediated by the launcher/Node Live bridge in `live/` and `PcLiveBridge.hpp`. Wii U `WiiULiveSignIn.*`, `WiiULiveSocial.*`, `WiiULiveGames.*`, `WiiULiveRelay.*`, and relay TLS code call the existing API and reuse `source/net/` game links. |
| Launcher | `launcher/` is the Qt desktop launcher; it downloads/imports user-provided game files, owns desktop account sessions and starts the PC client. It is not an Xbox runtime dependency or launch method. |
| Dependencies | Boost 1.53 headers, zlib 1.2.5, libpng 1.6.2, stb, RapidXML, SDL3, Opus 1.5.2, RNNoise, PC Qt launcher/Node runtime, and the separately staged WUT/BearSSL/curl pieces for Switch. `tools/build/deps.json` records staged dependency versions and licenses. |

## Port implications

The minimum safe port shape is an Xbox-specific set of concrete classes and
entry point selected from the existing interfaces. `source/platform/xbox360/`
is reserved for that future backend. The game must not be compiled with
`LCE_PLATFORM_PC` merely to reuse SDL code, nor with `LCE_PLATFORM_WIIU` to
reuse GX2/Cafe code.

Full-game CMake integration is not safe yet. It needs an explicit source list
and target-specific dependency plan: current CMake unconditionally discovers
SDL3, builds PC audio, includes PC entry-point dependencies, and makes broad
source globs. The game also uses C++14 and C++17 across targets, while OXDK
documents no exceptions and no `std::thread`/`std::mutex` support in its
libc++ configuration. Replace those platform dependencies before attempting
to compile the 2,850-unit core.

Rendering needs a new D3D9/Xbox 360 implementation of the `C4JRender`
contract, including Xbox-native shader assets and GPU resource management.
PC GLSL and Wii U GX2 shader binaries are not executable on Xbox 360. Audio,
XDK controller APIs, XContent/profile storage, threading, TLS/network sockets,
and their exact OXDK/XDK coverage remain unverified until the legal SDK and
hardware/emulator test environment are available.

The standalone build has a minimal XEX smoke target and a separate
`xbox360_game` target. Platform selection now has an Xbox branch, but the
concrete Xbox platform headers and classes are still missing. The game target's
preflight reports those gaps and active PC/Wii U includes instead of selecting
a fake backend or silently dropping game code.
