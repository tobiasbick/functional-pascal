# Compiler bootstrap

Build FPAS on x86-64 Linux or WSL with glibc, on x86-64 FreeBSD, or on x86-64 Windows with MSVC.
On WSL, check out the repository anywhere on the distribution's Linux filesystem and use Linux tools.
CUI builds without window-system headers or GPU development libraries.
Desktop applications select Wayland or X11 at runtime through [`Std.Ui.Window`](../../std/ui/window.md).
See [CUI build](cui-build.md) for the core-only library configuration.
The Linux bootstrap uses `cc`, `nproc`, `xargs`, `mktemp`, and the OpenSSL 3 shared libraries.
The FreeBSD bootstrap uses `cc` (Clang), `sysctl`, `xargs`, `mktemp`, and the system OpenSSL shared libraries.
Set `CC` to the name or absolute path of a C compiler to override `cc`.
The Linux TLS integration tests also require the OpenSSL command-line tool.
On Windows, the [TLS provider](../runtime/native-tls.md#windows) uses the system libraries.
See [native targets](../projects/native-targets.md) for the target configuration and
porting steps.

## Verify a change

Install a C11 toolchain. On Windows, install the x64 C++ build tools and Windows SDK.
Run `.\bootstrap.ps1` on Windows or `./bootstrap.sh` on Linux, FreeBSD, or WSL.
The script builds the Release host from source and publishes the SDK to `bin/`.

Add `bin/` to your `PATH`. Run the [SDK commands](sdk-driver.md) from the checkout root.
Use `fpas sdk --help` to list the commands.
The wrappers select the saved Release host even if you remove `bin/` from `PATH`.

| Task | FPAS CLI | Windows PowerShell | Linux, FreeBSD, or WSL |
| --- | --- | --- | --- |
| Update the local SDK | `fpas sdk build` | `.\build.ps1` | `./build.sh` |
| Check and test affected code | `fpas sdk test` | `.\build.ps1 test` | `./build.sh test` |
| Check the workspace and run all tests | `fpas sdk test --all` | `.\build.ps1 test --all` | `./build.sh test --all` |
| Verify and package a [release](distribution.md) | `fpas sdk dist` | `.\build.ps1 dist` | `./build.sh dist` |
| Remove development outputs and caches | `fpas sdk clean` | `.\build.ps1 clean` | `./build.sh clean` |

The [driver](build-source.md#build-driver) keeps the Release host and runtime under `.bootstrap/build/{windows,linux,freebsd}/host/`.
An ordinary compiler edit needs only this host and the checkout sources.
If the host is missing or incompatible, run the bootstrap script again.
The CLI never starts a bootstrap automatically.

`fpas sdk test` compares the inputs with the last successful test run.
A build alone never marks an edit as tested.
If the [selector](sdk-driver.md#test-selection) has no baseline or cannot resolve a change, the command stops.
Use `fpas sdk test --all` to run the full suite and set a new baseline.

The full suite builds the foreign test libraries and checks the C11 scalar and vector operations.
FPAS checks [fpas.workspace](../../../../fpas.workspace) and runs the workspace tests.
These include the [Stage 1 suites](bootstrap-source.md#tests).
The [SDK driver tests](../../../../tests/native/toolchain/builddriver.fpas) use small fixtures to check release verification and packaging.
Only [distribution](distribution.md#verification) rebuilds the release candidate for a byte comparison.
The native and CLI cases use the installed compiler in `bin/`.

`fpas sdk clean` keeps the stable host, the installed SDK, native test tools and release packages.

## Build and test commands

The [native bootstrap](../compiler/native-compiler.md#native-bootstrap) starts from source.
The C toolchain builds the [C11 snapshot](snapshot.md) as `stage1`.
Stage 1 runs `runtime build --force` to build the [target runtime archive](runtime-archive.md) from source.
It then runs `build --release` on [the compiler project](../../../../src/fpas/compiler/fpas.fpasproj) to create the native Stage 2 compiler.
The [release command](distribution.md#verification) verifies both outputs before publication.
It writes ELF on Linux and FreeBSD or PE32+ on Windows. Compiler IR stays in memory.

The [SDK driver](sdk-driver.md#bootstrap) keeps Stage 1 and its runtime under `.bootstrap/build/{windows,linux,freebsd}/native/`.
The published `bin/` contains `fpas` (`fpas.exe` on Windows), `std/`, `runtime/`, `docs/`,
a [unit cache identity](unit-objects.md#prebuilt-standard-library-archive) next to the executable, the CUI shared library (`cui.dll` or `libcui.so`), the [FPAS license](../../../../LICENSE.md), and `LICENSE/` with the
[third-party license notices](../../../../third-party/README.md).
The [prebuilt standard library](unit-objects.md#prebuilt-standard-library-archive) adds `std.fplib` to `std/`.
Keep these items together when you move or distribute the compiler.
Use [the distribution command](distribution.md) to publish the Release SDK.
The compiler emits native executables directly.
Use `bin/fpas` to compile programs and projects.
Use [the Stage 1 tests](bootstrap-source.md#tests) to check a regenerated snapshot.

See [compiler tests](compiler-tests.md) and [native tests](../compiler/native-compiler.md#native-tests)
for the suites. Record cases that FPAS cannot exercise in
[dogfooding gaps](../../../future/dogfooding-gaps.md).

To run only the Stage 1 language tests after the bootstrap, use this command.

```sh
bin/fpas test --filter tests.bootstrap tests/native/native-tests.fpasproj
```

The full suite selects its own bootstrap executable and foreign test fixture library. For a direct test run, set
`FPAS_TEST_BOOTSTRAP` or `FPAS_TEST_FOREIGN_FIXTURE` to an absolute file path, or let the tests select
the `native/` directory for the current host.

## Verification entry points

- [Linux, FreeBSD, and WSL bootstrap](../../../../bootstrap.sh) and [Windows bootstrap](../../../../bootstrap.ps1)
- [Linux, FreeBSD, and WSL wrapper](../../../../build.sh)
- [Windows wrapper](../../../../build.ps1)
- [Bootstrap command](sdk-driver.md#bootstrap) and [release checks](distribution.md#verification)
- [Smoke test driver](../../../../tests/bootstrap/harness.fpas) and [bootstrap input program](../../../../tests/bootstrap/smoke.fpas)
- [Duplicate import test](../../../../tests/bootstrap/duplicate_import.fpas) checks that a second alias cannot import the same unit twice.
