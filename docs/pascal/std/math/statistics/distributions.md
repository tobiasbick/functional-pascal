# Std.Math.Statistics.Distributions

Import `Std.Math.Statistics.Distributions` as `Distributions`.
The unit provides `Uniform`, `Normal`, and `Binomial` probability distributions with density or mass functions, direct tail evaluation, and deterministic sampling.
Use [`Std.Math.Statistics`](../statistics.md) for descriptive statistics, regression, and uncertainty propagation.

```pascal run
program DistributionsPageDemo;

uses Std.Console as Console;
uses Std.Math.Random as Random;
uses Std.Math.Statistics.Distributions as Distributions;

begin
  const Unif: Distributions.Uniform := Distributions.Uniform.Create(0.0, 4.0).Unwrap();
  const MiddleHalf: float64 := Unif.Cdf(3.0) - Unif.Cdf(1.0);

  const Norm: Distributions.Normal := Distributions.Normal.Standard();
  const CenterCdf: float64 := Norm.Cdf(0.0);
  const Tail: float64 := Norm.UpperTail(8.0);

  const Binom: Distributions.Binomial := Distributions.Binomial.Create(4, 0.5).Unwrap();
  const Pmf2: float64 := Binom.Pmf(2);

  var RngA: Random.Generator := Random.Seed(17);
  var RngB: Random.Generator := Random.Seed(17);
  const SampleA: int64 := Binom.Sample(var RngA);
  const SampleB: int64 := Binom.Sample(var RngB);

  Console.WriteLn($"uniform_mid={MiddleHalf:F1}");
  Console.WriteLn($"normal_cdf0={CenterCdf:F1} tail8={Tail:E4}");
  Console.WriteLn($"binom_pmf2={Pmf2:F3} sample={SampleA} repeat={SampleA = SampleB}");
end;

end program;

```

```text stdout
uniform_mid=0.5
normal_cdf0=0.5 tail8=6.2210E-16
binom_pmf2=0.375 sample=3 repeat=true
```

## Uniform

`Uniform` models a continuous uniform distribution on the closed interval `[Lower, Upper]`.

| Member | Behavior |
| --- | --- |
| `Uniform.Create(Lower, Upper)` | Validate `Lower < Upper` or return `InvalidBounds(Lower, Upper)` |
| `Lower()`, `Upper()` | Return the interval endpoints |
| `Mean()`, `Variance()` | Return `Lower + 0.5 * (Upper - Lower)` and `(Upper - Lower)^2 / 12` |
| `Pdf(X)` | Return `1 / (Upper - Lower)` on `[Lower, Upper]`, else `0.0` |
| `Cdf(X)` | Return `P(V <= X)` clamped to `[0.0, 1.0]` |
| `UpperTail(X)` | Return `P(V > X)` directly from `Upper - X` without subtracting from `1.0` |
| `Sample(var Rng)` | Draw one deterministic sample from `[Lower, Upper)` |

## Normal

`Normal` models a Gaussian distribution with mean `Mean` and strictly positive standard deviation `StdDev`.

| Member | Behavior |
| --- | --- |
| `Normal.Standard()` | Return the standard normal distribution (`Mean = 0.0`, `StdDev = 1.0`) |
| `Normal.Create(Mean, StdDev)` | Validate `StdDev > 0.0` or return `NonPositiveScale(StdDev)` |
| `Mean()`, `StdDev()`, `Variance()` | Return the distribution parameters and `StdDev^2` |
| `LogPdf(X)`, `Pdf(X)` | Evaluate log-density or density; `Pdf` returns `0.0` when `|Z| > 38.0` |
| `Cdf(X)` | Return `P(V <= X)` using `0.5 * Math.Erfc(-Z / Sqrt2)` for `Z < 0.0` |
| `UpperTail(X)` | Return `P(V > X)` using `0.5 * Math.Erfc(Z / Sqrt2)` for `Z > 0.0` |
| `Sample(var Rng)` | Draw one deterministic sample with the Box-Muller transform |

## Binomial

`Binomial` models the count of successes in `Trials` independent Bernoulli trials with success probability `Probability`.

| Member | Behavior |
| --- | --- |
| `Binomial.Create(Trials, Probability)` | Validate `Trials >= 0` and `Probability` in `[0.0, 1.0]` |
| `Trials()`, `Probability()` | Return the trial count and per-trial success probability |
| `Mean()`, `Variance()` | Return `Trials * p` and `Trials * p * (1 - p)` |
| `LogPmf(Successes)` | Return `Some(ln P(V = Successes))`, or `None` outside support |
| `Pmf(Successes)` | Return `P(V = Successes)`, or `0.0` outside support or when `LogPmf < -745.0` |
| `Cdf(Successes)` | Return `P(V <= Successes)` clamped to `[0.0, 1.0]` |
| `UpperTail(Successes)` | Return `P(V > Successes)` clamped to `[0.0, 1.0]` |
| `Sample(var Rng)` | Sum `Trials` independent Bernoulli draws from `Rng` |

## Errors, tails, and reproducibility

| `DistributionError` variant | Meaning |
| --- | --- |
| `InvalidBounds(Lower, Upper)` | Uniform bounds did not satisfy `Lower < Upper` |
| `NonPositiveScale(Scale)` | Normal standard deviation was not strictly positive |
| `InvalidTrials(Trials)` | Binomial trial count was negative |
| `InvalidProbability(Probability)` | Binomial probability fell outside `[0.0, 1.0]` |

- Use `UpperTail(X)` instead of `1.0 - Cdf(X)` when computing small upper-tail probabilities.
- `Normal.Cdf` and `Normal.UpperTail` call `Math.Erfc` directly in the smaller tail to prevent cancellation.
  Both return `0.5` exactly at `Z = 0.0`.
- `Binomial.LogPmf` computes binomial coefficients with `Math.LogGamma` and `Math.Log1p(-Probability)`.
  This avoids intermediate factorial overflow for large trial counts.
- `Binomial.Cdf` and `Binomial.UpperTail` sum the smaller tail directly with `Std.Math.Numerics.NeumaierAccumulator`.
  They subtract from `1.0` only when evaluating the larger tail.
- Every `Sample` method borrows an explicit [`Std.Math.Random.Generator`](../random.md) with `var Rng`.
  No distribution reads hidden global random state.
  Two generators initialized with the same seed produce identical sample sequences.
- `Binomial.Sample` performs `Trials` draws per call, so its cost grows linearly with `Trials`.

## Source

- [Distributions](../../../../../src/fpas/std/math/statistics/distributions.fpas)
- [Unit tests](../../../../../tests/fpas/std/math/statistics/distributions.fpas)
- [Native tests](../../../../../tests/native/numerics/phase6.fpas)
- [Example](../../../../../examples/std/math/statistics.fpas)
- [Benchmark](../../../../../benchmarks/std/math/statistics.fpas)
