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

The standalone build added in this branch deliberately builds only a minimal
XEX smoke test. It does not add Xbox 360 to `Platform.hpp`, select a fake
backend, or claim game functionality.
