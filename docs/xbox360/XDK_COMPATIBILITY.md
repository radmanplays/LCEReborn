# Xbox 360 XDK compatibility

No SDK is installed in the current worktree and no proprietary SDK was
downloaded or inspected. OXDK's current documentation states the required
XDK layout but does not publish a supported version list. OXDK's make rules
check for `lib/xbox/xboxkrnl.lib` and use both `include/xbox` and
`TechPreview/Jul12Compiler/include/xbox`; the layout check is not a
version-compatibility test.

Independent MoonX360 build notes show 21256.3 used with the Jul12 compiler and
a root containing `bin/win32`, `include/xbox`, `lib/xbox`, and
`TechPreview/Jul12Compiler`, under the applicable SDK licensing requirement.
This does not establish OXDK compatibility. Those public build notes are
external research only; no SDK files were fetched through this repository.

| SDK version | Evidence | OXDK compatibility | Notes |
| --- | --- | --- | --- |
| 2.0.21119 | The README for the LCERD Xbox 360 decompilation names this version and says that project copies `XDK/include`, `XDK/lib`, and `XDK/bin` into a `Compiler` folder. It does not establish the OXDK layout or show an OXDK build. | **Unknown; not tested** | The README is evidence only for that project's stated toolchain. OXDK needs its own expected headers/tools and ABI-translated library path; matching the `xboxkrnl.lib` marker alone would not prove compatibility. |
| 2.0.21256.3 | External MoonX360 build notes name this release and the Jul12 compiler layout. OXDK docs do not identify this release or claim compatibility with it. | **Unknown; not tested** | No installer or archive was downloaded or inspected here. No claim is made that any specific archive is lawful or matches OXDK's expected layout. |

**Conclusion:** neither version is marked compatible. The XDK version used by
`MinecraftLCE-7thGen` is not evidence that the SDK is compatible with OXDK;
that repository labels its source as leaked and describes a Visual
Studio/XDK workflow rather than OXDK. No SDK headers, libraries, executables or
local configuration are stored in this repository.

The old GitHub Actions workflow and installer extraction script were removed.
They fetched an external SDK archive and an unpinned extraction helper, and
their extraction offsets could not be verified. Use only a locally supplied,
already-extracted XDK. `scripts/prepare-xbox360-sdk.sh` now only validates the
root marker.

To establish compatibility with a legitimately supplied SDK, record its exact
version and run, in order:

1. `./oxdk doctor` and confirm compiler, `xenon-abi`, and XDK discovery.
2. OXDK `abitest` build and execution on an appropriate Xbox 360 development
   environment; check the exact SDK calls used by the test.
3. OXDK `d3dclear` build and hardware execution.
4. This repository's CMake smoke build, then XEX inspection and console boot.
5. Once storage/API samples exist, verify each required XDK subsystem
   separately; do not infer audio, controller, networking or save support from
   the smoke test.

Failures should be recorded by missing path, symbol/library, compiler
diagnostic or runtime stage. Do not copy SDK files into Git or redistribute
them to make a test reproducible.
