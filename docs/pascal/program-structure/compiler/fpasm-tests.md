# Verify FPASM units

Build the SDK in the repository. Run the native tests on x86-64 Windows and Linux.

```sh
bin/fpas test --filter Fpasm tests/fpas/compiler/unit/compiler-tests.fpasproj
bin/fpas test --filter Fpasm tests/native/native-tests.fpasproj
bin/fpas test --filter SsaBounds tests/fpas/compiler/unit/compiler-tests.fpasproj
bin/fpas test --filter CountedIntegerReads tests/native/native-tests.fpasproj
bin/fpas test --filter VectorLoops tests/native/native-tests.fpasproj
```

The [test project](../../../../tests/native/native-tests.fpasproj) runs the compiled programs and checks their output.
The [installed guide test](../../../../tests/native/toolchain/offlineguides.fpas) obtains both files of the introductory example from `fpas doc fpasm`.

## Check the source

| Test | What it checks |
| --- | --- |
| [Diagnostics](../../../../tests/native/fpasm/diagnostics.fpas) | Invalid units, signatures, control flow, registers, literals, operations and span access |
| [Atomic checks](../../../../tests/native/fpasm/atomics.fpas) | Cell identity, raw and managed types, operands, helper and CPU variant effects, cold and cached diagnostics, SDK help and formatting |
| [Calls](../../../../tests/native/fpasm/calls.fpas) | Overlapping arguments, helper calls, recursive wrapping products, contracts and changes to a cached callee |
| [Cached import chain](../../../../tests/fpas/compiler/conformance/build/fpasmcache.fpas) | A change to the AVX2 body alone invalidates a contract three imports away. The checker processes the chain in two passes and leaves unrelated bodies unloaded. |
| [CPU variants](../../../../tests/native/fpasm/variants.fpas) | Missing baseline, feature lists, signature and visibility mismatches, declaration order, instruction requirements, caches and one symbol per routine |
| [Tools](../../../../tests/native/fpasm/tooling.fpas) | Source selection, warm caches, semantic lint, duplicate units, source queries, API documentation, formatting and Stage 1 builds of FPASM imports in a source file and a project |

The [conformance harness](../../../../tests/fpas/compiler/conformance/harness.fpas) checks diagnostics on the same input for `check` and `build`.
The tests also check the source after caching or editing one of the files.
They change the parameter count, write permission, effects and body separately.
They also add a conflicting source after caching each of the two file types.
Use [FPASM diagnostics](fpasm.md#checking-and-tools) to identify the failed check.

The [atomic SSA tests](../../../../tests/fpas/compiler/unit/fpasmatomics.fpas) check all four payloads, forged descriptors, ordinary field access and optimizer effects.
The [unit object tests](../../../../tests/fpas/compiler/unit/unitobjectmanifest.fpas) reload an atomic descriptor from a prebuilt unit.
The installed guide test also extracts, formats, builds and runs the [ticket example](../../agents/fpasm.md#share-an-integer-between-workers).

The [CPU guard tests](../../../../tests/fpas/compiler/unit/fpasmfeatures.fpas) exercise synthetic masks, branch direction, joins, back edges and mixed vector widths.
They check four-word spills in each allocation mode and exclude all four words from root tracing.
The [SSA tests](../../../../tests/fpas/compiler/unit/scalarssa.fpas) reject incorrect machine word types, invalid vector roles and attempts to bypass bounds checks.
The [span proofs](../../../../tests/fpas/compiler/unit/fpasmranges.fpas) check both branches and operand orders for each unsigned comparison.
They cover minimum selection, constant offsets, dominating reads and writes, alternate entries, debug builds and every loop back edge.
They also require an independent length check before the compiler can use the last valid start of a vector.
The packed load tests check the byte width, the span identity, the shifts and every intermediate use.
The [array proof tests](../../../../tests/fpas/compiler/unit/ssabounds.fpas) cover the portable search loop.
The [native tests](../../../../tests/native/numerics/scalarssa.fpas) check the failing line for a replaced array, an unrelated length and an inclusive upper bound.
The [register allocation tests](../../../../tests/fpas/compiler/unit/ssaregalloc.fpas) check spill alignment and stack maps in all allocation modes.
They also check that a conversion and a subsequent arithmetic operation can share binary64 values in XMM registers.
The mask tests reject a register that the comparison, another branch or a later block still needs. They also test a poll before the branch.
The [conversion matrix](../../../../tests/native/fpasm/conversions.fpas) generates and runs each of the 100 numeric source and target pairs.
It checks zero and the bounds of the integer interval that both types can represent exactly.
It tests overflow, negative inputs for unsigned targets and fractional inputs for integer targets in separate processes.

## Run native code

The [execution tests](../../../../tests/native/fpasm/execution.fpas) build each caller with and without `--release`.
They run the caller with reference-count auditing and stress checks.
They also verify the code and source location for failing operations.
The [encoding tests](../../../../tests/native/fpasm/encoding.fpas) check the machine instructions in the release images.
They check the register extension bits for XMM15 and the saves and restores for XMM6 and XMM15 on Windows.
For `UntilEither` they check both AVX2 loops. One comparison leads directly to the mask for equal search bytes.
Two comparisons and a bitwise OR precede the mask for different bytes.
The tests find the backward branches for both vector widths and check that the mask feeds the comparison directly.
Each search loop must fit in one 64-byte region.
Neither search needs an extra vector bounds check. The span benchmark keeps one vector check per width for a separate count.
The [element tests](../../../../tests/native/fpasm/elements.fpas) load and replace an element of each numeric type and `boolean`.
They check the old value, both neighbors and the original array.

| Caller | Kernel and checks |
| --- | --- |
| [Atomic operations](../../../../tests/native/fixtures/fpasm/atomics.fpas) | Compare [FPASM cells](../../../../tests/native/fixtures/fpasm/kernels/atomics.fpasm) with managed and raw calls. Check wrapping, signed results, both CAS outcomes, aliases, neighboring bytes and the source locations of address faults. |
| [Worker handoff](../../../../tests/native/fixtures/fpasm/atomicworkers.fpas) | Publish an ordinary word, acknowledge its use, contend for managed and raw tickets and compare-exchange counters on four OS threads and check the last strong reference with a weak handle. |
| [Words](../../../../tests/native/fixtures/fpasm/words.fpas) | Compare signed and unsigned 8 to 64-bit results with a bit-by-bit reference and 128-bit arithmetic. Check that a user routine of the same name keeps its own behavior. |
| [Scalars](../../../../tests/native/fixtures/fpasm/scalars.fpas) | Check [integer operations](../../../../tests/native/fixtures/fpasm/kernels/arithmetic.fpasm), [float operations](../../../../tests/native/fixtures/fpasm/kernels/floating.fpasm), ordered comparisons and nonfinite values at stores and returns. |
| [Conversions](../../../../tests/native/fixtures/fpasm/conversions.fpas) | Check [numeric casts](../../../../tests/native/fixtures/fpasm/kernels/conversions.fpasm) at the integer limits, halfway values, signed zero and subnormal values. Reject invalid conversions at the cast. |
| [Storage](../../../../tests/native/fixtures/fpasm/storage.fpas) | Call [local helpers](../../../../tests/native/fixtures/fpasm/kernels/storage.fpasm), retain snapshots and check direct and indirect calls. Test unaligned access, invalid indices, overlapping arguments and explicit traps. |
| [Ranges](../../../../tests/native/fixtures/fpasm/ranges.fpas) | Check [loop guards](../../../../tests/native/fixtures/fpasm/kernels/ranges.fpasm), including a short vector tail, an unsigned subtraction that wraps and the largest index. |
| [Intervals](../../../../tests/native/fixtures/fpasm/intervals.fpas) | Test [overlapping proofs](../../../../tests/native/fixtures/fpasm/kernels/intervals.fpasm) for 0 to 66 bytes, unaligned starts, a wrapping sum, a join and a reverse loop with two arguments. |
| [Groups](../../../../tests/native/fixtures/fpasm/groups.fpas) | Check [entry guards](../../../../tests/native/fixtures/fpasm/kernels/groups.fpasm) for 16-byte and 32-byte loops. Test short inputs and outputs, overlapping writes, a changing offset and a limit that is not a multiple of the step. |
| [Dispatch](../../../../tests/native/fixtures/fpasm/dispatch.fpas) | Compare [feature selection and bit counts](../../../../tests/native/fixtures/fpasm/kernels/dispatch.fpasm) with the baseline. Check live arguments and zero for every width. |
| [Wide vectors](../../../../tests/native/fixtures/fpasm/wide.fpas) | Stress [YMM spills, cyclic moves and calls](../../../../tests/native/fixtures/fpasm/kernels/wide.fpasm) with 18 live vectors. Check all 32 offsets, mask bit 31 and partial writes. |
| [Vectors](../../../../tests/native/fixtures/fpasm/vectors.fpas) | Keep 18 [packed values](../../../../tests/native/fixtures/fpasm/kernels/vectors.fpasm) live across a branch and a helper that also uses vector registers. Check spills, cyclic block arguments, selection and packed byte operations. |

After a rejected scalar, vector or float store, a release procedure inspects the destination.
It reads the original binding after the borrow ends and reports success only if all values are intact.
The tests include 15 of 16 bytes, 16 or 31 of 32 bytes, and the largest unsigned index.
For a later failure, the tests require all earlier writes and the original source location.

The [CPU driver](../../../../tests/native/fpasm/cpu.fpas) runs the fixtures in development and release builds.
It compares automatic selection with `FPAS_SIMD=scalar` and `FPAS_SIMD=sse2`. Both forced modes require the baseline.
The release checks inspect the probe, instruction encodings, high registers, spills and `VZEROUPPER` without forcing unsupported instructions.
The automatic loop test checks the same probe with floating-point arithmetic and overflow diagnostics.

The storage test passes a temporary array to a loop without a return edge.
The first out-of-range load must report its source line with the runtime count audit active.
The two-byte test covers a short buffer and the largest unsigned index. Each case must identify the correct byte.
The test also writes to one 256 KiB array 128 times.
It checks that managed and native live bytes return to zero.
For release code, it also checks that the writes allocate less than 4 MiB in total.
A full copy at each call would need more than 32 MiB.

### Check the CPU probe under emulation

On Linux with `qemu-x86_64`, run the same release executable with different CPU features.
The `dispatch` fixture prints the selected rank when you pass `rank`. It also checks the arguments and bit counts.
Use `auto` to exercise the probe. The forced modes must give rank 0 even on `max`.

```sh
bin/fpas build --release tests/native/fixtures/fpasm/dispatch.fpas .temp-data/dispatch
FPAS_SIMD=auto qemu-x86_64 -cpu SandyBridge .temp-data/dispatch rank
FPAS_SIMD=auto qemu-x86_64 -cpu max,-xsave .temp-data/dispatch rank
FPAS_SIMD=auto qemu-x86_64 -cpu max,-fma .temp-data/dispatch rank
FPAS_SIMD=auto qemu-x86_64 -cpu max,-popcnt .temp-data/dispatch rank
FPAS_SIMD=auto qemu-x86_64 -cpu max .temp-data/dispatch rank
FPAS_SIMD=sse2 qemu-x86_64 -cpu max .temp-data/dispatch forced rank
FPAS_SIMD=scalar qemu-x86_64 -cpu max .temp-data/dispatch forced rank
```

| Expected rank | CPU model with QEMU 10.2.1 |
| ---: | --- |
| 0 | `Conroe`, `Nehalem`, `SandyBridge`, `max,-xsave`, `max,-avx`, `max,-avx2` |
| 1 | `max,-fma` |
| 2 | `max,-popcnt`, `max,-abm`, `max,-bmi1,-bmi2` |
| 3 | `max` |

The Linux system library can select instructions that fail with `max,-bmi1` and BMI2 enabled.
For that combination, use `GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX2` for the test process.
This setting limits the system library only. The FPASM probe still selects rank 2.

Run `groups` with the same CPU features and `FPAS_SIMD` setting.
The normal case prints `groups ok`. Use `load`, `store`, `huge` and `tail` to check that each failure prints `prefix intact` before exit.
For `load`, `huge` and `tail`, expect `FP5101` at line 21 of `groups.fpasm` for rank 0 and line 49 for higher ranks.
For `store`, expect lines 23 and 51, respectively. The `stride` case always fails at line 69.
The [native CPU tests](../../../../tests/native/fpasm/cpu.fpas) check these error locations in debug and release builds.

## Compare SDK routines

- The [benchmark tests](../../../../tests/native/fpasm/benchmarks.fpas) check all five byte search checksums and six shared counter implementations.
  For [recursive integers](../cli/benchmarks.md#recursive-fibonacci), they check the results for 30 and 47, register transfers, both guarded calls and the absence of a precomputed result table.
  They check the output of the search, PNG and span benchmarks for both the portable and SDK paths.
  They also build 128 copies of the scalar search and check the loop size, bytes and placement without timing thresholds.
- The [byte search checks](../../../../benchmarks/fpasm/bytescan/checks.fpas) compare portable FPAS, scalar FPASM, SSE2 and the SDK search with identical bytes.
  They cover every position for lengths 0 to 65, repeated matches, a large miss and 512 random inputs with seed `1592594996`.
- The [delimiter test](../../../../tests/native/fpasm/scan.fpas) runs the [same caller](../../../../tests/native/fixtures/fpasm/delimiters.fpas) against the portable unit and [Std.Bytes.Scan](../../std/bytes/scan.md).
  The inputs include repeated delimiters, identical search bytes, the first non-ASCII byte in each lane and starts outside the buffer. Each mode must agree.
- The [library tests](../../../../tests/native/fpasm/library.fpas) compile internal units with local names.
  The [reservation test](../../../../tests/native/fixtures/fpasm/reservations.fpas) checks zero capacity, the signed limit and four workers competing for 257 positions.
  The [PNG caller](../../../../tests/native/fixtures/fpasm/filters.fpas) compares all five filters and checks that bytes outside the row stay unchanged.
  It covers both sides of the 16-byte, 32-byte and 256-byte boundaries.
  The [audio caller](../../../../tests/native/fixtures/fpasm/audio.fpas) checks four PCM widths, shared output arrays, signed zero, gain changes and the clipping count.

See [FPASM benchmarks](fpasm-benchmarks.md) to measure the same workloads.
