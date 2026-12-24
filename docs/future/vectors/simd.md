# Phase 3. Explicit CPU SIMD

Start with the cases that [phase 2](compiler.md) could not optimize.
Choose a case where data rearrangement, conversion or a predictable branch still costs significant time.
If no case qualifies, record the evidence and proceed to the [compute review](compute.md).

## 3.1 Select the smallest useful interface

1. Write a scalar routine for the complete operation, such as a stereo block mix or pixel conversion.
2. Compare automatic optimization with an internal implementation that uses explicit lanes.
3. If one routine covers the need, keep the optimization inside the owning library.
4. Propose `Std.Simd` only if independent callers need the same lane operations and the comparison shows a repeatable gain.
5. Test ordinary records and compiler recognition before considering primitive types.

Use the following candidate shapes to describe the experiments. These labels do not define new FPAS syntax.

| Shape | Initial purpose | Baseline implementation |
| --- | --- | --- |
| `float32x4` | Four samples or four independent coordinates | One packed group where operations permit it |
| `float64x2` | Left and right mixer accumulators | One packed pair |
| `int32x4` | Pixel channels, indices and comparisons | Packed operations where available, scalar checks where required |
| `float32x8` | Larger contiguous blocks | Two groups of four, or one wider group on a supported CPU |

Defer the eight-lane shape until a workload needs that width in its public contract.
Keep CPU feature names out of application code. The same operation must work on every supported x86-64 target.

## 3.2 Define lane behavior

| Operation | Contract to specify and test |
| --- | --- |
| Construct, broadcast and extract | Number lanes from zero in increasing element order. Check the lane index. |
| Load and store | Accept an array and an element index. Check the full range before access. Support unaligned starts. |
| Add, subtract and multiply | Apply scalar checked arithmetic per lane. Report the first failing lane in increasing order. |
| Compare and select | Use one logical condition per lane. Define selection without exposing mask bits. |
| Convert | Specify signedness, rounding, overflow and the result type. Reuse scalar conversion rules. |
| Rearrange | Add only the interleave, deinterleave or shuffle operations the selected workloads use. |

Require full-width operations to stay inside the supplied range. Process tails with a scalar loop.
Check the range without overflowing the index calculation. A failed store must leave the destination unchanged.
Preserve array snapshots, exclusive writes and ordinary borrow checks.
Do not expose raw pointers, register allocation or alignment obligations in the initial API.
Defer horizontal reductions until their evaluation order has a separate specification.

## 3.3 Test the audio case

Use the [mixer](../../pascal/std/audio/mixer.md) as the first candidate if profiling identifies sample arithmetic.
The source pages hold `float32` samples. Preserve the `float64` accumulation and the order of voices.

1. Start with stereo, equal sample rates, unit playback speed, an integral source position and constant gains.
2. Bound each run by the output block, available source page, loop boundary and next control change.
3. Load adjacent samples. Widen them before arithmetic. Apply pan and level in the same order as the scalar mixer.
4. Resume the scalar path at each unsupported boundary. Advance source and output positions exactly once.
5. Test mono input, partial pages, wraparound, gain ramps, resampling, clipping, starvation and stop commands.
6. Compare every output sample, completion event, active voice and source position after each block.
7. Repeat the [offline and device measurements](../../pascal/std/audio/benchmark.md). Check for new allocations inside the render loop.

Keep the real-time path free of GPU waits. Do not change the resampling algorithm during this comparison.

## 3.4 Test a second caller

Select one measured image conversion or batch of particle coordinates.
Use the same load, rearrangement and store contracts without adding application-specific primitives.
Check exact channel order, alpha, row padding, partial rows and offset slices for image data.
For particles, compare each coordinate with the scalar update and preserve particle order.
Include conversion and copying in the [timed workload](measurements.md).

## 3.5 Decide what to publish

- If automatic code matches the explicit version within noise, omit the explicit API.
- If only one caller benefits, retain the smallest internal operation that passes the checks.
- If multiple callers benefit, publish the measured subset with portable scalar behavior and SDK tests.
- If records impose a measured cost that the backend cannot remove, document a separate primitive type proposal.

That proposal must cover type identity, literals, overload resolution, storage, calls, arrays, reflection, debugging and C interoperability.
List the required changes to the bootstrap parser, semantic driver, caches, IR verifier, runtime, formatter and documentation.
Obtain explicit user approval before changing syntax. A decision to defer primitive types leaves phase 4 independent.

## Outcome

Phase 3 is complete and verified on x86-64 Windows and Linux (WSL2).
Fixing the shared-root COW bottleneck and adding the stereo unit-rate widening block fast path in `Std.Audio.Mixer.Render.Mix` achieved a 19.7×–44.6× offline mixer speedup, 6.0× simulated playback speedup and 7.03× stereo render speedup with bit-for-bit identical output and zero extra allocations.
Automatic SSE2/AVX2 outperformed explicit `Float64x2`/`Float32x4` record wrappers by 18×–105× on both stereo mixing and particle integration.
Accordingly, the internal stereo fast path is retained, public `Std.Simd` is omitted and primitive SIMD types are deferred.
See [results.md](results.md).
