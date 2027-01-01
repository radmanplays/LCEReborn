# Xbox 360 implementation audit

Audited: 2027-01-01

## Current state

This branch is a partial Xbox 360 platform port. It is not yet a playable
LCEReborn game and does not yet produce a game XEX. The smoke title and
platform-module XEX are separate test programs.

Estimated progress toward a playable game: approximately 17%. This is an
engineering estimate based on working game features, not a count of files or
tests. The entry point and a basic single-slot save-list path are now present,
but the renderer still submits no game geometry and the full game target has
not been compiled.

## Build and verification

- The public target is `radmanplays/LCEReborn`, branch
  `feature/xbox360-oxdk-port`.
- The top-level CMake build remains PC-first. Xbox uses
  `cmake/xbox360/CMakeLists.txt` and OXDK Makefiles.
- OXDK needs a separately supplied Microsoft Xbox 360 XDK. No SDK is committed
  to the repository. CI restores pre-provisioned licensed SDK and compiler
  caches; it does not download or unpack an XDK installer.
- Portable platform regression workflow run 74068 passes on commit
  `245184dc96eef8e7ba93754ba509cefc4c2d46ce`. It covers the host-side
  platform modules, current save/load/list regression cases, and source-plan
  checks.
- OXDK workflow run 74083 is checking that same commit. It has passed the
  SDK-independent tests and is restoring the cached licensed XDK and patched
  Xenon LLVM toolchain; native module compilation and linking have not yet
  been verified for this commit.
- Earlier OXDK runs reached the module linker. One failed due to a duplicate
  `gStorage` symbol in the module-test entry point; the redundant definition
  was removed in commit `b11ae4986c717be86ec8ff4012556d77459b1cfa`.
- The previously verified OXDK success built the platform-module test XEX
  and smoke XEX and validated XEX2 structure. That was not a game build.
- No full-game XEX has been compiled or linked. No emulator or console
  execution test has been completed.
- The local development environment does not contain the OXDK checkout,
  patched Xenon LLVM toolchain or supplied XDK.

## Existing Xbox platform integration

The shared platform selection is already present. `source/platform/Platform.hpp`
recognizes Xbox 360, and the following shared wrappers select Xbox-specific
headers:

- `CInput.hpp`, `CStorage.hpp`, `CProfile.hpp`
- `FileApi.hpp`, `FileSystem.hpp`, `Runtime.hpp`
- `C4JThreadImpl.hpp`, `C4JEventImpl.hpp`, `C4JEventArrayImpl.hpp`
- `game/client/render/Renderer.hpp`

The first group of wrappers is not evidence that every subsystem is complete;
some selected implementations still contain placeholders.

| Area | Current files | Actual state |
| --- | --- | --- |
| Controller model | `Xbox360Platform.{hpp,cpp}` | Converts four raw controller slots into normalized buttons, sticks, triggers and connection transitions. |
| Input | `Xbox360Input.{hpp,cpp}`, `CInput.{hpp,cpp}` | Uses XInput polling and maps controller state into the game `C_4JInput` interface. Core pad mapping and right-stick bit directions are covered by host tests. Keyboard/text entry and touch/device-specific behavior remain unsupported. |
| Threading and events | `C4JThreadImpl.*`, `C4JEventImpl.*`, `C4JEventArrayImpl.*`, `CriticalSection.cpp`, `Runtime.*`, `TLSStorage.hpp` | Concrete XDK thread/event, wait, critical-section and TLS primitives. They compile into the small OXDK module test. The shared game still has many standard threading call sites; the OXDK configuration disables standard C++ threading. |
| Filesystem | `FileApi.*`, `FileSystem.*`, `Xbox360FileSystem.*` | XDK file wrappers, directory access and service functions are present. Atomic temporary-file replacement is used by the lower-level file service. |
| World save data | `CStorage.*` | Has a bounded in-memory buffer, checked reads and atomic write-through-file-service for one save path. A basic single-slot save-list record, title/thumbnail handoff, load callback, and deletion callback are implemented and host-tested. Recursive file listing, rename, delete and directory creation are present. Multiple independently named save slots, persistent save metadata, device selection, title-specific path policy, options/profile persistence, complete copy/rename flows and DLC mounting/enumeration remain incomplete or stubbed. |
| Profiles | `CProfile.*` | Placeholder local/offline profile adapter. Startup creates a local profile and Live sign-in remains disabled. Profile identity, achievements, rich presence, avatar services and persistent profile/options storage are not complete. |
| Graphics device | `Xbox360Graphics.*` | Creates a D3D9 device, clears color/depth, presents and releases it. The adapter can access the device, but no draw pipeline has been completed. |
| Renderer interface | `Renderer.hpp`, `Renderer.cpp` | Implements the 124 Xbox-side `C4JRender` virtual methods so the engine has a concrete adapter. Device lifecycle, frame begin/present/clear, column-major matrix stacks and aligned memory hooks are implemented and host-tested. Texture/shader methods, command buffers, and GPU geometry submission remain unsupported. `DrawVertices` records the unsupported draw instead of silently pretending it rendered. |
| Renderer vertex contract | `Xbox360VertexFormat.hpp` | Defines standard/terrain strides, decodes the current 16-byte compact terrain stream, and expands quad indices to triangles. Portable tests cover layout, decode, indices and matrix operations. These CPU helpers are not a GPU renderer. |
| Networking | `source/net/NetSocket.cpp`, `CPlatformNetworkManagerLan.*`, `NetLink.*`, `NetDiscovery.*` | XNet/Winsock sockets, DNS, direct TCP/UDP and local LAN beacon discovery are wired into the shared LAN path. Xbox Live/QNet is not used. Internet connections beyond LAN require directly reachable addresses; there is no relay or full NAT traversal. |
| Game startup | `source/platform/xbox360/Main.cpp`, `CConsoleMinecraftApp.cpp` | A platform entry point now initializes core services, offline profile, storage, game caches, the shared Minecraft runtime, local network manager, and a frame/UI loop. It has not yet been included in a full native game compile/link or run on console. |

## Renderer reuse review

See `docs/xbox360/RENDERER_REUSE_AUDIT.md` for the detailed review.

The older private Xbox project has a useful CPU-side optimization: its terrain
tessellator packs four vertices into a 32-byte compact quad record (8 bytes
per vertex), with an additional explicit-UV record for quads that cannot use
the shared axis-aligned UV representation. The matching renderer is supplied
as a prebuilt `4J_Render.lib`; its Xenos shader decoder and renderer
implementation are not present as reusable source in that tree.

The current LCEReborn engine already uses a different compact terrain stream:
16 bytes per vertex, plus per-quad sideband data. The 32-byte standard vertex
format is also retained for non-terrain content. The Wii U renderer confirms
these current-engine strides, but its GX2 shader objects are not transferable
to Xenon.

The clean-room implementation should keep the current engine's 16-byte
terrain and 32-byte standard formats and create a new Xenon D3D9 backend with
matching shader microcode. The older 8-byte encoding should only be considered
after a compatible decoder is independently implemented and benchmarked on
hardware. Reusing the old binary renderer or its proprietary shader assets is
out of scope.

## Missing work and blockers

### Required to compile the game target

The current `tools/xbox360/game_build.py` source plan contains 2,880 translation
units: 2,845 selected game sources, 12 vendor sources, 8 shared network
sources and 15 existing Xbox platform sources. The source inventory is
generated, but the real game build is blocked.

The required platform-file list now has all 13 of 13 entries, including
`source/platform/xbox360/Main.cpp`. A concrete `Renderer.hpp` and
`Renderer.cpp` exist and the renderer source is included in the OXDK
module-test target. There are no `PlatformTiming.cpp` or `TLSStorage.cpp`
translation units because timing/TLS are currently header-based. The presence
of an entry point does not yet prove that the complete game source set builds.

The game source plan also expects staged third-party source directories:
`boost/boost`, `curl/include`, `stb`, `zlib`, `libpng`,
`libpng-wiiu` and `rapidxml`. A dependency review is needed to decide which
sources are actually required on Xbox, identify Xenon-compatible versions,
and avoid bringing in platform-incompatible PC or Wii U dependencies.

### Required to run the game

1. Implement a concrete Xbox renderer for the `C4JRender` contract:
   device lifecycle, shader creation, vertex declarations, terrain and standard
   vertex input, indexed/primitive drawing, texture upload/sampling, matrices,
   blending/depth/culling, viewport/scissor, command buffers and resource
   lifetime. The existing clear/present service is only the first device step.
2. Finish and compile the Xbox `Main.cpp` startup, initialization, frame
   loop, orderly shutdown and platform-specific system entry. The initial
   shared-game lifecycle is present, but the full game target and real
   console boot path are not verified. The PC `Main.cpp` is not reusable
   as-is because it depends on SDL, PC launch options, desktop services and
   Discord integrations.
3. Replace audio stubs with an independently implemented Xbox audio output
   and connect it to the game sound engine.
4. Finish persistent offline profiles and storage. The current save path is
   still a single file and does not meet the game's full save/profile contract.
5. Audit and adapt unsupported standard threading, synchronization, exception,
   allocation and ABI usage across the game sources. The Xbox modules alone
   do not make the full source tree Xenon-compatible.
6. Stage only third-party source dependencies required for the Xbox target;
   validate license, source provenance, compiler support and architecture.
7. Complete full-game compile/link, XEX2 validation, emulator testing where
   supported, and real-console testing.

## Deliberate exclusions

Do not import the older `4J_Render.lib`, other prebuilt 4J libraries, old 4J
headers, QNet, XUI, Sentient, XACT/XAudio, Kinect data, game binaries or copied
comment blocks. OXDK's separately supplied Microsoft XDK must not be committed
or redistributed by this project.

Xbox multiplayer remains direct LAN/TCP/UDP. Do not add Xbox Live login,
account tokens, Live invites, Live matchmaking or QNet dependencies.

## Current verification boundary

A green portable workflow proves only the tested host-side logic. A green
OXDK module workflow proves that the selected small Xbox platform modules
compile and link into their test XEX with the cached OXDK/XDK toolchain.
Neither proves that the full game source compiles, that the game renderer
works, that profile/options data is persistent, that a save survives console
power loss, or that a complete game XEX boots and runs on hardware.
