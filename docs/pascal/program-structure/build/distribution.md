# FPAS distribution

Build a Release distribution on x86-64 Windows or Linux. Use the
[bootstrap prerequisites](bootstrap.md) for the target. For WSL, build in a
checkout on the Linux file system.

| Target | Command | Release archive |
| --- | --- | --- |
| Windows x64 | `.\dist.ps1` | `build/fpas-win-x64.zip` |
| Linux x64 | `sh ./dist.sh` | `build/fpas-linux-x64.tar.gz` |

The scripts publish the SDK to `bin/`. They reuse the Release build under
`.bootstrap/dist/` on later runs. Set `CMAKE_BUILD_PARALLEL_LEVEL` to control
build parallelism.

Distribution builds are intentionally slow.
They bootstrap through the unoptimized C11 Stage 1 compiler without a build cache,
then rebuild the runtime and Release compiler a second time with the cache disabled for byte-for-byte verification.
For routine local compiler changes, run `.\verify.cmd dev` (`sh ./verify dev`) or `.\verify.cmd quick` (`sh ./verify quick`) instead; see [Compiler bootstrap](bootstrap.md#verify-a-change).

## Release archives

Distribute the archive for your target. The [packaging step](../../../../cmake/package.cmake)
includes only files published by this build. A working `bin/` directory can contain local caches and extra files.
Linux packaging uses GNU tar with numeric owner and group IDs set to zero.
The [archive test](../../../../tests/bootstrap/package.cmake) checks that local files and caches stay out of the archive.

The archive contains the following paths at its root. In a source build, these paths start in `bin/`.

| Path | Contents |
| --- | --- |
| `fpas.exe` or `fpas` | Native compiler |
| `std/` | Standard units and SDK manifests |
| `runtime/` | Target runtime archive and its sources with entry `runtime.fpas` |
| `docs/` | Offline language, project, testing and UI guides for [`fpas doc`](../cli/api-lookup.md#sdk-guides) |
| `cui.dll` or `libcui.so` | CUI shared library |
| `LICENSE.md` and `LICENSE/` | FPAS license and third-party notices |

Extract the archive into an empty directory. Add that directory to `PATH`.
Keep the SDK files together when you move them. Preserve the compiler's execute permission on Linux.
Run `fpas env` to check the target and paths. See the [native runtime requirements](../compiler/native-compiler.md).

On Linux, [desktop programs](../../std/ui/gui/first-app.md) with the default backend need `libX11.so.6` and an X11 display.
For other window systems and renderers, see [CUI build options](cui-build.md).
Programs that use the [Linux TLS provider](../runtime/native-tls.md#linux) need `libssl.so.3` and `libcrypto.so.3`.
The archive includes CUI. Install these system libraries separately for the features you use.

## Verification

Every distribution run checks the compiler and runtime before publishing files to `bin/`.
The regular [development build](bootstrap.md) skips the self-build comparisons.

1. Copy the native compiler and runtime sources into a fresh `self-host/` directory in the Release build tree.
2. Run `fpas runtime build --force` there. Compare the archive byte for byte with the Stage 1 archive.
3. Use that compiler and the new archive to build `src/fpas/compiler/fpas.fpasproj` with the build cache disabled.
4. Compare the executable byte for byte with the Stage 1 output. Publish the rebuilt executable and archive only if both comparisons pass.
5. Use the published compiler to build the [guide generator](build-source.md#sdk-guides). Run it to generate the guides for `bin/docs/`.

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
Run `ctest --test-dir .bootstrap -C Release -R distribution --output-on-failure` after building the development compiler.

## Build sources

- [Windows wrapper](../../../../dist.ps1)
- [Linux wrapper](../../../../dist.sh)
- [Release build driver](../../../../cmake/dist.cmake)
