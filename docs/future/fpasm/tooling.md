# Tooling, documentation, and SDK adoption

This plan defines how to evaluate the [FPASM proposal](README.md).
Keep the first byte search experiment outside the SDK.
Decide on SDK adoption only after the correctness and performance comparisons.

## Measure safe intrinsics in phase 0

Use the existing [`math` workload](../../../benchmarks/std/math/math.fpas).
It calls `RotateLeft`, `ReverseBytes`, `CountOnes`, `LeadingZeros`, `TrailingZeros` and `WrappingAdd` on `uint64` values.
Run the [benchmark comparison](../../pascal/program-structure/cli/benchmarks.md#comparing-compilers) with `--only math`, `--baseline` and `--compiler`.

1. Use the same workload, portable routine bodies and release settings for both compilers.
2. Verify identical checksums. Compare unprofiled runs in alternating order after warmup.
3. Report median run time, median absolute deviation and pair wins for each operating system.
4. Report compilation time and memory use separately. Inspect generated code for the [expected instructions](backend.md#bit-operation-encodings).

The workload covers only part of phase 0.
Test narrow widths, zero inputs, large rotation distances, wrapping subtraction and multiplication separately.
Compare portable and optimized results before attributing a speedup to an intrinsic.

The [`crypto` workload](../../../benchmarks/std/crypto/crypto.fpas) measures SHA-256 and HMAC together.
[Runtime digests](../../pascal/program-structure/runtime/runtime-support.md#content-digests) normally use BCrypt on Windows and AF_ALG on Linux.
A SHA-256 timing alone cannot establish that the compiler optimized a bit operation.

## Establish the scalar reference in phase 1

Give the [portable and scalar units](README.md#portable-fallback-pattern) identical `IndexOfByte` signatures.
Use the same inputs and expected indices on both platforms.
Add differential tests before timing either implementation.
Use separate write tests for aliasing and copy-on-write because byte search only reads its input.

## Compare byte searches in phase 2

Add the [checked SSE2 kernel](language.md#byte-search) to the same experiment.
The existing [`byte-search` case](../../../benchmarks/std/text/search.fpas) checks membership.
The proposed comparison needs the exact first index, including `-1` for a miss.

### Correctness

Compare all three results on each input.
Keep the expected index independent of the kernels under test.

| Input | Check |
| --- | --- |
| Empty array and one byte | Empty input returns `-1`. A single match returns 0. |
| Lengths 15, 16, 17, 31, 32 and 33 | Cover scalar tails, exact groups and transitions between groups. |
| Repeated matches at indices 15 and 16 | Return 15 even when the next group starts with a match. |
| Every possible lane and each tail position | Return the first matching index. Include search bytes 0 and 255. |
| Large buffers with no match | Return `-1` without reading past the end. |
| Random bytes with a recorded seed | Preserve the first failing input for reproduction. |

Exercise unaligned vector accesses separately with a checked load at an offset inside a larger array.
Verify the [native bounds and register tests](backend.md#verification-tests) on Windows and Linux.

### Timing and decision

1. Build all three units with the same compiler and `--release`.
   Inspect the emitted code to confirm that the scalar loop stays scalar and the SSE2 loop uses packed bytes.
2. Prepare inputs outside the timed section. Use the same data and number of searches for each implementation.
3. Call each unit directly. Alternate the order and consume each result in a checksum.
4. Measure short and large inputs separately. Separate early matches, late matches and misses.
5. Report median time per search and median absolute deviation for each input group and platform.
   For full scans, also report bytes searched per second.

Compare SSE2 with scalar FPASM to measure the effect of vectorization.
Compare SSE2 with portable FPAS to decide whether to adopt the kernel.
If the gain is within run-to-run variation, keep the portable version.
If short inputs regress, report the cost and measure any proposed size threshold before adopting it.

## CLI integration

### Canonical formatter (`fpas fmt`)

In phase 1, extend [source selection](../../../src/fpas/compiler/compiler/cli/format/sources.fpas) and [format checks](../../../src/fpas/compiler/compiler/cli/format/check.fpas) to include `.fpasm` files.
Cover single files, directories, projects and workspaces.

- Follow FPAS rules for unit headings, annotations and signatures.
- Indent `block` labels by two spaces and instructions and terminators by four spaces.
- Keep one instruction per line. Preserve `#if` directives and `//` comments.
- Verify that a second formatting pass makes no change. Include each new operation in formatter tests.

### Documentation and source queries (`fpas doc` and `fpas query`)

Resolve cross-unit definitions during phase 1.
Before the SDK adopts a kernel, verify the following behavior.

- [`fpas doc`](../../../src/fpas/compiler/compiler/cli/docs/catalog.fpas) lists public routines and their leading comments in lookup and search results.
- `fpas query definition` and `fpas query refs` connect `.fpas` callers with `.fpasm` declarations.
- When variants exist, the reference lists one routine with all supported feature sets.
- When unchecked access exists, the reference identifies it even when a helper performs the access.

## Documentation deliverables

Document each implemented feature with its phase. Follow `fpas-docs-ste` and link each source to its owning page in both directions.

| Page | Content |
| --- | --- |
| [Std.Math.Bits](../../pascal/std/math/bits.md) and [Std.Math.Integer](../../pascal/std/math/integer.md) | Supported widths, portable results and release intrinsics |
| `docs/pascal/program-structure/compiler/fpasm.md` | Grammar, signatures, checked spans, memory and float rules, instructions and diagnostics |
| `docs/pascal/agents/fpasm.md` | A portable caller, checked byte search, expected results and common fixes |
| [Grammar](../../specs/grammar.ebnf) | Implemented `.fpasm` syntax |
| [Compiler source map](../../pascal/program-structure/build/compiler-source.md) and [native backend](../../pascal/program-structure/compiler/native-backend.md) | Links to the exact frontend, lowering, SSA and backend files |

## SDK candidates

Profile each candidate in its actual caller. Keep the portable unit and add a differential test in `tests/native/` for each adopted kernel.
Require the same results, including the first matching index, stored bytes and observable errors.
When variants exist, test every supported dispatch path and the baseline.

| Candidate | Decision |
| --- | --- |
| Byte search | Consider adoption after the phase 2 comparison. Check the effect on a real caller such as a line splitter. |
| [PNG row reconstruction](../../../src/fpas/std/graphics/png/rows.fpas) | Measure each filter separately. `Up` reads the prior row. `Sub`, `Average` and `Paeth` depend on reconstructed bytes in the same row. |
| PCM mixing | Measure saturation and integer conversion after checking what the [loop vectorizer](../../pascal/program-structure/compiler/native-vector-loops.md) can handle. |
| Worker synchronization | Require [worker measurements](../runtime-gaps.md#deferred-execution-features) and the [shared-storage design](language.md#atomic-memory) before considering atomics. |

Evaluate PNG and audio independently after the SSE2 byte search experiment.
