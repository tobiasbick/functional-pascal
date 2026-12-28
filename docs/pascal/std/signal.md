# Std.Signal

Import `Std.Signal` as `Signal`.
The unit provides explicit sample layouts, spectral windows, physical frequency and duration helpers, decibel and power metrics, linear convolution, and stateful multi-channel FIR and biquad filters.
Use [`Std.Math.Transforms`](math/transforms.md) for the underlying DFT and FFT routines.
`Std.Signal` does not open audio devices and interoperates with [`Std.Audio`](audio.md) through `float32` buffers.

```pascal run
program SignalPageDemo;

uses Std.Console as Console;
uses Std.Signal as Signal;
uses Std.Time as Time;
uses Std.Units as Units;

begin
  const Rate: Units.Frequency := Units.Frequency.FromHertz(48000.0);
  const Layout: Signal.SampleLayout := Signal.SampleLayout.Create(
    Rate,
    2,
    Time.FromSeconds(0)
  ).Unwrap();
  const Coherent: float64 := Signal.WindowCoherentGain(Signal.WindowKind.Hann, 64).Unwrap();
  const NoiseGain: float64 := Signal.WindowNoisePowerGain(Signal.WindowKind.Hann, 64).Unwrap();
  const ZeroDb: boolean := Signal.AmplitudeToDecibels(0.0, 1.0).Unwrap() is
    Signal.DecibelValue.ZeroAmplitude;
  const Conv: array of float64 := Signal.DirectConvolveAlloc([1.0, 2.0, 3.0], [1.0, -1.0]).Unwrap();

  const Coeffs: Signal.BiquadCoefficients := Signal.BiquadCoefficients.LowPass(
    Units.Frequency.FromHertz(2000.0),
    Rate,
    0.7071067811865476
  ).Unwrap();
  var Bq: Signal.BiquadFilter := Signal.BiquadFilter.Create(Coeffs, 2).Unwrap();
  var Fir: Signal.FirFilter := Signal.FirFilter.Create([0.5, 0.5], 2).Unwrap();
  var Mid: array of float64 := array.CreateFilled(4, 0.0);
  var Out: array of float64 := array.CreateFilled(4, 0.0);
  var Tail: array of float64 := array.CreateFilled(2, 0.0);
  discard Signal.BiquadFilter.ProcessInterleaved(var Bq, [1.0, 0.0, 0.0, 1.0], 2, var Mid).Unwrap();
  discard Signal.FirFilter.ProcessInterleaved(var Fir, Mid, 2, var Out).Unwrap();
  const Flushed: int64 := Signal.FirFilter.FlushInterleaved(var Fir, var Tail).Unwrap();

  Console.WriteLn($"layout: ch={Layout.Channels} hann_cg={Coherent:F2} hann_npg={NoiseGain:F3}");
  Console.WriteLn($"zero_db={ZeroDb} conv_len={Conv.Length()} bq_stable={Coeffs.IsStable()}");
  Console.WriteLn($"tail_frames={Flushed} latency={Fir.LatencyFrames()}");
end;

end program;

```

```text stdout
layout: ch=2 hann_cg=0.50 hann_npg=0.375
zero_db=true conv_len=4 bq_stable=true
tail_frames=1 latency=0
```

## Sample layout and time helpers

`SampleLayout` stores explicit signal metadata:

- `SampleRate` (`Units.Frequency`): finite and strictly positive sampling rate.
- `Channels` (`int64`): channel count of at least `1`.
- `Order` (`ChannelOrder`): `ChannelOrder.Interleaved` stores sample `(Frame, Channel)` at `Data[Frame * Channels + Channel]`.
- `TimeOrigin` (`Units.Duration`): timestamp assigned to frame zero.

Use `Std.Units` helpers to map between frame counts, timestamps, and physical frequencies:

| Routine | Behavior |
| --- | --- |
| `BlockDuration(FrameCount, SampleRate)` | Convert any nonnegative frame count (including partial blocks) to a nanosecond-rounded `Units.Duration` |
| `FrameTime(FrameIndex, Layout)` | Return `Layout.TimeOrigin` plus the offset of `FrameIndex` |
| `BinSignedFrequencyHertz(Bin, Length, SampleRate)` | Return signed hertz; bins above Nyquist are negative |
| `BinFrequency(Bin, Length, SampleRate)` | Return nonnegative `Units.Frequency` compatible with [`Std.Physics.Acoustics`](physics/domains.md#stdphysicsacoustics) |
| `NearestBin(Target, Length, SampleRate)` | Return the nearest nonnegative bin index in `0 .. (Length div 2)` |

## Windows

`WindowKind` provides `Rectangular` and periodic `Hann` windows:

- `Rectangular`: `w[n] = 1.0` for all `0 <= n < N`.
- `Hann` (periodic): `w[n] = 0.5 * (1 - cos(2 * pi * n / N))` for `N >= 2`, and `1.0` for `N = 1`.
  The periodic endpoint omits the repeated zero at index `N` so DFT bins align cleanly with window cycles.

| Metric | `Rectangular` | Periodic `Hann` |
| --- | --- | --- |
| `WindowCoherentGain` | `1.0` | `1.0` (`N = 1`), `0.5` (`N >= 2`) |
| `WindowNoisePowerGain` | `1.0` | `1.0` (`N = 1`), `0.5` (`N = 2`), `0.375` (`N >= 3`) |

Use `WindowSample` to evaluate one coefficient. Use `FillWindow` to populate a reusable array and `ApplyWindow` to multiply samples by weights.

## Amplitude, power, PSD, and decibels

Time-domain and spectral metrics keep amplitude, RMS, power, and power spectral density separate:

- `MeasureAmplitude(Samples)` returns `AmplitudeMetrics` (`SampleCount`, `PeakAmplitude`, `RmsAmplitude`, `MeanPower`, `PeakDbFs`, and `RmsDbFs`).
  It uses running peak scaling to avoid squaring overflow and underflow.
- `MeasureBin(Spectrum, Bin, SampleRate, Window)` returns `SpectralMetrics`:
  - `Magnitude`: raw complex magnitude `|X[k]|`.
  - `Amplitude`: double-sided window-corrected amplitude `|X[k]| / (N * CoherentGain)`.
  - `Power`: window-corrected bin power `|X[k]|^2 / (N^2 * NoisePowerGain)`.
  - `PowerSpectralDensity`: `|X[k]|^2 / (N * SampleRate * NoisePowerGain)` in `amplitude^2 / Hz`.
  - `MagnitudeDb` and `PowerDb`: decibels relative to `1.0`.

Decibel conversion always takes an explicit positive `Reference`:

- `AmplitudeToDecibels(Amplitude, Reference)` computes `20 * log10(Amplitude / Reference)`.
- `PowerToDecibels(Power, Reference)` computes `10 * log10(Power / Reference)`.
- Both return `DecibelValue.ZeroAmplitude` when the input is `0.0`, avoiding non-finite `-Infinity` or `NaN` values.

## Convolution and streaming FIR filters

`DirectConvolve` and `DirectConvolveAlloc` compute exact linear convolution `Input * Kernel` of length `Input.Length() + Kernel.Length() - 1`.

`FirFilter` stores the value of `Kernel` and a circular delay line for each channel.
Changing the original array does not change the filter.

- `LatencyFrames()` always returns `0`.
- `TailFrames()` returns `max(KernelLength - 1, 0)`.
- `DelaySnapshot(ChannelIndex)` returns `[x[n-1], x[n-2], ..., x[n-(KernelLength - 1)]]`.
- `FirFilter.FlushInterleaved(var Filter, var Output)` feeds `TailFrames()` silent frames to drain the FIR tail.

## Recursive biquad filters

`BiquadCoefficients` stores normalized second-order coefficients (`a0 = 1`) for the difference equation:

```text
y[n] = B0*x[n] + B1*x[n-1] + B2*x[n-2] - A1*y[n-1] - A2*y[n-2]
```

Feedback terms `A1*y[n-1]` and `A2*y[n-2]` are subtracted.
`FromNormalized`, `LowPass`, and `HighPass` reject non-finite values and enforce strict Jury stability:

- `|A2| < 1.0`
- `1.0 + A1 + A2 > 0.0`
- `1.0 - A1 + A2 > 0.0`

`BiquadFilter` uses Transposed Direct Form II with independent per-channel registers (`BiquadState` with `S1` and `S2`):

```text
Y  := B0 * X + S1
S1 := B1 * X - A1 * Y + S2
S2 := B2 * X - A2 * Y
```

- `StateSnapshot(ChannelIndex)` returns one channel's `(S1, S2)` registers without exposing other channels.
- `BiquadFilter.FlushInterleaved(var Filter, FrameCount, var Output)` feeds the requested number of silent frames. A recursive tail has no fixed length.

## Process interleaved blocks

Both filters start with silent delay registers and produce output from the first input frame.
`Reset(var Filter)` clears all channels and restores the initial state.

Use the functions in the first column when a caller can supply invalid data.
They return a `result` with the filter or the number of frames written, or a `SignalError`.
Processing accepts zero frames, partial buffers and in-place input. Each call writes only the requested prefix.
The `float32` paths round output samples to the nearest representable value.
Magnitudes at or below 2⁻¹⁵⁰ round to signed zero. This lets a decay reach silence while
the delay registers retain their `float64` values. Overflow still raises `FP5101`.

| Checked function | Prepared operation | Data |
| --- | --- | --- |
| `Create(Kernel, Channels)` | `Prepare(Kernel, Channels)` | FIR taps, or a stable coefficient record for a biquad |
| `ProcessInterleaved(var Filter, Input, FrameCount, var Output)` | `ProcessBlock(var Filter, Input, FrameCount, var Output)` | `float64` |
| `ProcessInterleaved32(var Filter, Input, FrameCount, var Output)` | `ProcessBlock32(var Filter, Input, FrameCount, var Output)` | `float32` samples with `float64` arithmetic |
| `FlushInterleaved` | `FlushBlock` | Same arguments for each filter as described above, with `float64` output |

### Prepare a stream without per-block allocations

1. Validate the settings before playback. Use positive channel counts and finite, nonempty FIR taps or stable biquad coefficients.
2. Bind `FirFilter.Prepare(Kernel, Channels)` or `BiquadFilter.Prepare(Coeffs, Channels)` directly to a mutable variable.
3. Allocate distinct input and output buffers. Each needs space for `FrameCount * Channels` samples, with a nonnegative frame count.
4. Reserve space for the tail. Warm up each buffer and operation once, then call `Reset` before the first live block.
5. Call the block procedures directly. Keep the filter and output buffers private to the stream.

The prepared procedures enforce their preconditions through contracts. They return no wrapper.
Copying a filter, retaining an output snapshot or processing in place can trigger a copy on the next write.
The checked functions can also allocate a result wrapper.
The [allocation probe](../../../benchmarks/std/signal/blocks.fpas) compares one complete cycle with 64 in a release build.
It covers both sample widths, flush and reset. Measure timing separately with the [signal benchmark](../../../benchmarks/std/signal/signal.fpas).

## Std.Audio interop

`Std.Signal` accepts interleaved `float32` buffers (such as `Std.Audio.Block.Samples`) directly:

- `ExtractChannel` copies one channel from interleaved `float64` data into a supplied buffer.
- `ExtractAudioChannel32` copies one channel from interleaved `float32` data and widens samples to `float64`.

## Errors

| `SignalError` variant | Meaning |
| --- | --- |
| `EmptyInput` | Required sample buffer or filter kernel was empty |
| `InvalidSampleRate` | Sample rate was nonpositive or non-finite |
| `InvalidChannelCount` | Channel count was less than `1` |
| `InvalidFrameCount` | Frame count or frame index was negative |
| `LengthMismatch(Expected, Actual)` | Buffer length was shorter than or differed from `Expected` |
| `InvalidWindowLength` | Window or spectrum length was less than `1` or invalid |
| `InvalidChannelIndex(Channel, Channels)` | Channel index fell outside `0 .. Channels - 1` |
| `InvalidBin(Bin, Length)` | Bin index fell outside `0 .. Length - 1` |
| `UnstableFilter` | Biquad coefficients failed the Jury stability check |
| `TransformFailed(Cause)` | Underlying `Std.Math.Transforms` call failed |
| `OutOfRange` | Input, index, or computed value fell outside valid finite bounds |

## Source

- [Signal model](../../../src/fpas/std/signal/model.fpas)
- [Windowing and analysis](../../../src/fpas/std/signal/analysis.fpas)
- [Convolution and FIR filter](../../../src/fpas/std/signal/fir.fpas)
- [FIR dot product, biquad, sample rounding and delay reset](../../../src/fpas/std/signal/delay.fpasm)
- [Biquad filter](../../../src/fpas/std/signal/biquad.fpas)
- [Public facade](../../../src/fpas/std/signal.fpas)
- [Analysis unit tests](../../../tests/fpas/std/signal/analysis.fpas)
- [Filter unit tests](../../../tests/fpas/std/signal/filters.fpas)
- [Native signal tests](../../../tests/native/units/signal.fpas)
- [Spectrum and filter example](../../../examples/std/signal/spectrum_filter.fpas)
- [Signal benchmark](../../../benchmarks/std/signal/signal.fpas)
- [Streaming allocation probe](../../../benchmarks/std/signal/blocks.fpas)
