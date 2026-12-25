# Compiler bootstrap

Build FPAS on x86-64 Linux or WSL with glibc, or on x86-64 Windows with MSVC.
On WSL, check out the repository anywhere on the distribution's Linux filesystem and use Linux tools.
Configure CMake in the ignored `.bootstrap/` directory.
For the default Linux and WSL build, install the X11 development headers and library for CUI.
See [CUI build options](cui-build.md) for other window backends and optional GPU renderers.
The Linux bootstrap runtime requires OpenSSL 3 shared libraries.
The Linux TLS integration tests also require the OpenSSL command-line tool.
On Windows, the [TLS provider](../runtime/native-tls.md#windows) uses the system libraries.
See [native targets](../projects/native-targets.md) for the target configuration and
porting steps.

## Verify a change

Run the repository's verification command with CMake 3.20 or later and a C11 toolchain.
`verify.cmd` runs native Windows verification and `sh ./verify` runs Linux or
WSL verification.

| Mode | Windows PowerShell | Linux or WSL |
| --- | --- | --- |
| Incrementally rebuild `bin/fpas` in development mode | `.\verify.cmd dev` | `sh ./verify dev` |
| Build FPAS and check the workspace | `.\verify.cmd quick` | `sh ./verify quick` |
| Run the complete verification | `.\verify.cmd full` | `sh ./verify full` |

Verification keeps separate Release builds in `.bootstrap/verify/`. Each
`quick` or `full` run builds and publishes FPAS before using that executable for
`fpas check` on [fpas.workspace](../../../../fpas.workspace). The output identifies the
platform, executable and failing step.

`dev` uses the Release compiler from `.bootstrap/verify/` to rebuild
`src/fpas/compiler/fpas.fpasproj` incrementally with a persistent cache and updates
`bin/fpas` and `bin/std/`. It falls back to the full CMake bootstrap if the host
compiler is missing or if C bootstrap, runtime, or CUI sources changed.
Use `quick` or `full` to publish a Release compiler and refresh prebuilt standard-library
bundles (`std.fplib`) and offline guides.

In full mode, CTest checks metadata verification, division, runtime reachability and [distribution mismatch handling](distribution.md#verification).
It then uses the C bootstrap compiler to build and start a small arithmetic program.
After publication, `fpas test` runs every registered workspace test,
including tests for the native runtime, SDK, CLI, and debugger.

## Build and test commands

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
The [distribution scripts](distribution.md#verification) also rebuild and compare both outputs before publication.
It writes ELF on Linux or PE32+ on Windows. Compiler IR stays in memory.

The C compiler, Stage 1, and native build objects stay in `.bootstrap/`.
The published `bin/` contains `fpas` (`fpas.exe` on Windows), `std/`, `runtime/`, `docs/`,
the CUI shared library (`cui.dll` or `libcui.so`), the [FPAS license](../../../../LICENSE.md), and `LICENSE/` with the
[third-party license notices](../../../../third-party/README.md).
The [prebuilt standard library](unit-objects.md#prebuilt-standard-library-archive) adds `std.fplib` to `std/`.
Keep these items together when you move or distribute the compiler.
Use the [distribution scripts](distribution.md) to publish the Release SDK.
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

Run the bootstrap language tests after building in `.bootstrap` or running
`verify quick`:

```sh
bin/fpas test --filter tests.bootstrap tests/native/native-tests.fpasproj
```

`verify full` selects its own bootstrap executable and foreign test fixture library. For a direct test run, set
`FPAS_TEST_BOOTSTRAP` or `FPAS_TEST_FOREIGN_FIXTURE` to an absolute file path, or let the tests select
the newest build artifact in the standard build directories.

## Verification entry points

- [Linux and WSL wrapper](../../../../verify)
- [Windows wrapper](../../../../verify.cmd)
- [Bootstrap configuration, build, and C tests](../../../../cmake/verify.cmake)
- [Smoke test driver](../../../../tests/bootstrap/smoke.cmake) and [bootstrap input program](../../../../tests/bootstrap/smoke.fpas)
- [Duplicate import test](../../../../tests/bootstrap/duplicate_import.fpas) checks that a second alias cannot import the same unit twice.
