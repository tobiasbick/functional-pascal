# Build sources

Use the [bootstrap guide](bootstrap.md) for build and verification commands.
See the [native compiler guide](../compiler/native-compiler.md) for the target and runtime requirements.

## Build configuration

The [Windows](../../../../bootstrap.ps1) and [Linux](../../../../bootstrap.sh) scripts compile the [C11 snapshot](snapshot.md).
The [support header](../../../../src/snapshot/support/words.h) checks the processor, pointer size, integer widths and host runtime.
The [SDK paths](../../../../src/fpas/compiler/compiler/cli/commands/sdk/layout.fpas) separate the native files for each platform.

## Build driver

- The [MSVC launcher](../../../../tools/bootstrap/msvc.ps1) selects an x64 developer prompt or locates the installed C++ build tools.
- The [native builder](../../../../src/fpas/compiler/compiler/cli/commands/sdk/native.fpas) compiles the CUI library, the C test executable and the foreign test libraries.
- The [bootstrap command](sdk-driver.md#bootstrap) builds the native compiler and records its inputs.
- The [SDK commands](sdk-driver.md) update and test the working SDK.
  The [PowerShell](../../../../build.ps1) and [shell](../../../../build.sh) wrappers select the saved host.
- The [driver tests](../../../../tests/native/toolchain/builddriver.fpas) check argument handling, host validation, SDK repair, recovery of the running executable and cleanup.

## Third-party builds

The [CUI build](cui-build.md) generates `cui_core.c` from the vendored source.
The [library source](../../../../src/cui/library.c) includes this file and the [inspection helpers](../../../../src/cui/inspection.c).

## Compiler and SDK publication

The [installer](sdk-driver.md#development-build) updates the SDK.
The [distribution command](distribution.md#verification) checks both self-builds and packages the published files.

### SDK guides

Before publication, the driver uses the staged compiler to build the [generator](../../../../tools/sdk-docs/generate.fpas).
The generator renders up to four source pages concurrently with [Tasks.MapBounded](../../std/execution/tasks.md#bounded-batches).
It writes the guides after all pages finish and keeps the chapter order from `LanguagePages`.
The generator combines the [agent reference](../../agents/README.md) into `language.md`.
It reads the other [offline guides](../cli/api-lookup.md#sdk-guides) from the `Guides` list in the
[bootstrap command](../../../../src/fpas/compiler/compiler/cli/commands/sdk/bootstrap.fpas). Each entry maps a topic to one page under `docs/pascal/`.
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
