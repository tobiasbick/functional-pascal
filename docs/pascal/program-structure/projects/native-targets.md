# Native targets

| Operating system | CPU | Calling convention | Executable | C runtime |
| --- | --- | --- | --- | --- |
| Linux (including WSL) | x86-64 | System V AMD64 | ELF | glibc (`libc.so.6`) |
| FreeBSD | x86-64 | System V AMD64 | ELF | FreeBSD libc (`libc.so.7`) |
| Windows | x86-64 | Microsoft x64 | PE32+ | UCRT (MSVC) |

Build on the target system or cross-compile between the supported targets with `--target`.
The supported targets use little-endian bytes and 64-bit pointers.

## Cross-compilation

Every `fpas` compiler supports checking and building `windows-x86_64`, `linux-x86_64`, and `freebsd-x86_64` executables from any supported host.
The SDK ships `windows-x86_64.fpar`, `linux-x86_64.fpar`, and `freebsd-x86_64.fpar` under `runtime/`.
Pass `--target TARGET` to `fpas check`, `fpas build`, or `fpas runtime build`.
`fpas runtime build --target TARGET --force` builds a target runtime archive directly from FPAS source without an external cross C compiler.
The check cache isolates non-host `.fpunit` files with a target qualifier so alternating `--target` builds never collide.

```sh
bin/fpas runtime build --target freebsd-x86_64 --force
bin/fpas build --target freebsd-x86_64 hello.fpas ./hello-freebsd
```

Use `windows`, `linux`, `macos`, and `freebsd` tags inside `library ... end library;` declarations for cross-target C imports.
The [cross-compilation tests](../../../../tests/native/toolchain/cross.fpas) check all installed archives, PE32+ and ELF output.
They also build a runtime in a separate cache for one non-host target and check that the compiler reuses it.

## Add a target

Implement each native backend in FPAS. Generate machine code directly from verified SSA.
Use the C11 emitter only to bootstrap the compiler or to test a port while its native backend is incomplete.
Before marking a target as supported, remove any temporary C11 step from application builds.

For targets that can run the compiler, follow these steps.

1. Register the OS, CPU, calling convention, executable format, and C runtime
   in the [build configuration](../build/build-source.md#build-configuration). Use the same OS and CPU
   names in the [FPAS target unit](../../../../src/fpas/compiler/compiler/source/target.fpas),
   [target directives](../../language/basics/target-directives.md), and
   [runtime platform query](../../../../src/fpas/runtime/native/runtime/abi/values.fpas).
   Give each operating system a distinct C library selector.
2. Select the target snapshot and native libraries in the
   [bootstrap scripts](../build/bootstrap.md#verification-entry-points). Select the FPAS executable writer in
   [executable output](../../../../src/fpas/compiler/compiler/backend/executable.fpas).
3. Implement the native services with the target's headers and C library.
   Check process startup, signals, threads, and task contexts. Check native
   structure sizes and offsets against the
   [shared runtime layouts](../compiler/native-layout.md).
   Check the [C support headers](../build/snapshot.md#shared-c-support) and generate a snapshot for the host.
4. Update the CUI build and [distribution](../build/distribution.md) for the target's library and executable names.
   Run [full verification](../build/bootstrap.md#verify-a-change) on the target to build and start native programs.
   Run [release verification](../build/distribution.md#verification) to compare the compiler and runtime with their self-builds.

## FreeBSD on x86-64

FreeBSD (`freebsd-x86_64`) reuses x86-64 instruction encoding, the System V calling convention, and the ELF writer.
The [FreeBSD loader policy](../../../../src/fpas/compiler/compiler/backend/formats/elf/freebsd.fpas) sets `EI_OSABI` to `9`, `/libexec/ld-elf.so.1` as `PT_INTERP`, and the `NT_FREEBSD_ABI_TAG` `PT_NOTE`.
It emits `libc.so.7` `FBSD_1.0` and `FBSD_1.2` through `FBSD_1.8` version needs (`FBSD_1.0` for `dlopen` and `dlsym`, `FBSD_1.5` for 64-bit `stat`, `dirent`, and `kevent`) with zero `GLIBC_*` verneed tables and links against `libc.so.7`, `libm.so.5`, `libthr.so.3`, `libssl.so.35`, and `libcrypto.so.35`.

The runtime provides FreeBSD bindings for child process exit descriptors (`kqueue`), threading (`libthr.so.3`), task contexts, file metadata, and directory watches.
FreeBSD-divergent layouts live in the
[FreeBSD `stat` adapter](../../../../src/fpas/runtime/native/runtime/host/filesystem/freebsd/stat.fpas).
Shared POSIX modules handle child processes, pipes, terminals, [inotify directory watches](../../../../src/fpas/runtime/native/runtime/host/filesystem/watches/linux.fpas), and X11/Wayland windows across Linux and FreeBSD.

## ARM64

Add an AArch64 instruction selector to the [machine code stage](../compiler/native-backend.md#machine-code-stage).
Implement the register description, encoder, and AAPCS64 calling convention. The CPU-neutral Core and SSA
passes need no change. The encoder resolves branch ranges and `ADRP` address
pairs in the code section. Implement process entry, stack alignment, C calls,
and callbacks for the target calling convention.

Supply the ELF or PE machine ID and the executable relocations. Define how to record and apply fixups in the
[target runtime archive](../build/runtime-archive.md) for each ARM64 address and branch instruction.
Check executable page alignment and stack probing.
Verify OS constants and native structure layouts with the ARM64 headers.

A C compiler for ARM64 can compile a suitable [snapshot](../build/snapshot.md).
The native compiler also needs an AArch64 backend to emit Stage 2.
Check context switching, atomic operations, byte lanes and floating-point state in the C support headers.

### Linux ARM64 minimum requirements

Use the Raspberry Pi 3 Model B Rev 1.2 as the minimum hardware for the planned Linux ARM64 target.
It has four Cortex-A53 cores and 1 GiB of RAM.
Require a 64-bit Linux kernel and a 64-bit user space with glibc.

Target Armv8-A by default for the compiler, runtime and generated programs.
Check CPU features before using optional instructions. Keep a path that runs on the Cortex-A53.

Before marking Linux ARM64 as supported, complete these tests.

1. Boot a 64-bit Linux guest with `qemu-system-aarch64` and `-machine virt -cpu cortex-a53 -smp 4 -m 1024M`.
2. In that guest, run the [bootstrap and full SDK tests](../build/bootstrap.md#verify-a-change).
   Verify that the compiler can rebuild itself. Record peak memory use and swap use during the build and tests.
3. On a physical Raspberry Pi 3 Model B Rev 1.2, use the same SDK to compile and run the native tests.

## RISC-V for the ESP32-C3

After ARM64, implement a 32-bit RISC-V backend in FPAS. Use the ESP32-C3 as its first target.
Run the compiler on the development host and cross-compile the firmware.

1. Implement instruction selection, register allocation, instruction encoding and the RISC-V calling convention.
2. Keep the ESP32-C3 startup code, memory layout and device bindings separate from the RISC-V code generator.
3. Build a small FPAS program that writes a known message to the serial port.
   Verify that the FPAS backend emits the RISC-V instructions for the program directly.
4. Check the serial output in Espressif's QEMU emulator and on a physical ESP32-C3.
   Record flash and RAM use.
