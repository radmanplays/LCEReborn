# Xbox 360 renderer reuse audit

Date: 2027-01-01

## Conclusion

The older Xbox path contains a genuinely useful terrain vertex compression
algorithm, but it is not a drop-in renderer for LCEReborn. The old 8-byte
vertex encoding relies on a matching Xbox vertex shader and render backend.
The older tree contains the public-facing `4J_Render.h` declarations and a
prebuilt `4J_Render.lib`, but no implementation source or standalone Xenos
shader source for that backend. The proprietary binary and associated
middleware are excluded from this clean-room port.

The newer engine already has a compact terrain vertex path. It emits a
16-byte record per vertex and passes it to `C4JRender::DrawVertices` as
`eVertexType_Terrain`. This is the safest integration point for a new
Xbox renderer: preserve the current engine's data contract and implement a
native Xenon backend that consumes it.

## Current LCEReborn data path

Files:

- `source/game/core/BufferBuilder.cpp`
- `source/game/core/BufferBuilder.hpp`
- `source/game/client/render/Tesselator.cpp`
- `source/game/client/render/C4JRender.hpp`
- `source/platform/wiiu/Renderer.cpp`

The current `Tesselator` forwards to `BufferBuilder`. When compact vertices
are enabled, `BufferBuilder::vertexNoBounds` writes eight 16-bit values
(16 bytes total) for each vertex:

| Slot | Meaning |
| --- | --- |
| 0-2 | XYZ positions quantized at 1/1024 units |
| 3 | RGB565 color with an alpha-present bit |
| 4-5 | UV coordinates quantized at 1/8192 units |
| 6 | Packed light values, with optional ambient-occlusion bits |
| 7 | Base-X offset metadata |

Quad-level bucket and element information is kept in side arrays and passed
as the `layers` argument. `BufferBuilder::finaliseShaders` selects
`eVertexType_Terrain`, and `BufferBuilder::end` forwards the packed data
through `C4JRender::DrawVertices`.

The Wii U backend confirms the intended current-engine contract: its terrain
vertex stride is 16 bytes, and it selects a dedicated terrain fetch shader
and vertex shader. Those GX2 objects and shader binaries cannot be reused on
Xbox 360, but the CPU-side vertex layout is a useful contract reference.

## Older Xbox format

The older `Minecraft.Client/Tesselator.cpp` has a separate Xbox compact
path. Its quad packer writes 32 bytes for four vertices (8 bytes per vertex).
It stores a shared position origin, per-vertex position deltas, compact color,
and shared UV bounds. Quads with non-axis-aligned UVs append another 32 bytes
of explicit UV data.

The old `4J_Render.h` declares the corresponding compact vertex type and
draw API. The implementation is not supplied as source in the old tree:
Xbox renderer implementation is linked as `4J_Render.lib`. The old compact
format therefore cannot be adopted safely without also recreating its shader
decoder, texture conventions, draw-state behavior, and command-buffer path.

## Reuse decision

1. Reuse the *current* `BufferBuilder` compact stream as the initial Xbox
   terrain input. Do not route the stream through the old 8-byte packer.
2. Implement a new `source/platform/xbox360/Renderer.hpp` and
   `Renderer.cpp` against the current `C4JRender` abstract contract.
3. Match the current terrain format with new Xenon-compatible vertex shader
   microcode and a D3D9/Xenos vertex declaration. The renderer must also
   support the standard 32-byte vertex record before the game can render
   non-terrain content.
4. Add explicit draw tests for stride, vertex count, primitive conversion,
   sideband layer data, and buffer bounds. Keep CPU-side tests separate from
   native shader validation.
5. Add texture creation/upload, sampler state, depth/blend/cull state,
   matrices/viewports, command buffers, and resource lifecycle in staged
   increments.
6. Only consider a new 8-byte Xbox terrain encoding after a matching shader
   decoder is implemented and benchmarked on the target hardware. Compression
   alone does not prove a performance improvement.

## Exclusions

This port does not import `4J_Render.lib`, old 4J headers, old shader binaries,
XUI, Sentient, XACT/XAudio, QNet, or copied comment blocks. The old source is
used to understand behavior and data representation, not as a source of
third-party renderer assets.

## Verification boundary

At the current branch state, the Xbox graphics service creates a D3D9 device,
clears a frame, presents, and shuts down. It is not connected to
`C4JRender` and does not draw game geometry. The portable platform tests and
OXDK module/smoke XEX builds do not validate the game renderer. No full game
XEX, emulator run, or console rendering test has been completed.
