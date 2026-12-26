# Proposed FPASM extensions

The [FPASM reference](../pascal/program-structure/compiler/fpasm.md) defines the supported language.
Evaluate each proposal separately against the [measured baseline](../pascal/program-structure/compiler/fpasm-benchmarks.md).
The compiler does not accept the proposed annotations, pointer types or atomic instructions.

## Feature variants

Start with a kernel that benefits from wider vectors or optional CPU instructions.
For contiguous float loops, compare it with [automatic vectorization](../pascal/program-structure/compiler/native-vector-loops.md#automatic-loop-vectorization).

- Give each routine one baseline body. Specialized bodies must have the same signature, visibility and results, including rounding.
- Require a strict chain of feature sets, such as the baseline, `avx2` and `avx2,fma`.
  Reject unknown or duplicate features, duplicate sets and incomparable sets.
- Check every instruction against the features of its body. Expose one entry point and the combined effects of all bodies.
  Keep the exported set independent of the CPU that checks the unit.
- Use the [runtime CPU probe](../pascal/program-structure/compiler/native-vector-loops.md#runtime-cpu-selection) to select the most specific eligible body.
  Check CPU and OS support for the required register state. Both `FPAS_SIMD=sse2` and `FPAS_SIMD=scalar` must select the baseline.
- Preserve arguments during dispatch. Prevent direct calls and unguarded inlining of specialized bodies.
  For AVX2, provide 32-byte spills, preserve Windows nonvolatile registers and emit `VZEROUPPER` on exit.

Test declaration order, synthetic feature masks and all three SIMD modes. Run specialized code only on supported hardware.
Show all variants under one routine in `fpas doc` and `fpas query`.

## Unchecked pointers

Measure the cost of bounds checks on [checked spans](../pascal/program-structure/compiler/fpasm.md#checked-spans) after optimization.
Consider unchecked access only if these checks limit performance.

- Derive a pointer only from a live span. Only a `var` span can provide write access.
- Preserve the source borrow, element type and permissions through pointer arithmetic, selections and block arguments.
  Reject ambiguous merges, pointer arguments, returns, stored pointers and conversions to or from integers or C pointers.
- Require the author to prove bounds and alignment for every access. Keep type, mutability and finite float checks.
- Mark unchecked access as impure. Identify public routines that use it in `fpas doc`, including access through helpers.

Compare valid loads and stores with the checked implementation.
Test that addresses cannot escape their borrow or gain write access at a merge.

## Atomic memory

Start with a [worker workload](runtime-gaps.md#deferred-execution-features) that needs shared storage.
Define how workers acquire and release a shared cell before adding instructions.
Ordinary spans and pointers cannot provide shared access.

Require a stable, naturally aligned 32-bit or 64-bit integer cell until the last worker releases it.
Forbid copying or moving a live cell and mixing ordinary and atomic accesses.
Mark atomic operations as impure. Represent their ordering in SSA so optimizations preserve synchronization.

| Proposed operation | Ordering and result |
| --- | --- |
| Load or store | Load with acquire. Store with release. |
| Strong compare-and-swap | Acquire-release on success and acquire on failure. Return the observed old value. |
| Exchange or fetch-add | Acquire-release. Return the old value. Addition wraps at the cell width. |
| Sequentially consistent fence | All such fences participate in one total order. |

Test publication between workers, both compare-and-swap outcomes and the lifetime of the last reference.
A spin-loop hint provides no synchronization.

## Verification before adoption

1. Extend the [grammar](../specs/grammar.ebnf), [SDK guide](../pascal/agents/fpasm.md) and language reference together.
2. Extend the [diagnostic and native tests](../pascal/program-structure/compiler/fpasm-tests.md).
   Compare `check`, `build` and semantic `lint` with cold and warm caches. Test interface changes and formatter stability.
3. On x86-64 Windows and Linux, compare the kernel and its SDK caller with the portable and checked versions.
   Verify results, writes and errors. Inspect the generated code.
4. Alternate release runs after warmup. Report the median, median absolute deviation and pair wins.
   Measure build time and memory separately.
