# SSA lowering, register allocation, and x86-64 emission

This plan targets x86-64 Windows and Linux.
The [work order](README.md#work-order) separates safe FPAS intrinsics, checked scalar kernels and the first SSE2 experiment.

## Phase 0 optimizes safe operations in `.fpas`

Phase 0 needs no `.fpasm` support.
Keep the FPAS bodies for development builds, the bootstrap compiler and specializations without an intrinsic.

1. Make [Std.Math.Bits](../../pascal/std/math/bits.md) generic over `uint8`, `uint16`, `uint32` and `uint64`.
   Specify the result type and rotation distance for each width and test the portable bodies first.
   The [`Integral` constraint](../../pascal/language/types/generics.md#type-constraints) also accepts signed and 128-bit types.
   It cannot express this restriction on its own.
2. In release builds, recognize resolved standard-library declarations and their checked type arguments before inlining.
   Identify each routine by its declaration so a user routine with the same name stays unchanged.
3. In `Compiler.Ssa.Passes.Intrinsics`, replace supported calls with typed SSA operations.
   Include [`WrappingAdd`, `WrappingSubtract` and `WrappingMultiply`](../../pascal/std/math/integer.md#explicit-overflow-handling) for signed and unsigned operands through 64 bits.
4. Emit the low bits of wrapping operations without an overflow trap.
   Preserve the source type and the semantics of narrow results.
5. Check the [`math` workload](tooling.md#measure-safe-intrinsics-in-phase-0) and inspect the generated code for each operation.

### Bit operation encodings

Let `w` be the source width in bits. Phase 0 uses only baseline instructions.
Zero-extend narrow operands before a wider bit scan. Handle zero before using a scan result.

| Operation | Baseline result or sequence | Optional encoding |
| --- | --- | --- |
| `popcnt` | Count bits in parallel with shifts, masks and additions. | `POPCNT` with `popcnt` |
| `lzcnt` | For zero, return `w`. Otherwise return `w - 1 - BSR(x)`. | `LZCNT` with `lzcnt` |
| `tzcnt` | For zero, return `w`. Otherwise return `BSF(x)`. | `TZCNT` with `bmi1` |
| Byte swap, 8 bits | Keep the input byte. | Same |
| `u16.bswap` | Rotate the 16-bit operand by 8 bits with `ROL r16, 8`. | Same |
| `u32.bswap`, `u64.bswap` | Use `BSWAP` at the operand width. | Same |
| `rotl`, `rotr` | Reduce the distance modulo `w` and use `ROL` or `ROR`. | Same |

[`BSR`](https://cdrdv2-public.intel.com/774492/325383-sdm-vol-2abcd.pdf#page=237) returns a bit index. For `uint32` input `1`, that index is 0 and the leading zero count is 31.
[`BSWAP`](https://cdrdv2-public.intel.com/782156/325383-sdm-vol-2abcd.pdf#page=239) has defined results only for 32-bit and 64-bit operands.
If an optional instruction operates on a wider register, adjust its result to the source width.
For example, subtract 24 from a 32-bit leading zero count for a zero-extended byte.

## Phase 1 adds scalars and checked spans

Lower only the [checked frontend result](frontend.md#semantic-checks) to [`Compiler.Ssa.Program.Module`](../../../src/fpas/compiler/compiler/ssa/program.fpas).
Report a broken invariant as `FP9001`. The backend must never issue a language diagnostic.

| Proposed unit | Responsibility |
| --- | --- |
| `Compiler.Lowering.Fpasm` | Map checked blocks, typed operations and source locations to SSA routines. |
| `Compiler.Backend.X64.Machine.Bits` | Reuse the phase 0 encodings and emit integer arithmetic and selection. |
| `Compiler.Backend.X64.Machine.Spans` | Check element ranges and encode loads and stores for each scalar storage width. |

Extend the [machine model](../../../src/fpas/compiler/compiler/backend/machine/model.fpas), [encoding](../../../src/fpas/compiler/compiler/backend/x64/encoding.fpas) and [emission](../../../src/fpas/compiler/compiler/backend/x64/machine/emit.fpas) together.
Reuse [unit objects](../../pascal/program-structure/build/unit-objects.md) and reachability analysis.
When [inlining](../../../src/fpas/compiler/compiler/ssa/passes/inline.fpas) small baseline routines, preserve source locations, borrows and trap order.
Keep the caller's roots live across the entire inlined region.

### Array boundary

The caller prepares a payload address and element count for each array.
The kernel never reads an array header or performs reference counting.

1. Evaluate arguments once in source order. Resolve each [`var` location](../../pascal/language/functions/var-parameters.md#exclusivity-and-overlap-checks) when evaluating that argument.
2. Keep value arguments alive and check for conflicting borrows.
   Fail on a dynamic conflict before copying or entering the kernel.
3. For each writable argument, apply the [exclusive-value analysis](../../pascal/program-structure/compiler/native-backend.md#exclusive-values) and the [runtime reuse rules](../../pascal/program-structure/compiler/native-heap.md#exclusive-values).
   A strong count of one alone cannot authorize an in-place write.
4. If the runtime cannot prove exclusive access, copy the changed path and its array.
   Install the writable value in the borrowed location. Keep all value arguments intact.
5. Check that each writable range is disjoint from all other nonempty argument ranges.
   Use checked size and address arithmetic. Equal base addresses alone cannot detect partial overlap.
   For distinct locations that still share storage, separate the writable buffer and refresh the affected addresses.
6. Keep the final owners rooted until the call returns or unwinds. Release the borrows on both paths.

Use the [existing pass](../../../src/fpas/compiler/compiler/ssa/passes/exclusive.fpas) to track possible sharing.
Follow [`Objects.Exclusive`](../../../src/fpas/runtime/native/runtime/objects.fpas) for the reuse flag, strong holds, deferred drops and weak observations.
Use the runtime's [uniqueness check](../../../src/fpas/runtime/native/runtime/heap/reuse.fpas) when recovering permission to update.
A shared parent can require a path copy even when the array itself has only one direct owner.
A single array argument still needs the ownership check.

### Checked access and float exits

Check [the complete element range](language.md#spans) before computing the byte address.
Use the [array element width](../../pascal/program-structure/compiler/native-layout.md#object-kinds) and preserve signed extension on loads.
A failed check must leave every byte of that store untouched.

Permit nonfinite floating-point intermediates.
Test the exponent bits before a float return or store. Trap with `FP5101` for infinity or NaN.
A future vector store must check all lanes before the first write.

Emit a cold failure path for each trap and record its location in the [PC table](../../../src/fpas/compiler/compiler/backend/x64/pctable.fpas).
Preserve enough frame information for unwinding, including functions without managed roots.

## Phase 2 adds SSE2 byte search

Extend [register allocation](../../../src/fpas/compiler/compiler/ssa/allocation/regalloc.fpas) for 128-bit values in `xmm0..xmm15`.
Use 16-byte aligned spill slots and handle parallel moves on block edges.
On System V AMD64, the vector registers are caller-saved.
On Windows x64, save and restore the low 128 bits of each used register in `xmm6..xmm15`.

Reuse the SSE2 encodings from [the loop vectorizer](../../../src/fpas/compiler/compiler/backend/x64/machine/vectorloop.fpas) where possible.
Implement only the vector operations needed for [`IndexOfByte`](language.md#byte-search) and checked byte vector access.

1. Broadcast the search byte to 16 lanes.
2. Load a complete group with `MOVDQU` after the range check.
3. Compare with `PCMPEQB` and extract the mask with `PMOVMSKB`.
4. For a nonzero mask, add the first matching lane to the group index.
5. If no complete group remains, finish with checked scalar loads.

Use the baseline `tzcnt` sequence. SSE2 requires no optional feature dispatch on x86-64.
Compare [the three implementations](tooling.md#compare-byte-searches-in-phase-2) before extending the vector instruction set.

## Optional extensions

### Variant dispatch

A [variant set](language.md#feature-variants) has one entry point with the declared visibility.
Retain all variants reachable through that entry point. Never inline a specialized body into an unguarded caller.

1. Reuse the [runtime CPU probe](../../pascal/program-structure/compiler/native-vector-loops.md#runtime-cpu-selection).
   Keep the detected feature bits separate from the `TaskStateSimd` mode.
2. Check that each `CPUID` leaf exists before reading it.
   Detect `POPCNT` and `FMA` in leaf 1, `AVX2` and `BMI1` in leaf 7 and `LZCNT` in leaf `0x80000001`.
3. Require AVX and OSXSAVE before `XGETBV(0)`. Enable AVX2 or FMA only if the OS saves both XMM and YMM state.
4. Apply the [`FPAS_SIMD` setting](../../../src/fpas/runtime/native/runtime/process.fpas) before choosing a variant.
5. A body is eligible if all its required features remain enabled.
   Select the eligible body whose feature set contains every other eligible set.
   The checked chain makes this choice unique. If no specialization qualifies, select the baseline.
6. Tail-jump to the selected body. Preserve the arguments across the first probe.

For a baseline, `avx2` and `avx2,fma`, automatic mode selects `avx2,fma` when both features are available.
Reversing the declarations must give the same result.
Both `FPAS_SIMD=sse2` and `FPAS_SIMD=scalar` disable optional variants.
The latter bypasses automatic vectorization. An explicit baseline kernel can still contain SSE2.
Call the scalar unit directly to measure scalar FPASM.

For AVX2, add 32-byte spill slots and unaligned `VMOVDQU` moves.
Emit `VZEROUPPER` on transitions out of AVX code, including cold exits.
Preserve the Windows nonvolatile XMM lanes.

### Unchecked memory and atomics

Implement [span-derived pointers](language.md#unchecked-pointers) only after measuring the remaining bounds checks.
Retain the checked access path for differential tests.
Never use a derived address after the caller's borrow ends.

[Atomic memory](language.md#atomic-memory) requires a separate shared-storage design.
Represent ordering and side effects in SSA before selecting instructions.
Prevent optimization passes from deleting, merging or moving accesses across ordering constraints.
For aligned cells, consider `MOV` for acquire loads and release stores, `LOCK CMPXCHG` for compare-and-swap and `LOCK XADD` for addition.
Verify the memory model independently of the encoding.

## Verification tests

Run native tests on both operating systems. Check traps in development and release builds.

| Area | Required cases |
| --- | --- |
| Bit operations | For each width compare zero, one, the high bit, all bits set and random inputs with portable results. Check that swapping `0x1234` at 16 bits yields `0x3412`. |
| Checked access | Test the final valid element, an empty span, a one-lane overrun and the largest `uint64` index. Verify source lines and absence of partial stores. |
| Float exits | Trap on a nonfinite return or store. Accept a nonfinite intermediate followed by a finite result. |
| Aliasing | Distinguish dynamic `var` conflicts from two locations sharing a buffer. Verify that every value argument retains its original contents. |
| Copy-on-write | Exercise one writable argument with a live copy, a shared parent, weak observation and pending drops. Check the original values and the runtime count audit. |
| SSE2 | Keep more than 16 live vectors across branches. Verify spills, edge moves and Windows register preservation. |
| Dispatch | Test synthetic feature masks and declaration permutations. Check automatic, `sse2` and `scalar` modes. Verify the selected body and its result. Execute variants only on supported hosts. |
| Atomic memory | Check publication between workers, both compare-and-swap outcomes and cell lifetime through the last access. |

Run extension tests only when the corresponding feature is available.
