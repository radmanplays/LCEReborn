# Architecture

The game is one codebase with platform-specific implementations. Wii U uses Cafe OS and GX2; PC uses SDL 3 and OpenGL. Some shared interfaces select concrete platform classes at compile time, and some game code checks the selected platform where behaviour differs.

An experimental Xbox 360 port is being investigated on `feature/xbox360-oxdk-port`. It currently contains research, a standalone OXDK smoke target and host-tested service contracts only; it is not a playable game backend. See [the Xbox 360 audit](xbox360/IMPLEMENTATION_AUDIT.md), [architecture report](xbox360/ARCHITECTURE.md) and [progress](xbox360/PROGRESS.md).

## Layout

| Folder | What's in it |
| --- | --- |
| `source/game/` | The game: world, blocks, entities, items, networking, UI, rendering and audio |
| `source/platform/wiiu/` | The Wii U platform layer |
| `source/platform/pc/` | The PC platform layer: SDL 3, OpenGL 3.3, input, sound, logging |
| `source/platform/xbox360/` | Experimental Xbox 360 smoke target and service contracts |
| `source/net/` | Multiplayer shared by every platform (TCP and UDP on port 25570) |
| `source/vendor/` | Library internals the game links against, like Miles, Bink audio and dlmalloc |
| `source/nn/` | Small Nintendo SDK libraries, plus the `ffl` Mii submodule |
| `source/cafe/` | Cafe SDK pieces: GX2 declarations, maths and runtime support |

Inside `source/game/`, things are grouped how you'd expect: `world/`, `entity/`, `item/`, `network/`, `server/`, `command/`, `minigame/`, `ui/`, `client/render/` and so on.

## Includes

Every include is relative to `source/`, like `#include "game/world/block/Block.hpp"`. Game code includes the shared headers in `source/platform/`, never `platform/wiiu/` or `platform/pc/` directly.

## Platform code

Code that differs per platform uses `#if LCE_PLATFORM_WIIU` / `#elif LCE_PLATFORM_PC`. Each build defines exactly one.

The rule: if a function ends up calling the OS, it belongs in the platform layer. Game code that calls the platform directly is a bug.

## The Mii submodule

`source/nn/ffl` points at the `wiiu-recon` branch of https://github.com/Jacobwasbeast/ffl, a fork of aboood40091's FFL decompilation brought up to version 1.5.6.
