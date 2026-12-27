# Std.Math.Transforms

Import `Std.Math.Transforms` as `Transforms`.
The unit provides exact direct discrete Fourier transforms (DFT) and radix-2 Cooley-Tukey fast Fourier transforms (FFT) over split-component `float64` complex buffers.
Use [`Std.Signal`](../signal.md) for windowing, physical frequency bins, decibel conversion, and streaming filters.

```pascal run
program TransformsPageDemo;

uses Std.Console as Console;
uses Std.Math as Math;
uses Std.Math.Transforms as Transforms;

begin
  const Samples: array of float64 := [1.0, 0.0, -1.0, 0.0, 1.0, 0.0, -1.0, 0.0];
  const Plan: Transforms.FftPlan := Transforms.FftPlan.Create(8).Unwrap();
  const TimeBuf: Transforms.ComplexBuffer := Transforms.ComplexBuffer.FromReal(Samples).Unwrap();
  var Spectrum: Transforms.ComplexBuffer := Transforms.ComplexBuffer.Zero(8).Unwrap();
  discard Transforms.ExecuteReal(Plan, Samples, var Spectrum).Unwrap();

  const EnergyT: float64 := Transforms.EnergyTime(TimeBuf).Unwrap();
  const EnergyF: float64 := Transforms.EnergyFrequency(Spectrum).Unwrap();
  const NyquistRatio: float64 := Transforms.BinFrequencyRatio(4, 8).Unwrap();
  const NegRatio: float64 := Transforms.BinFrequencyRatio(6, 8).Unwrap();

  var Recovered: Transforms.ComplexBuffer := Transforms.ComplexBuffer.Zero(8).Unwrap();
  discard Transforms.Execute(Plan, Transforms.Direction.Inverse, Spectrum, var Recovered).Unwrap();
  const RoundTripErr: float64 := Math.Abs(Recovered.Real[0] - Samples[0]);

  const OddDft: Transforms.ComplexBuffer := Transforms.DirectRealAlloc(
    [1.0, 0.0, 0.0, 0.0, 0.0]
  ).Unwrap();
  const NonPow2Ok: boolean := not Transforms.FftPlan.Create(6).IsOk();

  Console.WriteLn($"parseval: time={EnergyT:F1} freq={EnergyF:F1}");
  Console.WriteLn(
    $"bins: nyquist={NyquistRatio:F2} neg6={NegRatio:F2} is_nyq={Transforms.IsNyquistBin(4, 8)} is_neg={Transforms.IsNegativeBin(6, 8)}"
  );
  Console.WriteLn(
    $"roundtrip_err={RoundTripErr:E2} dft5_dc={OddDft.Real[0]:F1} reject6={NonPow2Ok}"
  );
end;

end program;

```

```text stdout
parseval: time=4.0 freq=4.0
bins: nyquist=0.50 neg6=-0.25 is_nyq=true is_neg=true
roundtrip_err=0.00E+0 dft5_dc=1.0 reject6=true
```

## Transform convention and Parseval energy

`Direction` selects the phase sign and normalization factor:

| `Direction` variant | Formula | Scaling |
| --- | --- | --- |
| `Direction.Forward` | `X[k] = sum_{n=0}^{N-1} x[n] * exp(-i * 2 * pi * k * n / N)` | Unit (`1.0`) |
| `Direction.Inverse` | `x[n] = (1 / N) * sum_{k=0}^{N-1} X[k] * exp(+i * 2 * pi * k * n / N)` | `1 / N` |

The forward transform uses a negative phase exponent (`exp(-i * 2 * pi * k * n / N)`).
The inverse transform uses a positive phase exponent and scales every output sample by `1 / N`.
With this convention, Parseval's theorem holds directly between `EnergyTime` and `EnergyFrequency`:

- `EnergyTime(Data)` computes `sum(r^2 + i^2)`.
- `EnergyFrequency(Spectrum)` computes `(1 / N) * sum(r^2 + i^2)`.

## Bin order

Bins follow standard DFT order over indices `0 .. N - 1`:

| Index range | Frequency meaning | `BinFrequencyRatio` |
| --- | --- | --- |
| `0` | DC component | `0.0` |
| `1 .. (N div 2) - 1` | Positive frequencies | `k / N` |
| `N div 2` (even `N` only) | Nyquist frequency | `0.5` |
| `k > N div 2` | Negative frequencies | `(k - N) / N` |

- `BinFrequencyRatio(Bin, Length)` returns a signed normalized ratio in `[-0.5, 0.5]`.
- `IsNyquistBin(Bin, Length)` returns `true` only when `Length` is positive and even and `Bin = Length div 2`.
- `IsNegativeBin(Bin, Length)` returns `true` when `Length > 1`, `Bin > Length div 2`, and `Bin < Length`.

## Direct DFT and radix-2 FFT

Use direct routines for arbitrary lengths, including odd or prime lengths.
Use `FftPlan` for repeated transforms at a fixed positive power-of-two length.

| Routine or type | Supported lengths | Allocation behavior |
| --- | --- | --- |
| `DirectComplex`, `DirectReal` | Any `Length >= 1` | Zero heap allocations |
| `DirectComplexInPlace` | Any `Length >= 1` | Zero heap allocations; uses caller `Scratch` |
| `DirectComplexAlloc`, `DirectRealAlloc` | Any `Length >= 1` | Allocates output `ComplexBuffer` |
| `FftPlan.Create(Length)` | Positive powers of two up to `268435456` | Precomputes bit-reversal and twiddle tables |
| `ExecuteInPlace`, `Execute`, `ExecuteReal` | Matches `Plan.Length()` | Zero heap allocations |
| `ExecuteAlloc`, `ExecuteRealAlloc`, `FftValues` | Matches `Plan.Length()` | Allocates output buffer or array |

- `IsPowerOfTwo(Length)` returns `true` for positive integer powers of two.
- `FftPlan.Create(0)` returns `TransformError.EmptyInput`.
- `FftPlan.Create(Length)` returns `TransformError.NonPowerOfTwo(Length)` for negative values or non-powers-of-two.
- `FftPlan.Create(Length)` returns `TransformError.OutOfRange` when `Length` exceeds `268435456`.
- `Plan.ScratchBytes()` returns `Plan.Length() * 16`, the minimum payload size for a reusable `ComplexBuffer`.

## Buffers, overlap, and complex interop

`ComplexBuffer` stores separate `Real` and `Imaginary` arrays of equal length to avoid per-element boxing.
Constructors `Zero`, `FromArrays`, `FromReal`, and `FromValues` reject empty, mismatched, oversized, or non-finite inputs.

Because FPAS forbids `var Self` on instance methods, mutating helpers on `ComplexBuffer` are static:

- Call `ComplexBuffer.Set(var Target, Index, Item)` to replace one element.
- Call `ComplexBuffer.Clear(var Target)` to zero both arrays without allocating.
- Call `Buffer.Length()`, `Buffer.IsValid()`, `Buffer.Get(Index)`, and `Buffer.ToValues()` as instance methods.

Pass distinct buffers when calling `Execute`, `ExecuteReal`, `DirectComplex`, or `DirectReal`.
To transform a buffer in place:

- Call `ExecuteInPlace(Plan, Dir, var Data)` for radix-2 FFTs with no scratch buffer.
- Call `DirectComplexInPlace(Dir, var Data, var Scratch)` for direct DFTs with a distinct `Scratch` buffer of the same length.

`ComplexBuffer` interoperates with [`Std.Math.Complex`](complex.md) through `ComplexBuffer.FromValues`, `Buffer.ToValues`, `Buffer.Get`, `ComplexBuffer.Set`, and `FftValues`.
`FftValues` copies the input array into a `ComplexBuffer`, runs `ExecuteInPlace`, and returns a new `array of Complex.Value`.

## Errors

| `TransformError` variant | Meaning |
| --- | --- |
| `EmptyInput` | Input buffer, array, or requested transform length was zero |
| `NonPowerOfTwo(Length)` | `FftPlan.Create` received a negative length or a non-power-of-two |
| `LengthMismatch(Expected, Actual)` | Buffer or array length did not match the expected length |
| `InvalidBin(Bin, Length)` | Bin index fell outside `0 .. Length - 1` |
| `OutOfRange` | Length was negative or exceeded `268435456`, or an input was non-finite |

## Source

- [Transform model](../../../../src/fpas/std/math/transforms/model.fpas)
- [Direct DFT and FFT](../../../../src/fpas/std/math/transforms/fft.fpas)
- [Public facade](../../../../src/fpas/std/math/transforms.fpas)
- [Unit tests](../../../../tests/fpas/std/math/transforms.fpas)
