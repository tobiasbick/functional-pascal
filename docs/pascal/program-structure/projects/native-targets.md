# Native targets

| Operating system | CPU | Calling convention | Executable | C runtime |
| --- | --- | --- | --- | --- |
| Linux (including WSL) | x86-64 | System V AMD64 | ELF | glibc |
| Windows | x86-64 | Microsoft x64 | PE32+ | UCRT (MSVC) |

Build on the target system. The bootstrap runs each compiler it builds.
The supported targets use little-endian bytes and 64-bit pointers.

## Add a target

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
4. Update the CUI build and [distribution](../build/distribution.md) for the target's
   library and executable names. Run
   [full verification](../build/bootstrap.md#verify-a-change) on the target. It builds
   and starts native programs and compares the published compiler with its self-build.

## FreeBSD on x86-64

Reuse x86-64 instruction encoding, the System V calling convention, and the
ELF writer. Add the FreeBSD interpreter, OS ABI identifier, dynamic
entries, and shared library names. Put them in a FreeBSD loader policy next to
the glibc policy in the [FPAS linker](../../../../src/fpas/compiler/compiler/backend/formats/elf/glibc.fpas).
Keep the ELF writer free of operating system details.

Add FreeBSD runtime bindings for child processes, threading, file metadata,
and directory watches. Use the existing host request and reply formats. The
Linux adapters own the
[`stat` layout](../../../../src/fpas/runtime/native/runtime/host/filesystem/linux/stat.fpas)
and [inotify watches](../../../../src/fpas/runtime/native/runtime/host/filesystem/watches/linux.fpas).
Check the [task context adapter](../../../../src/fpas/runtime/native/runtime/tasks/context/platform.fpas)
against the FreeBSD context ABI.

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
