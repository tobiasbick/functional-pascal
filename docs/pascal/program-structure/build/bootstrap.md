# Compiler bootstrap

Build FPAS on x86-64 Linux or WSL with glibc, or on x86-64 Windows with MSVC.
On WSL, check out the repository anywhere on the distribution's Linux filesystem and use Linux tools.
Configure CMake in the ignored `.bootstrap/` directory.
CUI builds without window-system headers or GPU development libraries.
Desktop applications select Wayland or X11 at runtime through [`Std.Ui.Window`](../../std/ui/window.md).
See [CUI build](cui-build.md) for the core-only library configuration.
The Linux bootstrap requires the `flock` command from util-linux and OpenSSL 3 shared libraries.
The Linux TLS integration tests also require the OpenSSL command-line tool.
On Windows, the [TLS provider](../runtime/native-tls.md#windows) uses the system libraries.
See [native targets](../projects/native-targets.md) for the target configuration and
porting steps.

## Verify a change

Use CMake 3.20 or later and a C11 toolchain for the first build.
Run `.\bootstrap.ps1` on Windows or `./bootstrap.sh` on Linux or WSL.
The script builds the Release host from source and publishes the SDK to `bin/`.

Add `bin/` to your `PATH`. Run the [SDK commands](sdk-driver.md) from the checkout root.
Use `fpas sdk --help` to list the commands.
The wrappers select the saved Release host even if you remove `bin/` from `PATH`.

| Task | FPAS CLI | Windows PowerShell | Linux or WSL |
| --- | --- | --- | --- |
| Update the local SDK | `fpas sdk build` | `.\build.ps1` | `./build.sh` |
| Check and test affected code | `fpas sdk test` | `.\build.ps1 test` | `./build.sh test` |
| Check the workspace and run all tests | `fpas sdk test --all` | `.\build.ps1 test --all` | `./build.sh test --all` |
| Verify and package a [release](distribution.md) | `fpas sdk dist` | `.\build.ps1 dist` | `./build.sh dist` |
| Remove development outputs and caches | `fpas sdk clean` | `.\build.ps1 clean` | `./build.sh clean` |

The [driver](build-source.md#build-driver) keeps the Release host and runtime in `.bootstrap/build/windows/host/` or `.bootstrap/build/linux/host/`.
An ordinary compiler edit needs only this host and the checkout sources.
If the host is missing or incompatible, run the bootstrap script again.
The CLI never starts a bootstrap automatically.

`fpas sdk test` compares the inputs with the last successful test run.
A build alone never marks an edit as tested.
The first run, an unknown change or a change to the input inventory requires the full suite.
Use `fpas sdk test --all` to run the full suite even when all inputs match.

The full suite builds the native fixtures. CTest checks metadata, division, runtime reachability,
[release packaging and mismatch handling](distribution.md#verification), and a bootstrap program.
FPAS then checks [fpas.workspace](../../../../fpas.workspace) and runs the workspace tests.
The native and CLI cases use the installed compiler in `bin/`.

`fpas sdk clean` keeps the stable host, the installed SDK, native test tools and release packages.

## Build and test commands

Use these commands for a direct CMake build with its own build tree.
A direct CMake build does not prepare the host for `fpas sdk`.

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

- [Linux and WSL bootstrap](../../../../bootstrap.sh) and [Windows bootstrap](../../../../bootstrap.ps1)
- [Linux and WSL wrapper](../../../../build.sh)
- [Windows wrapper](../../../../build.ps1)
- [Bootstrap configuration and release build](../../../../cmake/build.cmake)
- [Smoke test driver](../../../../tests/bootstrap/smoke.cmake) and [bootstrap input program](../../../../tests/bootstrap/smoke.fpas)
- [Duplicate import test](../../../../tests/bootstrap/duplicate_import.fpas) checks that a second alias cannot import the same unit twice.
