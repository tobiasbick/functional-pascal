# Phase 8. Transforms and signal processing

Use [Std.Math.Complex](../../pascal/std/math/complex.md) for complex reference values.
Keep mathematical transforms independent of audio devices. Use [Std.Audio](../../pascal/std/audio.md) for integration tests.

## 8.1 Define the Fourier transform

1. Propose `Std.Math.Transforms` for direct and fast Fourier transforms.
2. Use a negative phase for the forward transform. Scale the inverse by the reciprocal of the sample count.
3. Document bin order, interpretation of negative frequencies and the Nyquist bin for even lengths.
4. Implement a direct scalar transform for small reference cases. Check it against analytic results.
5. Add a radix-2 fast Fourier transform (FFT) for positive powers of two. Report unsupported lengths explicitly.
6. Define buffer ownership, allowed overlap, transform direction and reusable storage for coefficients and scratch space.
7. Test a real-input path against the complex reference before adding any compact spectrum representation.

Check an impulse, a constant sequence, alternating signs and a sinusoid centered on a bin.
Test a single sample, zero length, invalid sizes and an inverse round trip.
Compare energy in both domains with the selected normalization. Measure error as the length increases.

## 8.2 Analyze samples

Propose `Std.Signal` for operations on sampled sequences.
Require an explicit sample rate. Specify channel order, frame count, time origin and partial block behavior.
Use [frequency and duration](units.md) when a caller relates a bin to a physical signal.

- Provide rectangular and Hann windows. Document the endpoint convention and amplitude correction.
- Separate peak amplitude, root mean square, power and spectral density. State the reference for each decibel scale.
- Define the result for zero amplitude without requiring a non-finite FPAS value.
- At 48000 samples per second and 1024 samples, verify that a 1500 Hz tone occupies bin 32 and its conjugate.
- Shift the tone between bins. Compare spectral leakage under both windows at the same input amplitude.

## 8.3 Process a stream

1. Start with finite impulse response convolution. Compare streaming output with direct convolution over the complete input.
2. Add one second-order recursive filter. Document coefficient order, feedback signs and stability requirements.
3. Give each channel separate state. Specify reset, startup, final flush and output latency.
4. Test one large block, single frames and irregular partitions of the same input. Compare samples and final state.
5. Evaluate resampling as a separate task. Use the existing [conversion measurements](../../pascal/std/audio/benchmark.md#measure-conversion-artifacts).

## 8.4 Acceptance

Measure setup time, throughput, peak scratch space and steady-state allocations independently.
Prepare plans and buffers before real-time processing. Require no new per-block allocation from the streaming routines.
Run the [mixer and playback checks](../../pascal/std/audio/benchmark.md) before integrating a filter into an audio path.
Report p99 block time, late calls and device underruns separately.

Check expensive loops under [automatic SIMD](../../pascal/program-structure/compiler/native-vector-loops.md) before proposing explicit lane operations.
Keep the real-time path independent of GPU completion. Evaluate offline batch processing against [internal Vulkan compute](../../pascal/std/graphics/vulkan/compute.md) only after profiling.

## 8.5 Measurements and verification (Windows x86-64)

### Implementation and tests

Phase 8 delivers two public units:

- [Std.Math.Transforms](../../pascal/std/math/transforms.md) with internal units `Std.Math.Transforms.Model` and `Std.Math.Transforms.Fft`.
- [Std.Signal](../../pascal/std/signal.md) with internal units `Std.Signal.Model`, `Std.Signal.Analysis`, `Std.Signal.Fir`, and `Std.Signal.Biquad`.

Verification covers unit tests, native integration tests, and one portable example:

- `math-tests`: 91/91 passed, including 7 `Std.Math.Transforms` tests.
- `signal-tests`: 10/10 passed, including `Std.Audio` stereo 256-frame tone mixing, Biquad filtering, and FFT bin 32 checks.
- `Tests.Native.Units.Signal`: 2/2 passed.
- [spectrum_filter.fpas](../../../examples/std/signal/spectrum_filter.fpas): `rect = -22.61 dB` and `hann = -60.86 dB` spectral leakage, with `max_diff = 0.0` for streaming stereo equivalence.

### Optimization study

The optimization study used the same workload on both revisions:
`FftIters=30`, `WindowIters=50`, `FirBlocks=25`, `BiquadBlocks=1000`, `checksum=541108`.

| Metric | Before | After | Speedup |
| --- | --- | --- | --- |
| Total (unprofiled) | 215.08 ms | 25.91 ms | 8.30x |
| Total (profiled) | 579.2 ms | 34.27 ms | 16.90x |
| FFT | 66.92 ms | 4.42 ms | 15.13x |
| Window and analysis | 55.72 ms | 5.81 ms | 9.59x |
| FIR | 80.19 ms (`median 3.20 ms`, `late 25/25`, initial probe `7.35 ms`) | 3.62 ms (`median 144.1 µs`, `late = 0`) | 22.15x |
| Biquad | 12.25 ms | 12.05 ms | 1.02x |

Changes moved arrays out of `var` records into local `var` bindings, inlined butterfly loops, and inlined bounds checks.
`CheckedSampleCount` allocations dropped from 1,000 to 0.

Compiler and runtime findings for Phase 12:

- Fast native array indexing triggers on local `var` arrays. That path runs 26.9x faster than `var` array parameters or record fields.
- Moving an array out of a `var` record (`Data.Real := []`) causes a copy-on-write clone on calls 2 through N.
- Streaming routines that return `result` box `88 B` per block. Strict zero-allocation hard real-time guarantees require compiler or runtime changes.

### Tuned benchmark

The Windows x86-64 benchmark ([signal.fpas](../../../benchmarks/std/signal/signal.fpas)) runs two modes:

- `--quick`: `checksum=539479` in `2.09 ms`.
- Full: `checksum=541323` with 1000 FFT round-trips, 1000 window and analysis passes, 301 64-tap stereo FIR blocks, and 1000 stereo `float32` Biquad blocks.

Full-run results:

- Setup: `0.16 ms`, `54,816 B` scratch (`16,384 B` FFT plan scratch).
- Five-pair median: default SIMD `331.56 ms` vs `FPAS_SIMD=scalar` `331.09 ms` (`0.9986x`, scalar-dominated).
- `fft_1024_roundtrip`: `153.0 ms` (Parseval relative error `1.24e-15`, round-trip max error `5.55e-16`).
- `window_analysis_1024`: `123.0 ms`.
- `fir_64tap_stereo_256`: `42.4 ms` (`median 139.8 µs`, `p99 148.8 µs`, `max 176.7 µs`, `late = 0/301`).
- `biquad_stereo_256`: `11.9 ms` (`median 11.5 µs`, `p99 13.9 µs`, `max 30.8 µs`, `late = 0/1000`).
- Profiled run: `1.67%` ARC, `0` `arcSettles`, `0` leaked bytes.

### Existing Std.Audio baseline checks

- Offline mixer ([mixer.fpasproj](../../../benchmarks/std/audio/mixer.fpasproj)):
  - Conversion artifacts: `12000 Hz @ 44.1 kHz` retained `0.7789` with folded image `0.1088`; `30000 Hz @ 96 kHz` aliased `18000 Hz` at `1.0000`.
  - `clips=32 feeds=2`: `median 961 µs`, `p99 1.87 ms`, `over=1`.
  - `clips=64`: `median 1.86 ms`, `p99 2.61 ms`, `over=1`.
- Simulated playback ([playback.fpasproj](../../../benchmarks/std/audio/playback.fpasproj), `Harbor Chimes`):
  - `mix median 1.61 ms`, `p99 2.49 ms`, `max 4.53 ms`.
  - `advance median 1.82 ms`, `p99 2.94 ms`.
  - `late = 0`, `starved = 0`.

### Open items

- Linux x86-64 paired measurements.
- Device-mode playback run (`--device` for `underruns`).
- Separate resampling filter evaluation.
- Vulkan compute offline batch comparison.
