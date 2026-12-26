# Typed low-level units (`.fpasm`)

This proposal adds standalone `.fpasm` units to the self-hosted FPAS compiler.
The first experiment compares three versions of [`IndexOfByte`](language.md#byte-search) on x86-64 Windows and Linux.
It uses portable FPAS, scalar FPASM and SSE2 with checked array access.
The proposal does not add inline assembly or new syntax to `.fpas` files.

## Goal

Use `.fpasm` for small kernels that need explicit control over vector lanes and memory access.
Keep ownership, allocation, I/O, error handling and application logic in `.fpas`.
Call a kernel with a normal `uses` alias.

A routine body uses typed static single assignment (SSA) form.
The author names virtual registers and operations.
The backend selects instructions, allocates physical registers and follows the platform calling convention.

| Plan | Responsibility |
| --- | --- |
| [Language and type model](language.md) | Define signatures, blocks, operations, borrows and the limits of each extension. |
| [Frontend and verification](frontend.md) | Resolve units, check bodies and calls, and cache the checked interfaces. |
| [Lowering and x86-64 backend](backend.md) | Preserve value semantics, emit checked accesses and select supported instructions. |
| [Tooling and SDK adoption](tooling.md) | Integrate the CLI, measure the kernels and decide which ones belong in the SDK. |

## Work order

Each phase includes verification on both supported operating systems.
The [tooling plan](tooling.md#cli-integration) follows the features in each phase.

| Phase | Deliverable | Completion check |
| --- | --- | --- |
| 0 | [Safe intrinsics in `.fpas`](backend.md#phase-0-optimizes-safe-operations-in-fpas) | Verify the results and generated instructions. Compare release builds with the existing [`math` workload](tooling.md#measure-safe-intrinsics-in-phase-0). |
| 1 | [Scalar operations and checked spans](backend.md#phase-1-adds-scalars-and-checked-spans) | Check, build and run scalar `IndexOfByte`. Verify diagnostics, bounds, aliasing and copy-on-write in separate tests. |
| 2 | [SSE2 byte search](backend.md#phase-2-adds-sse2-byte-search) | Compare all three versions for correctness and speed. Verify the x86-64 calling conventions and [record the decision](tooling.md#timing-and-decision). |

Phase 1 establishes the scalar reference for phase 2.
Proceed to the SSE2 experiment even if scalar FPASM gives no speedup.
The comparison with scalar FPASM isolates the benefit of SIMD.
The comparison with portable FPAS determines whether the extra code is worthwhile.

### After phase 2

Evaluate each extension independently. Keep the checked implementation when an extension has no demonstrated benefit.

| Candidate | Evidence required before implementation |
| --- | --- |
| [More vectors and feature variants](language.md#feature-variants) | A measured kernel needs wider lanes or additional instructions. Specify a baseline and verify the dispatch rules. |
| [Unchecked pointers](language.md#unchecked-pointers) | Bounds checks still cost time after optimization. Review the access ranges and prove that borrowed addresses cannot escape. |
| [Atomics](language.md#atomic-memory) | A concurrent workload needs shared storage. Specify its ownership, lifetime, alignment and memory ordering first. |

## Relation to existing features

Write and measure the portable version first.
Prefer the existing FPAS mechanism when it meets the throughput goal.

| Need | First choice |
| --- | --- |
| Element-wise `float32` and `float64` loops | [Automatic loop vectorization](../../pascal/program-structure/compiler/native-vector-loops.md) |
| Bit counts, rotates and byte swaps | [Std.Math.Bits](../../pascal/std/math/bits.md) with phase 0 intrinsics |
| Wrapping addition, subtraction and multiplication | [Std.Math.Integer](../../pascal/std/math/integer.md#explicit-overflow-handling) with phase 0 intrinsics |
| Byte comparisons, a lane mask and an early exit | The phase 2 [byte search](language.md#byte-search) |

For a kernel that processes one field at a time, keep that field in a flat scalar array.
For example, separate `PosX` and `PosY` arrays let each loop visit adjacent coordinates of one axis.

## Architectural principles

- The caller owns each array and keeps it alive for the call. The kernel receives a [borrowed span](language.md#spans).
- The caller must establish [exclusive access](backend.md#array-boundary) before a kernel can write to an array.
- Kernels cannot allocate on the FPAS heap, hold managed references, change reference counts or call `.fpas` routines.
- Every access in phases 1 and 2 checks the full range. Every float that leaves a kernel must be finite.
- The [semantic driver](frontend.md#semantic-checks) reports the same language diagnostics for `fpas check` and `fpas build`.
- Only a [dispatcher](backend.md#variant-dispatch) can select a body that requires optional CPU features.
- The backend owns stack frames, register preservation and source locations for traps.

## Scope

The initial format includes scalar signatures, checked spans, typed blocks and the `v16u8` operations that byte search needs.
It uses existing [target directives](../../pascal/language/basics/target-directives.md).
It requires no external assembler or third-party DLL.

The proposal excludes direct access to managed objects, inline assembly and user instructions for CPU detection.
Direct Linux system calls and timestamp counters remain separate from this work.
See [runtime gaps](../runtime-gaps.md) for native target plans.

## Bootstrap boundary

The [C11 bootstrap compiler](../../pascal/program-structure/build/bootstrap.md) builds Stage 1 from `src/fpas/compiler/bootstrap.fpas`.
Stage 1 builds the native runtime archive and the published compiler.
The SDK also includes the [standard-library archive](../../pascal/program-structure/build/unit-objects.md#prebuilt-standard-library-archive).

Only the self-hosted compiler parses, checks and emits `.fpasm` units.
The C11 [unit resolver](../../../src/bootstrap/frontend/unit.c) must diagnose a dependency that requires `.fpasm`.
Keep the runtime, the compiler and their transitive bootstrap dependencies free of these units.
Both compilers target `x86_64`, so an architecture directive cannot distinguish them.

## Portable fallback pattern

Give the portable and x86-64 units different names and identical public signatures.
The self-hosted compiler must reject two files that declare the same unit.
Use the following layout for the proposed byte search experiment outside the SDK.

| File | Unit | Role |
| --- | --- | --- |
| `bytescan/portable.fpas` | `ByteScan.Portable` | Portable reference |
| `bytescan/scalar.fpasm` | `ByteScan.Scalar` | Phase 1 comparison |
| `bytescan/x64.fpasm` | `ByteScan.X64` | Phase 2 SSE2 kernel |

The comparison program imports all three units with distinct aliases.
A production caller selects the x86-64 unit with `#if target.arch = 'x86_64'` and the portable unit with `#else`.
Use the same alias in both branches.
If the kernel gains feature variants, the x86-64 unit selects one at run time.
The [differential tests](tooling.md#compare-byte-searches-in-phase-2) call the portable unit directly even on x86-64.
