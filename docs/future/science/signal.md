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
