# Std.Math.Statistics

Import `Std.Math.Statistics` as `Stats`.
The unit provides descriptive statistics, streaming variance accumulators, quantiles, covariance, Pearson correlation, linear regression, and first-order measurement uncertainty propagation.
Use [`Std.Math.Statistics.Distributions`](statistics/distributions.md) for probability distributions and reproducible sampling.

```pascal run
program StatisticsPageDemo;

uses Std.Console as Console;
uses Std.Math.Linear.Dense as Dense;
uses Std.Math.Statistics as Stats;

begin
  const Values: array of float64 := [1.0, 2.0, 3.0, 4.0];
  const Summary: Stats.Summary := Stats.Summarize(Values).Unwrap();
  const Median: float64 := Stats.Median(Values).Unwrap();
  const SampleVar: float64 := Summary.SampleVariance.Unwrap();

  const Fit: Stats.RegressionResult := Stats.SimpleLinearRegression(
    [0.0, 1.0, 2.0, 3.0],
    [1.0, 2.0, 4.0, 5.0]
  ).Unwrap();

  const Indep: Stats.UncertaintyResult := Stats.PropagateIndependentUncertainty(
    [1.0, 1.0],
    [3.0, 4.0]
  ).Unwrap();
  const DiffSens: Dense.Vector := Dense.Vector.FromArray([1.0, -1.0]).Unwrap();
  const UnitCorr: Dense.Matrix := Dense.Matrix.FromRows([[1.0, 1.0], [1.0, 1.0]]).Unwrap();
  const Cov: Dense.Matrix := Stats.CovarianceFromCorrelations(
    [3.0, 3.0],
    UnitCorr,
    1.0e-12,
    1.0e-12
  ).Unwrap();
  const DiffUnc: Stats.UncertaintyResult := Stats.PropagateUncertainty(
    DiffSens,
    Cov,
    1.0e-12,
    1.0e-12
  ).Unwrap();

  Console.WriteLn(
    $'mean={Summary.Mean:F1} median={Median:F1} pop={Summary.PopulationVariance:F2} samp={SampleVar:F4}'
  );
  Console.WriteLn($'fit={Fit.Intercept:F2}+{Fit.Slope:F2}x r2={Fit.RSquared:F4}');
  Console.WriteLn(
    $'indep_u={Indep.StandardUncertainty:F1} diff_u={DiffUnc.StandardUncertainty:F1}'
  );
end;

end program;

```

```text stdout
mean=2.5 median=2.5 pop=1.25 samp=1.6667
fit=0.90+1.40x r2=0.9800
indep_u=5.0 diff_u=0.0
```

## Descriptive statistics and quantiles

Batch routines compute mean and variance in two compensated passes.
Each pass shifts inputs by the first element or the computed mean and accumulates terms with `Std.Math.Numerics.NeumaierAccumulator`.
Use `RunningStats` for streaming inputs or chunked merges.
`RunningStats.Push` uses Welford's online update.
`RunningStats.PushBatch` applies the same updates in input order. It creates one result record per nonempty block.
`RunningStats.Merge` combines two accumulators with Chan's parallel formula.

| Routine or type | Behavior |
| --- | --- |
| `Mean`, `Minimum`, `Maximum` | Compute shifted Neumaier-compensated mean or extrema |
| `PopulationVariance`, `PopulationStdDev` | Divide squared deviations by `Count` |
| `SampleVariance`, `SampleStdDev` | Divide squared deviations by `Count - 1` |
| `Summarize` | Return `Summary` with count, mean, extrema, and both variances |
| `RunningStats` | Online accumulator with `Empty`, `Push`, `Merge`, `Count`, variances, and `ToSummary` |
| `Quantile`, `Quantiles`, `Median` | Compute Type-7 quantiles without reordering the caller array |
| `QuantileFromSorted`, `MedianFromSorted` | Compute Type-7 quantiles from an ascending array without copying |

- Empty inputs return `StatsError.EmptyInput` from all descriptive and quantile routines.
- For a single observation, population variance and standard deviation return `0.0`.
- For a single observation, `SampleVariance` and `SampleStdDev` return `StatsError.InsufficientSamples(2, 1)`.
- For a single observation, `Summary.SampleVariance` holds `None`.
- Quantiles follow the Type-7 linear interpolation convention at index `p * (N - 1)`.
- Probabilities outside `[0.0, 1.0]` return `StatsError.InvalidProbability`.
- `Quantile`, `Quantiles`, and `Median` preserve the caller array.
  Each call validates inputs and then sorts one copy.
  `Quantiles` sorts once for all requested probabilities.
  Use `QuantileFromSorted` or `MedianFromSorted` to avoid that copy when data is already sorted.

## Covariance, correlation, and regression

| Routine | Behavior |
| --- | --- |
| `PopulationCovariance(X, Y)` | Compute compensated two-pass covariance divided by `N` |
| `SampleCovariance(X, Y)` | Compute compensated two-pass covariance divided by `N - 1` |
| `PearsonCorrelation(X, Y)` | Compute scaled compensated correlation clamped to `[-1.0, 1.0]` |
| `SimpleLinearRegression(X, Y)` | Fit `Y = Intercept + Slope * X` with shifted compensated sums |
| `MultipleLinearRegressionQr(Design, Response)` | Minimize `||Design * Coefficients - Response||_2` with Householder QR |

- Paired routines return `StatsError.LengthMismatch` when array lengths differ.
- `SampleCovariance`, `PearsonCorrelation`, and `SimpleLinearRegression` require at least two observations.
- `PearsonCorrelation` returns `StatsError.ConstantInput` if either series has zero variance.
- `SimpleLinearRegression` returns `StatsError.SingularFit` if `X` is constant or degenerate.
- `SimpleLinearRegression` returns `RegressionResult` with `Residuals`, `ResidualSumOfSquares`, `RSquared`, and `ResidualStdError`.
  `ResidualStdError` is `None` when `Count = 2`.
- `MultipleLinearRegressionQr` delegates factorization to [`Std.Math.Linear.Dense`](linear/dense.md) Householder QR.
  It returns `StatsError.InsufficientSamples` when rows are fewer than columns and `StatsError.SingularFit` when `Design` is rank-deficient.
  `ResidualStdError` is `None` when rows equal columns.

## Measurement uncertainty propagation

First-order uncertainty propagation linearizes a model around its operating point with caller-supplied sensitivity coefficients `s`.
It evaluates combined variance `s^T * Covariance * s` and standard uncertainty `sqrt(Variance)`.
The library operates on dimensionless `float64` values.
Extract canonical values from [`Std.Units`](../units.md) quantities before calling these routines.

| Routine or type | Behavior |
| --- | --- |
| `IndependentCovariance(StandardUncertainties)` | Build a diagonal covariance matrix that makes independence explicit |
| `CovarianceFromCorrelations(U, Corr, SymTol, PsdTol)` | Build and validate `C[i, j] = u_i * u_j * r_ij` |
| `PropagateIndependentUncertainty(S, U)` | Compute the scaled Euclidean norm of `S[i] * U[i]` |
| `PropagateUncertainty(S, Cov, SymTol, PsdTol)` | Validate `Cov` and compute `s^T * Cov * s` with Neumaier compensation |
| `MeasurementInterval` | Store a closed interval `[Lower, Upper]` with `Add`, `Subtract`, and `Scale` |

- `CovarianceFromCorrelations` requires nonnegative uncertainties, nonnegative tolerances, a square unit-diagonal correlation matrix, symmetry within `SymTol`, and positive semidefiniteness.
- `PropagateUncertainty` checks symmetry within `SymTol * MaxEntry` and positive semidefiniteness with complete-diagonal pivoted Cholesky elimination within `PsdTol * MaxEntry`.
- Matrix validation returns `StatsError.NotSquare`, `StatsError.AsymmetricCovariance`, or `StatsError.NotPositiveSemidefinite` when checks fail.
- Prefer `PropagateUncertainty` with an explicit covariance matrix when inputs share a calibration or error source.
- Use `PropagateIndependentUncertainty` or `IndependentCovariance` only when inputs are independent.
- Linear propagation is accurate only when the model is locally linear across the input uncertainties.
  Nonlinear models or large relative uncertainties require higher-order or sampling analysis.
- `MeasurementInterval` represents hard bounds separately from probability distributions.
  It does not infer a uniform, normal, or other distribution from interval endpoints.

## Errors

| `StatsError` variant | Meaning |
| --- | --- |
| `EmptyInput` | Sample array, matrix, or sensitivity vector was empty |
| `InsufficientSamples(Required, Actual)` | Fewer observations than required for the operation |
| `LengthMismatch(Expected, Actual)` | Paired array, response, or matrix dimensions did not match |
| `InvalidProbability(Probability)` | Quantile probability fell outside `[0.0, 1.0]` |
| `InvalidBound(Lower, Upper)` | Inverted interval, negative uncertainty, negative tolerance, or invalid correlation bound |
| `ConstantInput` | Correlation received a zero-variance input series |
| `SingularFit` | Regression input was constant or rank-deficient |
| `NotSquare(Rows, Columns)` | Covariance or correlation matrix was not square |
| `AsymmetricCovariance(Row, Column)` | Matrix failed symmetry validation at `(Row, Column)` |
| `NotPositiveSemidefinite(Step)` | Pivoted Cholesky validation rejected the matrix at `Step` |

## Certified inputs

The [NIST StRD](https://www.itl.nist.gov/div898/strd/univ/univ.html) univariate fixtures use the original observation order.
The [fixture unit](../../../../tests/fpas/std/math/statistics/fixtures.fpas) stores the three NumAcc1 observations directly.
For NumAcc2 through NumAcc4, it expands the first value and 500 alternating low and high pairs.
Compare the independently published mean and sample standard deviation. NIST supplies synthetic public-domain test data.
The following SHA-256 values cover the original files retrieved on 2026-12-28.

| File | SHA-256 |
| --- | --- |
| [NumAcc1](https://www.itl.nist.gov/div898/strd/univ/data/NumAcc1.dat) | `ce7c7a0fc6d7cedd0d5e1f9911afb9337544be6836730beb9968ca0a4571d375` |
| [NumAcc2](https://www.itl.nist.gov/div898/strd/univ/data/NumAcc2.dat) | `5be29522dfbe299541f0ec98ec1c22a51a5587bf06561ba21a92c209fb7ef0f9` |
| [NumAcc3](https://www.itl.nist.gov/div898/strd/univ/data/NumAcc3.dat) | `66df1b96596735936f37fd889e7c1c6ce998eb2b523bfc46c98ec1737e992aec` |
| [NumAcc4](https://www.itl.nist.gov/div898/strd/univ/data/NumAcc4.dat) | `ca310dc767f5130f980f8280bbe69e26ba414a4d85a89fc11b6c767b828e5fe4` |

## Source

- [Public facade](../../../../src/fpas/std/math/statistics.fpas)
- [Statistics model](../../../../src/fpas/std/math/statistics/model.fpas)
- [Descriptive statistics](../../../../src/fpas/std/math/statistics/descriptive.fpas)
- [Regression](../../../../src/fpas/std/math/statistics/regression.fpas)
- [Uncertainty propagation](../../../../src/fpas/std/math/statistics/uncertainty.fpas)
- [Unit tests](../../../../tests/fpas/std/math/statistics.fpas)
- [NIST fixtures](../../../../tests/fpas/std/math/statistics/fixtures.fpas)
- [Native tests](../../../../tests/native/numerics/phase6.fpas)
- [Example](../../../../examples/std/math/statistics.fpas)
- [Benchmark](../../../../benchmarks/std/math/statistics.fpas)
