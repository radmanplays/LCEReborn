# Xbox 360 XDK compatibility

No SDK is installed in the current worktree and no proprietary SDK was
downloaded or inspected. OXDK's current documentation states the required
XDK layout but does not publish a supported version list. OXDK's make rules
check for `lib/xbox/xboxkrnl.lib` and use both `include/xbox` and
`TechPreview/Jul12Compiler/include/xbox`; the layout check is not a
version-compatibility test.

Independent [MoonX360 build notes](https://github.com/fransley2/MoonX360/blob/main/docs/BUILD.md)
show 21256.3 used with the Jul12 compiler and a root containing `bin/win32`,
`include/xbox`, `lib/xbox`, and `TechPreview/Jul12Compiler`, under the
Microsoft licensing requirement stated there. This does not establish OXDK
compatibility.

| SDK version | Evidence | OXDK compatibility | Notes |
| --- | --- | --- | --- |
| 2.0.21119 | The README for `LCERD/Minecraft-Xbox-360-Decompilation` names this version and says that project copies `XDK/include`, `XDK/lib`, and `XDK/bin` into a `Compiler` folder. It does not establish the OXDK layout or show an OXDK build. | **Unknown; not tested** | The README is evidence only for that project's stated toolchain. OXDK needs its own expected headers/tools and ABI-translated library path; matching the `xboxkrnl.lib` marker alone would not prove compatibility. |
| 2.0.21256.3 | Candidate archive URL supplied in the task: [Internet Archive item](https://archive.org/download/xbox-360-sdk-21256.3_202204/XBOX360%20SDK%2021256.3.zip). Independent [MoonX360 build notes](https://github.com/fransley2/MoonX360/blob/main/docs/BUILD.md) state its use with Jul12 compiler and require authorized SDK access. OXDK docs do not identify this release or claim compatibility with it. | **Unknown; not tested** | The Archive.org candidate was not downloaded because archive.org DNS is unavailable here. No claim is made that this archive is lawful for any particular user or matches OXDK's expected layout. |

**Conclusion:** neither version is marked compatible. The XDK version in
`MinecraftLCE-7thGen` is not evidence that the SDK is compatible with OXDK;
the repository README labels its source as leaked, and its build instructions
describe a Visual Studio/XDK workflow rather than OXDK. Likewise, the
2.0.21256.3 candidate remains unverified. No SDK headers, libraries,
executables, or local configuration are stored in this repository.

To establish compatibility with a legitimately supplied SDK, record its exact
version and run, in order:

1. `./oxdk doctor` and confirm compiler, `xenon-abi`, and XDK discovery.
2. OXDK `abitest` build and execution on an appropriate Xbox 360 development
   environment; check the exact SDK calls used by the test.
3. OXDK `d3dclear` build and hardware execution.
4. This repository's CMake smoke build, then XEX inspection and console boot.
5. Once storage/API samples exist, verify each required XDK subsystem
   separately; do not infer audio, controller, networking, or save support
   from the smoke test.

Failures should be recorded by missing path, symbol/library, compiler
diagnostic, or runtime stage. Do not copy SDK files into Git or redistribute
them to make a test reproducible.
