# Xbox 360 reference research

Research performed 2026-12-28. The references below are not interchangeable
source trees. The goal is to understand the platform requirements for
LCEReborn, not to transplant an older game implementation.

## Compatibility matrix

| System | LCEReborn implementation | Xbox 360 reference evidence | Required work |
| --- | --- | --- | --- |
| Lifecycle/build | PC `source/platform/pc/Main.cpp`, Wii U `source/platform/wiiu/Main.cpp`; PC CMake builds a host executable | OXDK `docs/xbox360.md` describes XEX2 titles and samples. `MinecraftLCE-7thGen` README lists VS2010 plus Xbox SDK. | Add a true XEX entrypoint/runtime target; smoke build exists, full game lifecycle remains unimplemented |
| Graphics | `C4JRender` contract; PC OpenGL renderer, Wii U GX2 renderer and separate prepared shader formats | OXDK includes a D3D9 clear sample. `MinecraftLCE-7thGen` README lists DirectX 9c and XDK requirements, but its graphics source was not reviewed. | Implement a separate Xbox D3D9 renderer, Xbox GPU resource lifecycle and native shader pipeline; compare output against the shared render contract |
| Audio | Shared events; SDL-backed PC mixer and decoders; Wii U target excludes selected audio units | None of the reference material reviewed establishes a reusable, licensed audio backend | Identify the chosen SDK's supported audio API, then implement a backend and sound/resource lifecycle |
| Controller | Shared `C_4JInput`; SDL PC path and Cafe VPAD/KPAD path | Reference README says the source builds for Xbox 360 but gives no controller API details | Implement Xbox controller polling, disconnect/player mapping and shared action semantics |
| Storage/saves | `C4JStorage`; PC filesystem saves and Wii U Cafe FS/NN save/profile APIs | Reference README's build requirements do not establish save APIs or behavior | Implement user/profile-bound XContent storage, safe interrupted writes and compatible world payloads |
| Threads/synchronization | Shared `C4JThread`/event contracts; PC standard threading, Wii U Cafe OS threads and synchronization | OXDK documents XDK `CreateThread` rather than `std::thread`/`std::mutex` in its libc++ setup | Provide native thread/event/mutex/atomic support and audit stack sizes, callbacks and shutdown order |
| LAN networking | `source/net/` TCP/UDP framing and discovery; PC sockets and Wii U/Switch-specific branches | Reference README does not document sockets or protocol implementation | Add Xbox socket backend while preserving `NetLink` framing; verify the target's NAT/socket behavior |
| LCE Live | PC launcher-owned bridge; Wii U API client, presence, social, listing, ticket and TLS relay components; shared game `NetLink` | No inspected reference establishes compatibility with the LCEReborn Live API/protocols | Reuse shared API/protocol behavior only after platform requirements are satisfied; never bypass account authorization/TLS; run actual join and cross-play tests |

## Reference findings and provenance

- **[Horrible-Dev/OXDK](https://github.com/Horrible-Dev/OXDK)** — current
  README and `docs/xbox360.md` describe Linux/macOS host builds, patched clang,
  XEX2 generation, ABI testing, D3D9 screen clear, and user-supplied Microsoft
  SDK files. `xbox360/xbox360.mk` documents the ABI flag and expected SDK paths.
  OXDK states that its own tools are public domain, with third-party licenses
  retained. It is build infrastructure, not a game backend, and is not vendored
  or copied into this repository.
- **[chrisGrando/MinecraftLCE-7thGen](https://github.com/chrisGrando/MinecraftLCE-7thGen)**
  — its README explicitly describes the project as the original, almost
  untouched **leaked** source and lists VS2010, DirectX 9c and console SDKs.
  The source tree was intentionally not inspected or reused. No license is
  declared by GitHub for the repository. It is not an acceptable code source;
  its README supports only the limited build-requirement observation above.
- **[LCERD/Minecraft-Xbox-360-Decompilation](https://github.com/LCERD/Minecraft-Xbox-360-Decompilation)**
  — README describes a rewrite/decompilation attempt and names XDK 2.0.21119.
  GitHub reports no declared license. Its implementation was not inspected or
  reused. The version mention is an unverified compatibility clue, not proof
  that the SDK works with OXDK or LCEReborn.
- **[Lyall-A/MinecraftConsoles](https://github.com/Lyall-A/MinecraftConsoles)**
  — README says it contains patches/scripts and expects the original source to
  be supplied separately; GitHub reports no declared license. No patch content
  or game code was reused. Its README gives no independently verified API or
  build result for this port.

No external game/platform code is reused in this branch. All platform behavior
must be newly implemented against LCEReborn's existing interfaces unless a
future component has explicit reuse rights, compatible ABI and documented
provenance.

## Practical Xbox 360 design implications

The OXDK D3D9 sample is an appropriate first graphics milestone, not a complete
renderer. LCEReborn's renderer contract covers multiple vertex layouts,
texture stages, shader-state variants, render targets, split-screen viewports,
command buffers and resource allocation. D3D9 API names do not imply that PC
GLSL, desktop HLSL binaries, or GX2 binaries can be used on Xenon. Establish
the XDK shader compiler/format and validate one clear, then one textured
triangle and the game's vertex layouts before porting scene rendering.

The Live architecture already separates the back-end service logic from some
platform work. Wii U sign-in uses `/v1/device/start`, `/v1/device/token`,
`/v1/me`, `/v1/presence`, and shared `/v1` API requests; join listings and
direct/relay tickets feed existing game TCP links. The Windows/Linux launcher
holds desktop account sessions and gives the client a scoped local-file bridge.
These are different platform integrations to the same ecosystem, not a
platform-independent authentication library that can simply be linked on
Xbox. Reuse the existing API behavior and the `NetLink` game framing, but
implement secure credential/session storage and HTTP/TLS transport natively.
The Wii U relay TLS seed logic depends on its existing token/ticket and
BearSSL setup; it must not be copied blindly or treated as an Xbox-ready
crypto design.

No XEX has been built or run, no graphics/audio/input/storage subsystem has
been exercised on Xbox hardware, and no Live session or multiplayer session
has been tested from an Xbox build. Cross-play is therefore unverified.
