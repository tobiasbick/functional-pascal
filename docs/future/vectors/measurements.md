# Reference measurements and acceptance criteria

Use this procedure before [phase 1](math.md) and at each decision in the [work order](README.md).
The proposed counts and thresholds below are experiment settings. They do not predict a speedup.

## Preserve the reference

1. Record the revision, build mode, target, compiler options and workload parameters.
2. Record the CPU model, enabled instruction sets, power settings and available memory.
3. For device tests, record the GPU, driver, presentation mode or audio endpoint configuration.
4. Build the unchanged release version from source. Keep its executable and inputs under `.temp-data/`.
5. Run correctness checks before timing. Save deterministic output fixtures or a reproducible input generator.
6. Profile CPU time and allocations in separate runs. Inspect generated machine code for the most expensive loops.
7. Identify the work that limits throughput or latency. Estimate its share of total time before choosing an optimization.

Use native Windows tools on Windows. Use Linux tools and a Linux filesystem on Linux or WSL.
Identify virtual devices in the report. Repeat hardware claims on the intended physical device.
Keep local paths, device identifiers and raw logs out of the report.

## Existing workloads

| Workload | Cases | Report |
| --- | --- | --- |
| [Offline mixer](../../pascal/std/audio/benchmark.md#measure-block-time) | One effect, 32 effects with two feeds, 64 effects | Median, p99, maximum block time, late blocks, clipping and starvation |
| [Playback](../../pascal/std/audio/benchmark.md#measure-playback) | Simulated session, then short and steady device runs | Mixer time, worker CPU time, late calls, starved frames, underruns and peak memory |
| [Sprite submission](../../pascal/std/graphics/benchmark.md) | 1, 1000 and 10000 sprites, one atlas and alternating textures, reference draw path | Thread time, work, waits, draw count, upload bytes and peak memory |

Keep each benchmark's warm-up and sampling rules. At 48000 Hz, 256 frames span about 5.33 ms.
An offline deadline miss does not establish a device underrun. Check both counters.
Compare complete sample blocks with the reference in a separate test. The benchmark checksum covers only selected samples.
Check the [conversion artifacts](../../pascal/std/audio/benchmark.md#measure-conversion-artifacts) after any resampling change.

The sprite benchmark measures host work and waits. Add device timestamps in phase 4 where the queue supports them.
Keep [pixel comparisons](../../pascal/std/graphics/testing.md#compare-vulkan-pixels) independent of frame time.

## Add focused workloads during implementation

| Phase | Experiment | Variables to isolate |
| --- | --- | --- |
| 1 | Transform points, compute dot products and normalize vectors | One value, 256 values and 65536 values. Separate construction from repeated use. |
| 2 | Scale and add arrays, transform positions, mix stereo at equal sample rates | Scalar, compact storage, automatic SSE2 and optional AVX2. Change one factor per run. |
| 3 | Interleave channels or convert pixels with explicit lanes | Compare the best automatic path with explicit operations on identical buffers. |
| 4 | Advance and draw particles with a fixed seed and time step | Compare CPU update plus upload, GPU update plus readback and GPU update with direct drawing. |

For CPU loops, include zero length, one element, exact multiples of the lane count and both adjacent lengths.
Vary the starting offset. Include inputs larger than the last-level cache.
For GPU runs, start with 1024, 16384 and 262144 particles. Refine the range near the crossover.
Report first-use costs separately from repeated execution.

## Compare results

1. Select the primary metric before each experiment. Use mixer p99 for audio and complete frame time for particles.
2. Measure at least ten pairs of unchanged runs to estimate variation.
3. Alternate reference and candidate runs. Reverse the starting order for each pair.
4. Collect at least ten pairs in fresh processes under the same conditions. Exclude profiling from timed runs.
5. Report raw units, median paired change and spread. Repeat noisy comparisons in a second session.
6. Measure build time, executable size, peak resident memory and allocation count separately from execution time.

For a lower-is-better metric, compute each paired improvement as `(reference - candidate) / reference`.
Use absolute differences for counts or a zero reference.
For relative changes, use the 95th percentile of absolute relative changes between unchanged runs as the noise estimate.
For absolute changes, use the same percentile of absolute differences.

## Decision

- Reject any unexplained output difference, diagnostic change, out-of-bounds access or additional audio underrun.
- Retain an optimization when its median improvement exceeds measured noise in two sessions on the target path.
- Investigate regressions beyond noise in other workloads. Narrow the optimization or defer it if the regression persists.
- Report the smallest workload that benefits. Keep the simpler path below that size when dispatch costs dominate.
- If only a focused loop improves, record the result and defer the public performance claim.
- Mark missing device measurements as open. Do not infer physical performance from a software renderer or simulated session.

For each comparison, record the hypothesis, inputs, selected path, correctness result, reference value, candidate value and decision.
Use the last accepted version as the next reference. Retain the initial baseline for the final comparison.

## Recorded results

See [results.md](results.md) for all x86-64 Windows baseline and final comparisons, noise (MAD) estimates, speedups, crossover measurements and explicitly marked open targets (Linux x86-64, physical audio endpoint and Vulkan validation layers).
