# Build sources

Use the [bootstrap guide](bootstrap.md) for build and verification commands.
See the [native compiler guide](../compiler/native-compiler.md) for the target and runtime requirements.

## Build configuration

- [CMakeLists.txt](../../../../CMakeLists.txt) Checks the C toolchain, builds the bootstrap chain, and registers the C tests.
- [cmake/embed-binary.cmake](../../../../cmake/embed-binary.cmake) packs runtime objects and their import map into an 8-byte-aligned C array initializer.
- [cmake/native.cmake](../../../../cmake/native.cmake) generates the bootstrap runtime C source and selects target codegen and object-writer sources.
- [cmake/native-msvc.cmake](../../../../cmake/native-msvc.cmake) extracts the MSVC x64 CRT support objects from `libcmt.lib` for generated native code.
- [cmake/native-target.cmake](../../../../cmake/native-target.cmake) selects the supported native target (`linux-x86_64` or `windows-x86_64`).
- [cmake/runtime-contracts.cmake](../../../../cmake/runtime-contracts.cmake) generates `runtime_contracts.inc` from `runtimecontracts.fpas` for the bootstrap compiler.
- [src/bootstrap/CMakeLists.txt](../../../../src/bootstrap/CMakeLists.txt) Builds the C bootstrap compiler into the parent build’s runtime directory.

## Build driver

- The [SDK commands](sdk-driver.md) build and test the working SDK.
  The [PowerShell](../../../../build.ps1) and [shell](../../../../build.sh) wrappers select the saved host.
- The [native driver](../../../../cmake/build.cmake) runs the full bootstrap or the release build.
  Use the [Windows](../../../../bootstrap.ps1) or [Linux](../../../../bootstrap.sh) bootstrap script to create the host.
- [State](../../../../cmake/build/state.cmake) checks file contents and records completed steps.
- [Inputs](../../../../cmake/build/inputs.cmake) identifies compiler, runtime, library and guide changes. [Imports](../../../../cmake/build/imports.cmake) finds the standard units each producer reads.
  The driver reads the [public and internal built-in names](../../../../src/fpas/compiler/compiler/source/units/builtins.fpas), including the [atomics unit name](../../../../src/fpas/compiler/compiler/source/units/atomics.fpas).
  It follows source imports recursively. If it cannot resolve an import, it tracks the entire standard library.
- [Host](../../../../cmake/build/host.cmake) builds the native prerequisites and selects the compiler and runtime for this invocation.
- [SDK assembly](../../../../cmake/build/publish.cmake) stages sources, notices, binaries and guides. [Standard library](../../../../cmake/build/standard.cmake) checks the archive.
- [Installation](../../../../cmake/build/install.cmake) replaces changed files and restores the previous SDK after an interrupted update.
- [Test selection](sdk-driver.md#test-selection) compares inputs with the last successful run.
- [Release verification](../../../../cmake/build/release.cmake) checks the self-builds and the package.
- [Driver tests](../../../../tests/native/toolchain/builddriver.fpas) check import tracking, argument handling, host validation, SDK repair, recovery of the running executable and cleanup.

## Third-party builds

- [cmake/cui.cmake](../../../../cmake/cui.cmake) builds the [core-only CUI shared library](cui-build.md).
  [cmake/cui-core.cmake](../../../../cmake/cui-core.cmake) generates `cui_core.c` without `cui_render_gl.c` at build time.
  The [library source](../../../../src/bootstrap/gui/library.c) includes `cui_core.c` and
  [layout inspection](../../../../src/bootstrap/gui/inspection.c).

## Compiler and SDK publication

- [cmake/bootstrap.cmake](../../../../cmake/bootstrap.cmake) publishes the SDK for direct CMake builds and runs the distribution mismatch checks.
- [cmake/package.cmake](../../../../cmake/package.cmake) Creates the [release archive](distribution.md#release-archives) from the list of published files.

### SDK guides

Before publication, the driver uses the staged compiler to build the [generator](../../../../tools/sdk-docs/generate.fpas).
The generator renders up to four source pages concurrently with [Tasks.MapBounded](../../std/execution/tasks.md#bounded-batches).
It writes the guides after all pages finish and keeps the chapter order from `LanguagePages`.
The generator combines the [agent reference](../../agents/README.md) into `language.md`.
It reads the other [offline guides](../cli/api-lookup.md#sdk-guides) from the `FPAS_GUIDES` list in
[CMakeLists.txt](../../../../CMakeLists.txt). Each entry maps a topic to one page under `docs/pascal/`.
It writes Markdown guides in the build tree. Publication copies them to `bin/docs/`.
Add a chapter of the agent reference to the generator's ordered `LanguagePages` list.
For a standalone guide, add its mapping and the corresponding [topic summary](../../../../src/fpas/compiler/compiler/cli/docs/guides.fpas).

To omit a checkout-only block, put `<!-- repository-only -->` and
`<!-- /repository-only -->` on their own lines around it. To omit one line,
include `<!-- repository-only -->` in it. Keep relative links in the sources.
In the agent reference, link an API name in backticks to its handbook page under `../std/`.
For example, the generator renders [`Std.Math`](../../std/math.md) as `fpas doc Std.Math`.
Each task needs a guide heading or a `fpas doc` command. Other relative links keep only the label.
The [offline guide tests](../../../../tests/native/toolchain/offlineguides.fpas) check these destinations in a relocated SDK.

The [generator project](../../../../tools/sdk-docs/generate.fpasproj) uses the SDK standard library.
