# Runtime gaps

## Targets

- Add [ARM64 Linux and Windows](../pascal/program-structure/projects/native-targets.md#arm64).
  For Linux, verify the [Raspberry Pi 3 minimum requirements](../pascal/program-structure/projects/native-targets.md#linux-arm64-minimum-requirements) in QEMU and on hardware.
- After ARM64, implement the [native RISC-V backend for the ESP32-C3](../pascal/program-structure/projects/native-targets.md#risc-v-for-the-esp32-c3) in FPAS.
- Add macOS with Mach-O output and Darwin runtime bindings.
- Add static ELF linking with a compatible C runtime, such as musl.

See [WebAssembly gaps](wasm-gaps.md) for wasm32.

## Deferred execution features

- Add explicit worker pools (`Std.Execution.Threads.Pools`) only if measurements show a bottleneck in shared workers.
  Use a bounded queue and a configurable worker count.
- Allow process-owned actors or threads to outlive their creating scope only if an application cannot use a top-level scope.

## Unchecked FPASM pointers

Use [checked spans](../pascal/program-structure/compiler/fpasm.md#checked-spans).
The [SDK measurements](../pascal/program-structure/compiler/fpasm-ranges.md#when-to-keep-a-check) show no need for unchecked access.
Reconsider it only if a remaining bounds check limits a measured workload.
First try a stronger loop guard that preserves the first failing access.

If unchecked access becomes necessary, apply these rules.

- Derive each pointer from a live span. Allow writes only through a `var` span.
- Preserve the borrow, element type and permissions through pointer arithmetic, selections and block arguments. Reject ambiguous merges.
- Reject pointer arguments, pointer returns and stored pointers.
- Reject conversions to or from integers or C pointers.
- Require the author to prove bounds and alignment. Keep type, mutability and finite float checks.
- Mark unchecked access as impure. Show it in `fpas doc` for public routines, including calls through helpers.

Compare reads and writes with the checked implementation. Test that pointers cannot escape their borrow or gain write access at a merge.
