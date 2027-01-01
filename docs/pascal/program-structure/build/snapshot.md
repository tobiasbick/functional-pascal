# C11 compiler snapshot

A C11 toolchain builds Stage 1 from this checkout. Stage 1 contains the full FPAS CLI, the compiler, the FPASM frontend and the runtime that runs the compiler.
It reads the standard library from `src/fpas/std/`.
It builds the [target runtime archive](runtime-archive.md) and compiles [the same compiler project](../../../../src/fpas/compiler/fpas.fpasproj) to a native Stage 2 executable.
Use the [bootstrap scripts](bootstrap.md) to create and publish the SDK.

The compiler resolves target directives and native imports before it emits C.
Generate separate source sets on x86-64 Windows, x86-64 Linux with glibc, and x86-64 FreeBSD.
A new architecture also needs a target description, ABI, runtime and native code generator.

## Generate a snapshot

Use a working FPAS compiler that understands the checkout and its runtime operations.
Run this command from the checkout root on each host. Choose an unused directory.

```sh
fpas sdk snapshot .temp-data/snapshot
```

The command reads the compiler project, standard library and runtime from the checkout.
It writes only to the new directory. It does not publish an SDK or replace a tracked snapshot.
If generation fails, select a fresh directory for the next run.
Use `--json` for the action result or diagnostics.

1. Inspect the changes to the compiler, runtime and support headers.
2. Replace the generated files in `src/snapshot/windows/`, `src/snapshot/linux/`, or `src/snapshot/freebsd/` with the complete output for that host. Keep shared headers in `src/snapshot/support/`.
3. Run the [bootstrap](bootstrap.md#verify-a-change), then `fpas sdk test --all` and [`fpas sdk dist`](distribution.md#verification).
4. Generate the snapshot again with the resulting native compiler. Compare all files byte for byte with the installed source set.

Keep a working seed when a change to the language or runtime can prevent the current Stage 1 from building the next compiler.
Introduce support for a new operation in the compiler before its own sources require that operation.
Ordinary edits use [`fpas sdk build`](sdk-driver.md) and can reuse the existing snapshot.

## Build Stage 1 directly

The [bootstrap scripts](bootstrap.md#verification-entry-points) define `FPAS_SPLIT` and compile the numbered files in parallel.
Without this definition, `bootstrap.c` includes them in one translation unit.
For example, on Linux with the [bootstrap prerequisites](bootstrap.md), run these commands from the checkout root.

```sh
cc -std=c11 -O0 -fno-builtin -Isrc/snapshot/support src/snapshot/linux/bootstrap.c -o stage1 -ldl -lm -pthread -l:libssl.so.3 -l:libcrypto.so.3
./stage1 --version
./stage1 --std-root src/fpas/std check tests/bootstrap/smoke.fpas
```

You can replace `-O0` with `-O2` to optimize Stage 1. This increases the time the C compiler needs to process the single translation unit.

On FreeBSD, run these commands from the checkout root.

```sh
cc -std=c11 -O0 -fno-builtin -Isrc/snapshot/support src/snapshot/freebsd/bootstrap.c -o stage1 -lm -pthread -lssl -lcrypto
./stage1 --version
./stage1 --std-root src/fpas/std check tests/bootstrap/smoke.fpas
```

On Windows, run these commands from the checkout root in an x64 Native Tools Command Prompt for Visual Studio.

```bat
cl /nologo /std:c11 /W3 /bigobj /O1 /MT /Isrc/snapshot/support /Fostage1.obj /Festage1.exe src/snapshot/windows/bootstrap.c /link /STACK:67108864 ws2_32.lib ntdll.lib shell32.lib bcrypt.lib secur32.lib crypt32.lib advapi32.lib
stage1.exe --version
stage1.exe --std-root src/fpas/std --progress off check tests/bootstrap/smoke.fpas
```

To build executables, provide the runtime sources next to Stage 1 in `runtime/`, then run `stage1 --std-root src/fpas/std runtime build --force`.
The [bootstrap command](sdk-driver.md#bootstrap) prepares this directory and runs the native compiler build with `--release`.
The C compiler and generated C files stay outside the published SDK.

## Generator

[Snapshot generation](../../../../src/fpas/compiler/compiler/output/snapshot.fpas) checks one target with its runtime.
It passes the accepted semantic model to the normal lowering pipeline.
The backend verifies the typed SSA module before writing any file.
The [reachability pass](../../../../src/fpas/compiler/compiler/backend/reachability.fpas) starts at the program entry, global initializers and runtime routines.
It follows calls, callbacks, closures and record finalizers. The generator emits code, string constants and import declarations only for these routines.
The [selection test](../../../../tests/fpas/compiler/unit/snapshot.fpas) checks each entry type, cycles and unused finalizers.
Each generated function keeps scalar temporaries and vectors in C locals.
The runtime frame holds incoming arguments, captures, addressable slots and references that ARC must trace.
This keeps temporary integers out of the root scan and lets the C compiler optimize them.
The generator supports the operations that the compiler and its runtime use.
An unsupported lowering or binding is an internal invariant failure (`FP9001`).
The CLI exposes this backend only for the compiler snapshot.

| Source | Purpose |
| --- | --- |
| [writer.fpas](../../../../src/fpas/compiler/compiler/backend/c11/writer.fpas) | Check the module, declare imports and emit literals, globals and translation units |
| [names.fpas](../../../../src/fpas/compiler/compiler/backend/c11/names.fpas) | Format identifiers, operands and literal words |
| [control.fpas](../../../../src/fpas/compiler/compiler/backend/c11/control.fpas) | Simplify graphs, propagate exclusive ownership and lower parallel edge copies |
| [frame.fpas](../../../../src/fpas/compiler/compiler/backend/c11/frame.fpas) | Map input parameters, local storage and managed roots |
| [instructions.fpas](../../../../src/fpas/compiler/compiler/backend/c11/instructions.fpas) | Translate operations, including checked FPASM byte loads and stores |
| [scalar.fpas](../../../../src/fpas/compiler/compiler/backend/c11/scalar.fpas) | Emit scalar arithmetic, comparisons and conversions |
| [managed.fpas](../../../../src/fpas/compiler/compiler/backend/c11/managed.fpas) | Call runtime operations for managed values, cooperative task scopes, mailboxes and host requests |
| [objects.fpas](../../../../src/fpas/compiler/compiler/backend/c11/objects.fpas) | Build aggregate field masks and allocation calls |
| [raw.fpas](../../../../src/fpas/compiler/compiler/backend/c11/raw.fpas) | Emit runtime word operations and native import declarations |

## Shared C support

- [Word operations](../../../../src/snapshot/support/words.h) implement checked arithmetic, raw memory access and host primitives.
- [Atomic operations](../../../../src/snapshot/support/atomics.h) support the runtime on the host C toolchain. See the [atomic tests](bootstrap-atomics.md).
- [Real operations](../../../../src/snapshot/support/real.h) convert floating-point values to and from runtime words.
- [Span access](../../../../src/snapshot/support/lanes.h) checks scalar indices in elements and packed offsets in bytes. Scalar loads and stores support unaligned addresses. Vector operations check the full byte range.
- [C support tests](../../../../tests/bootstrap/snapshot.c) check address arithmetic, unaligned memory, overlapping copies, integer operations, byte masks and unaligned vector stores. The [Stage 1 suites](bootstrap-source.md#tests) compile FPAS programs with the resulting executable.

## Generated sources

Regenerate these files as one set. Change the generator or the checked FPAS sources to change their contents.

| Windows | Linux | FreeBSD |
| --- | --- | --- |
| [bootstrap.c](../../../../src/snapshot/windows/bootstrap.c) | [bootstrap.c](../../../../src/snapshot/linux/bootstrap.c) | [bootstrap.c](../../../../src/snapshot/freebsd/bootstrap.c) |
| [snapshot.h](../../../../src/snapshot/windows/snapshot.h) | [snapshot.h](../../../../src/snapshot/linux/snapshot.h) | [snapshot.h](../../../../src/snapshot/freebsd/snapshot.h) |
| [part0.c](../../../../src/snapshot/windows/part0.c) | [part0.c](../../../../src/snapshot/linux/part0.c) | [part0.c](../../../../src/snapshot/freebsd/part0.c) |
| [part1.c](../../../../src/snapshot/windows/part1.c) | [part1.c](../../../../src/snapshot/linux/part1.c) | [part1.c](../../../../src/snapshot/freebsd/part1.c) |
| [part2.c](../../../../src/snapshot/windows/part2.c) | [part2.c](../../../../src/snapshot/linux/part2.c) | [part2.c](../../../../src/snapshot/freebsd/part2.c) |
| [part3.c](../../../../src/snapshot/windows/part3.c) | [part3.c](../../../../src/snapshot/linux/part3.c) | [part3.c](../../../../src/snapshot/freebsd/part3.c) |
| [part4.c](../../../../src/snapshot/windows/part4.c) | [part4.c](../../../../src/snapshot/linux/part4.c) | [part4.c](../../../../src/snapshot/freebsd/part4.c) |
| [part5.c](../../../../src/snapshot/windows/part5.c) | [part5.c](../../../../src/snapshot/linux/part5.c) | [part5.c](../../../../src/snapshot/freebsd/part5.c) |
| [part6.c](../../../../src/snapshot/windows/part6.c) | [part6.c](../../../../src/snapshot/linux/part6.c) | [part6.c](../../../../src/snapshot/freebsd/part6.c) |
| [part7.c](../../../../src/snapshot/windows/part7.c) | [part7.c](../../../../src/snapshot/linux/part7.c) | [part7.c](../../../../src/snapshot/freebsd/part7.c) |
| [part8.c](../../../../src/snapshot/windows/part8.c) | [part8.c](../../../../src/snapshot/linux/part8.c) | [part8.c](../../../../src/snapshot/freebsd/part8.c) |
| [part9.c](../../../../src/snapshot/windows/part9.c) | [part9.c](../../../../src/snapshot/linux/part9.c) | [part9.c](../../../../src/snapshot/freebsd/part9.c) |
| [part10.c](../../../../src/snapshot/windows/part10.c) | [part10.c](../../../../src/snapshot/linux/part10.c) | [part10.c](../../../../src/snapshot/freebsd/part10.c) |
| [part11.c](../../../../src/snapshot/windows/part11.c) | [part11.c](../../../../src/snapshot/linux/part11.c) | [part11.c](../../../../src/snapshot/freebsd/part11.c) |
| [part12.c](../../../../src/snapshot/windows/part12.c) | [part12.c](../../../../src/snapshot/linux/part12.c) | [part12.c](../../../../src/snapshot/freebsd/part12.c) |
| [part13.c](../../../../src/snapshot/windows/part13.c) | [part13.c](../../../../src/snapshot/linux/part13.c) | [part13.c](../../../../src/snapshot/freebsd/part13.c) |
| [part14.c](../../../../src/snapshot/windows/part14.c) | [part14.c](../../../../src/snapshot/linux/part14.c) | [part14.c](../../../../src/snapshot/freebsd/part14.c) |
| [part15.c](../../../../src/snapshot/windows/part15.c) | [part15.c](../../../../src/snapshot/linux/part15.c) | [part15.c](../../../../src/snapshot/freebsd/part15.c) |
| [part16.c](../../../../src/snapshot/windows/part16.c) | [part16.c](../../../../src/snapshot/linux/part16.c) | [part16.c](../../../../src/snapshot/freebsd/part16.c) |
| [part17.c](../../../../src/snapshot/windows/part17.c) | [part17.c](../../../../src/snapshot/linux/part17.c) | [part17.c](../../../../src/snapshot/freebsd/part17.c) |
| [part18.c](../../../../src/snapshot/windows/part18.c) | [part18.c](../../../../src/snapshot/linux/part18.c) | [part18.c](../../../../src/snapshot/freebsd/part18.c) |
| [part19.c](../../../../src/snapshot/windows/part19.c) | [part19.c](../../../../src/snapshot/linux/part19.c) | [part19.c](../../../../src/snapshot/freebsd/part19.c) |
| [part20.c](../../../../src/snapshot/windows/part20.c) | [part20.c](../../../../src/snapshot/linux/part20.c) | [part20.c](../../../../src/snapshot/freebsd/part20.c) |
| [part21.c](../../../../src/snapshot/windows/part21.c) | [part21.c](../../../../src/snapshot/linux/part21.c) | [part21.c](../../../../src/snapshot/freebsd/part21.c) |
| [part22.c](../../../../src/snapshot/windows/part22.c) | [part22.c](../../../../src/snapshot/linux/part22.c) | [part22.c](../../../../src/snapshot/freebsd/part22.c) |
| [part23.c](../../../../src/snapshot/windows/part23.c) | [part23.c](../../../../src/snapshot/linux/part23.c) | [part23.c](../../../../src/snapshot/freebsd/part23.c) |
