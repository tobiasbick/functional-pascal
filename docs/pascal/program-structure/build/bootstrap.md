# Compiler bootstrap

Build FPAS on x86-64 Linux or WSL with glibc, or on x86-64 Windows with MSVC.
On WSL, check out the repository anywhere on the distribution's Linux filesystem and use Linux tools.
Configure CMake in the ignored `.bootstrap/` directory.
CUI builds without window-system headers or GPU development libraries.
Desktop applications select Wayland or X11 at runtime through [`Std.Ui.Window`](../../std/ui/window.md).
See [CUI build](cui-build.md) for the core-only library configuration.
The Linux bootstrap runtime requires OpenSSL 3 shared libraries.
The Linux TLS integration tests also require the OpenSSL command-line tool.
On Windows, the [TLS provider](../runtime/native-tls.md#windows) uses the system libraries.
See [native targets](../projects/native-targets.md) for the target configuration and
porting steps.

## Verify a change

Use CMake 3.20 or later and a C11 toolchain. Run the wrapper for the current host.
Use `--help` to list the commands. Both wrappers accept the same arguments and return a nonzero status on failure.

| Task | Windows PowerShell | Linux or WSL |
| --- | --- | --- |
| Update the local SDK | `.\build.ps1` | `./build.sh` |
| Check and test affected code | `.\build.ps1 test` | `./build.sh test` |
| Check the workspace and run all tests | `.\build.ps1 test --all` | `./build.sh test --all` |
| Verify and package a [release](distribution.md) | `.\build.ps1 dist` | `./build.sh dist` |
| Rebuild the compiler from C | `.\build.ps1 bootstrap` | `./build.sh bootstrap` |
| Remove generated toolchain files | `.\build.ps1 clean` | `./build.sh clean` |

The [driver](build-source.md#build-driver) uses `.bootstrap/build/windows/` or `.bootstrap/build/linux/`.
It keeps a Release host and its runtime separate from the SDK in `bin/`.
The first build creates the host from source. Later builds use it to compile edited compiler sources with a persistent development cache.
The driver checks the resulting executable before publication. A compilation failure stops the build.
Use `bootstrap` to force the complete chain. The default command skips workspace checks, tests and packaging.

`test` compares the current inputs with the last successful test run. A build alone never marks an edit as tested.
The first run, an unknown change or a change to the input inventory requires the full suite.
The driver reports the selected work. It skips tests when no input changed.
Use `test --all` to run the full suite even when all inputs match.

The full suite builds the native fixtures. CTest checks metadata, division, runtime reachability,
[release packaging and mismatch handling](distribution.md#verification), and a bootstrap program.
FPAS then checks [fpas.workspace](../../../../fpas.workspace) and runs the workspace tests.
The native and CLI cases use the installed compiler in `bin/`.

`clean` removes the current target's build tree, published SDK files and generated release package.
It leaves other files in `bin/` and `build/` in place.

## Build and test commands

Use these commands for a direct CMake build with its own build tree.

```sh
cmake -S . -B .bootstrap -DCMAKE_BUILD_TYPE=Release
cmake --build .bootstrap --config Release
ctest --test-dir .bootstrap -C Release --output-on-failure
bin/fpas check fpas.workspace
bin/fpas test --timeout-ms 60000 fpas.workspace
```

The [native bootstrap](../compiler/native-compiler.md#native-bootstrap) starts from source.
The C bootstrap frontend lowers the FPAS runtime to C functions. CMake
compiles those functions into relocatable runtime objects.
`fpas-bootstrap` compiles `src/fpas/compiler/bootstrap.fpas` to a native
Stage 1 executable. Stage 1 builds the [target runtime archive](runtime-archive.md) from source.
It checks the compiler project and links the native compiler against that archive.
The [release command](distribution.md#verification) verifies both outputs before publication.
It writes ELF on Linux or PE32+ on Windows. Compiler IR stays in memory.

The C compiler, Stage 1, and native build objects stay in `.bootstrap/`.
The published `bin/` contains `fpas` (`fpas.exe` on Windows), `std/`, `runtime/`, `docs/`,
a [unit cache identity](unit-objects.md#prebuilt-standard-library-archive) next to the executable, the CUI shared library (`cui.dll` or `libcui.so`), the [FPAS license](../../../../LICENSE.md), and `LICENSE/` with the
[third-party license notices](../../../../third-party/README.md).
The [prebuilt standard library](unit-objects.md#prebuilt-standard-library-archive) adds `std.fplib` to `std/`.
Keep these items together when you move or distribute the compiler.
Use [the distribution command](distribution.md) to publish the Release SDK.
The compiler emits native executables directly.
Configure with `-DBUILD_TESTING=OFF` to omit the CTest tests. The FPAS
test projects run directly from the published compiler in either configuration.

Use `bin/fpas` to compile programs and projects. Use the C compiler to
bootstrap `src/fpas/compiler/` and to exercise the [bootstrap language support](bootstrap-source.md).
Use `fpas-bootstrap` with a new output
path for the stage-one executable. The bootstrap compiler reads source files up
to 16 MiB each.

After changing compiler sources, build the compiler target and its dependencies.

```sh
cmake --build .bootstrap --config Release --target fpas
```

See [compiler tests](compiler-tests.md) and [native tests](../compiler/native-compiler.md#native-tests)
for the suites. Record cases that FPAS cannot exercise in
[dogfooding gaps](../../../future/dogfooding-gaps.md).

Run the bootstrap language tests after building in `.bootstrap/` or using the wrapper.

```sh
bin/fpas test --filter tests.bootstrap tests/native/native-tests.fpasproj
```

The full suite selects its own bootstrap executable and foreign test fixture library. For a direct test run, set
`FPAS_TEST_BOOTSTRAP` or `FPAS_TEST_FOREIGN_FIXTURE` to an absolute file path, or let the tests select
the newest build artifact in the standard build directories.

## Verification entry points

- [Linux and WSL wrapper](../../../../build.sh)
- [Windows wrapper](../../../../build.ps1)
- [Bootstrap configuration, build, and C tests](../../../../cmake/build.cmake)
- [Smoke test driver](../../../../tests/bootstrap/smoke.cmake) and [bootstrap input program](../../../../tests/bootstrap/smoke.fpas)
- [Duplicate import test](../../../../tests/bootstrap/duplicate_import.fpas) checks that a second alias cannot import the same unit twice.
