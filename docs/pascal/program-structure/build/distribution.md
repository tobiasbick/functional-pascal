# FPAS distribution

Build a Release distribution on x86-64 Windows or Linux. Use the
[bootstrap prerequisites](bootstrap.md) for the target. For WSL, build in a
checkout on the Linux file system. Run the [bootstrap script](bootstrap.md#verify-a-change) first.
With `bin/` on your `PATH`, run `fpas sdk dist` from the checkout root. The wrappers below use the saved host.

| Target | Command | Release archive |
| --- | --- | --- |
| Windows x64 | `.\build.ps1 dist` | `build/fpas-win-x64.zip` |
| Linux x64 | `./build.sh dist` | `build/fpas-linux-x64.tar.gz` |

The driver publishes the verified SDK to `bin/`. It shares the native build tree with
[local builds](bootstrap.md#verify-a-change). Set `CMAKE_BUILD_PARALLEL_LEVEL` to control native build parallelism.
Use [`fpas sdk build`](sdk-driver.md) during development.

## Release archives

Distribute the archive for your target. The [packaging step](../../../../cmake/package.cmake)
includes only files published by this build. A working `bin/` directory can contain local caches and extra files.
Linux packaging uses GNU tar with numeric owner and group IDs set to zero.
The [archive test](../../../../tests/bootstrap/package.cmake) checks that local files and caches stay out of the archive.

The archive contains the following paths at its root. In a source build, these paths start in `bin/`.

| Path | Contents |
| --- | --- |
| `fpas.exe` or `fpas` | Native compiler |
| `fpas.exe.units` or `fpas.units` | Unit cache identity for this executable |
| `std/` | Standard units and SDK manifests |
| `runtime/` | Target runtime archive and its sources with entry `runtime.fpas` |
| `docs/` | Offline language, project, testing and UI guides for [`fpas doc`](../cli/api-lookup.md#sdk-guides) |
| `web/` | [Browser host](../compiler/web.md), HTML page and CUI software renderer for wasm32 |
| `cui.dll` or `libcui.so` | CUI shared library |
| `LICENSE.md` and `LICENSE/` | FPAS license and third-party notices |

Extract the archive into an empty directory. Add that directory to `PATH`.
Keep the SDK files together when you move them. Preserve the compiler's execute permission on Linux.
Run `fpas env` to check the target and paths. See the [native runtime requirements](../compiler/native-compiler.md).

On Linux, one SDK serves both Wayland and X11.
[Desktop programs](../../std/ui/gui/first-app.md) select Wayland or X11 at runtime through [`Std.Ui.Window`](../../std/ui/window.md).
The bundled CUI library includes only the core and software rasterizer; see [CUI build](cui-build.md).
Programs that use the [Linux TLS provider](../runtime/native-tls.md#linux) need `libssl.so.3` and `libcrypto.so.3`.
The archive includes CUI. Install these system libraries separately for the features you use.

## Verification

The driver checks the digests of the source inputs, build rules, toolchain configuration and verified outputs.
It reuses the result of a successful comparison only if the inputs and both copies of each output still match.
A forced bootstrap invalidates that result. A change to a guide can update the package independently.
If the package and its inputs still match, `dist` leaves the archive unchanged.

1. Check the saved Release host. If it is incompatible, run the bootstrap script again.
   Build changed compiler sources with Release optimization and the build cache disabled.
2. Copy the candidate and runtime sources into a fresh `self-host/` directory.
3. Run `fpas runtime build --force` there and compare the archive byte for byte with the candidate's archive.
4. Use this archive and the candidate compiler to build `src/fpas/compiler/fpas.fpasproj` in Release mode with the build cache disabled. Compare both executables byte for byte.
5. Package the staged SDK with its matching standard library and [offline guides](build-source.md#sdk-guides). Publish the SDK.

On hosts with multiple processors, the driver can build the standard library during step 4.
Each compiler uses its own directory. A failure in either process stops publication.
Set `CMAKE_BUILD_PARALLEL_LEVEL=1` to run the two steps in sequence.

The build uses the repository standard library and ignores `FPAS_RUNTIME_ROOT`.
If a rebuild or comparison fails, the installed SDK stays unchanged.
The mismatch message identifies the artifact and both files for inspection.
These comparisons cover the compiler and runtime archive. CMake builds the CUI shared library separately.

For a manual byte comparison, run both builds from the same repository root.
Pass `src/fpas/compiler/fpas.fpasproj` as a relative path, as both compiler builds do.
This keeps the local checkout path out of stack traces in the published compiler.
The [executable footer](../compiler/native-backend.md#executable-output) includes an owner ID derived from the absolute project path.
Different checkout paths change that ID, the checksum and the fingerprint from `fpas --version`.

The [distribution tests](../../../../tests/bootstrap/distribution.cmake) check that each mismatch stops publication and preserves the installed files.
Run `ctest --test-dir .bootstrap/build/linux -C Release -R distribution --output-on-failure` after building on Linux.
Use `.bootstrap/build/windows` on Windows.

## Build sources

- [Windows wrapper](../../../../build.ps1)
- [Linux wrapper](../../../../build.sh)
- [Release build driver](../../../../cmake/build/release.cmake)
