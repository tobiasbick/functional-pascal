# Build sources

Use the [bootstrap guide](bootstrap.md) for build and verification commands.
See the [native compiler guide](native-compiler.md) for the target and runtime requirements.

## Build configuration

- [CMakeLists.txt](../../../CMakeLists.txt) Checks the C toolchain, builds the bootstrap chain, and registers the C tests.
- [cmake/native-target.cmake](../../../cmake/native-target.cmake) Selects the supported native target for the build and verification.
- [src/bootstrap/CMakeLists.txt](../../../src/bootstrap/CMakeLists.txt) Builds the C bootstrap compiler into the parent build’s runtime directory.
- [cmake/verify.cmake](../../../cmake/verify.cmake) Configures and builds the bootstrap chain and runs the C tests in full mode.

## Third-party builds

- [cmake/cui.cmake](../../../cmake/cui.cmake) Builds the vendored CUI source as a shared library with the Win32 or X11 backend.
  The [inspection adapter](../../../src/bootstrap/gui/inspection.c) includes the unchanged amalgamation and exports the test snapshot reader.

## Compiler and SDK publication

- [cmake/bootstrap.cmake](../../../cmake/bootstrap.cmake) Publishes the compiler, standard units, runtime, SDK guides, CUI shared library, and licenses.
- [cmake/package.cmake](../../../cmake/package.cmake) Creates the [release archive](distribution.md#release-archives) from the list of published files.

### SDK guides

After SDK publication, the `fpas` target uses the published compiler to build the [generator](../../../tools/sdk-docs/generate.fpas).
The generator renders up to four source pages concurrently with [Tasks.MapBounded](../std/execution/tasks.md#bounded-batches).
It writes the guides after all pages finish and keeps the chapter order from `LanguagePages`.
The generator combines the [agent reference](../agents/README.md) into `language.md`.
It reads the other [offline guides](api-lookup.md#sdk-guides) from the `FPAS_GUIDES` list in
[CMakeLists.txt](../../../CMakeLists.txt). Each entry maps a topic to one page under `docs/pascal/`.
It writes Markdown guides in the build tree. Publication copies them to `bin/docs/`.
Add a chapter of the agent reference to the generator's ordered `LanguagePages` list.
For a standalone guide, add its mapping and the corresponding [topic summary](../../../src/fpas/compiler/compiler/cli/docs/guides.fpas).

To omit a checkout-only block, put `<!-- repository-only -->` and
`<!-- /repository-only -->` on their own lines around it. To omit one line,
include `<!-- repository-only -->` in it. Keep relative links in the sources.
The generator resolves links to bundled topics or SDK commands. Other
relative links appear as plain labels in the generated text.
For each task in the agent reference, map at least one link to a guide heading or a `fpas doc` command.
The [offline guide tests](../../../tests/native/toolchain/offlineguides.fpas) check these destinations in a relocated SDK.

The [generator project](../../../tools/sdk-docs/generate.fpasproj) uses the SDK standard library.
