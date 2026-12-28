# OXDK notes

Research source: [Horrible-Dev/OXDK README](https://github.com/Horrible-Dev/OXDK),
[Xbox 360 guide](https://github.com/Horrible-Dev/OXDK/blob/main/docs/xbox360.md),
[Xbox 360 make configuration](https://github.com/Horrible-Dev/OXDK/blob/main/xbox360/xbox360.mk),
[LLVM ABI patch notes](https://github.com/Horrible-Dev/OXDK/blob/main/xbox360/llvm/README.md).
Checked 2026-12-28. OXDK identifies itself as public domain, except for
third-party components that retain their own licenses. It is not vendored here.
Microsoft SDK files are not part of OXDK and must be supplied locally under
appropriate license.

## Verified OXDK build model

OXDK currently documents Linux/macOS host builds, producing XEX2 for Xbox 360.
Its documented Xbox 360 setup is:

1. Use the Xenon-ABI-patched LLVM toolchain. The checked-in patches are
   documented against LLVM `llvmorg-22.1.8` (commit
   `ca7933e47d3a3451d81e72ac174dcb5aa28b59d`). `./oxdk build-llvm` builds
   clang/lld and the PowerPC and X86 backends; OXDK estimates about 20 GB.
2. Set `XDK_DIR` to a locally supplied/extracted Xbox 360 XDK root containing
   `lib/xbox/xboxkrnl.lib`. OXDK's make configuration also references
   `include/xbox` and `TechPreview/Jul12Compiler/include/xbox`.
3. Run `./oxdk doctor`, build the `xbox360/samples/abitest` sample, then build
   `xbox360/samples/title` or `d3dclear`.
4. Use OXDK's Make integration with `OXDK_DIR`, `OXDK_TARGET=xbox360`, source
   list, title name and XDK libraries. Set `XENON_ABI=1`; the `xbox360.mk`
   file rejects a compiler that does not recognize the `xenon-abi` feature.

The toolchain is not a normal clang PowerPC build. The compiler emits PowerPC
ELF, `coff2elf` translates XDK COFF libraries, `oxdklink` resolves XDK/kernel
imports, and `cxex` wraps the final image as a XEX2. OXDK documents
`default.xex` as its output. It includes `abitest` and a D3D9 screen-clear
sample. The latter is evidence that its sample path targets the real Xbox 360
D3D9 interface; it is not evidence that this game renderer or all D3D9
features are supported.

## Language, ABI and runtime constraints

| Area | Evidence in current OXDK docs/source | Consequence for LCEReborn |
| --- | --- | --- |
| Compiler | Xenon patches target LLVM 22.1.8; `XENON_ABI=1` is required for XDK calling conventions | Do not use host clang or unpatched PowerPC clang; pass the ABI flag and run OXDK's ABI sample/checks |
| C++ | OXDK documents a libc++ option; header-only containers/strings/algorithms are usable. Compiled iostream/locale/streambuf need an additional libc++ build | Existing C++14/17 source may need port-specific standard-library fixes; availability alone is not proof the complete codebase compiles |
| Exceptions | OXDK says exceptions are unavailable; titles use `-fno-exceptions` | Existing code must remain exception-free and any dependency must be audited |
| Threads | OXDK disables `std::thread`/`std::mutex` in its libc++ configuration; it advises using XDK `CreateThread` | Port `C4JThread`, event, mutex and atomic operations to supported XDK primitives; do not link PC thread sources |
| ABI details | Xenon is a nonstandard calling convention. OXDK documents residual unsupported large aggregate arguments/results, vector registers, and bitfield layout differences | Audit calls crossing into XDK APIs, callback signatures, shared structures and bitfields; use ABI checks and per-unit Microsoft bitfield flags where required |
| Graphics | D3D9 sample exists; OXDK's sample links `d3d9` and calls the XDK D3D interfaces | A full GPU backend, shader pipeline and resource upload path are still required |
| Linking/XEX | XDK libraries are translated/linked and imports are resolved by OXDK tools; XEX title ID defaults to zero | Use XEX2 output and set a real title ID before relying on XContent/profile saves; smoke test intentionally has no persistent save support |
| Other APIs | OXDK docs reviewed do not establish complete audio, XInput, XContent, socket, TLS or filesystem coverage | Treat each API as unverified until header/library inspection and sample execution on the selected SDK pass |

OXDK's `doctor` is a discovery diagnostic, not a compatibility or console
execution test. A successful link is also not sufficient proof of ABI or
hardware compatibility.

## This repository's harness

`cmake/xbox360/CMakeLists.txt` is a standalone CMake wrapper around OXDK's
documented Make-based build. It asks for OXDK and XDK paths, checks the
`xboxkrnl.lib` marker, and passes `OXDK_TARGET=xbox360` and `XENON_ABI=1` to
the smoke-test Makefile. It does not affect top-level PC/Wii U builds or build
the game. See [BUILDING.md](BUILDING.md).
