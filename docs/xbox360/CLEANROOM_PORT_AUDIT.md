# Xbox 360 clean-room reuse and dependency audit

Date: 2027-01-01

## Scope of this change

No source files or comment blocks were copied from the older private LCE repository. The older implementation was inspected as a behavioral reference, but its controller bit layout is not identical to the newer LCEReborn layout.

The newer engine defines the right-stick action bits in `source/game/core/GameSettings.hpp` as:

| Physical direction | Digital action bit |
| --- | ---: |
| Right stick right | 16 |
| Right stick left | 17 |
| Right stick down | 18 |
| Right stick up | 19 |

The older repository uses a different ordering for those four values. Copying the older constants literally would break the newer engine's `GameSettings` bindings. The Xbox 360 adapter therefore retains the newer engine's bit contract, and the host regression suite now tests all four directions through the fake controller service.

## Legacy components deliberately not transplanted

The older Xbox project contains platform code coupled to components that are not part of this clean-room backend and are not being copied or redistributed here:

- The `4JLibs` headers and compiled `.lib` files.
- The old Xbox audio path that depends on XACT/XAudio interfaces.
- The old multiplayer wrapper that depends on QNet interfaces.
- The old XUI application and scene integration.
- The Sentient middleware headers and libraries.
- Kinect speech data and associated platform-specific material.
- Existing game binaries, package files, and other prebuilt assets.

This is an integration boundary, not a judgment about who authored the surrounding application logic. Those components need independently implemented replacements against the current LCEReborn interfaces before they can be used by this port.

## OXDK and the Microsoft XDK dependency

The current OXDK build is not an XDK-free toolchain. OXDK supplies compiler/build integration but requires a separately supplied Xbox 360 XDK. This repository's Xbox 360 CMake configuration checks for an XDK containing `lib/xbox/xboxkrnl.lib`, and the platform module Makefile links XDK libraries such as `xapilib` and `d3d9`.

The XDK is not committed by this change and must not be added to this repository or its CI artifacts. However, the current OXDK target still depends on a locally supplied XDK. Therefore this branch cannot honestly be described as entirely free of Microsoft XDK components. Removing that dependency would require a different Xbox 360 SDK/runtime architecture, not merely editing the OXDK Makefile.

## Verification boundary

The host regression tests use the existing fake XInput and graphics headers. They do not require the Microsoft SDK. The OXDK native build is a separate check and still requires the externally supplied SDK. Neither test path constitutes an emulator or console runtime test.
