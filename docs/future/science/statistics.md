# Phase 6. Statistics and probability

Sections 6.1 through 6.3 are implemented in [Std.Math.Statistics](../../pascal/std/math/statistics.md) and [Std.Math.Statistics.Distributions](../../pascal/std/math/statistics/distributions.md).
Use the [summation methods](numerics.md#54-summation-and-special-functions), [dense solvers](algebra.md) and [seeded random samples](../../pascal/std/math/random.md).
Keep statistics independent of physical quantities. Document the scale and meaning of each input in the calling domain.

## 6.1 Descriptive statistics and regression

1. Propose `Std.Math.Statistics` for count, mean, extrema, median, quantiles and variance.
2. Specify the quantile convention, sample and population denominators, empty inputs and single observations.
3. For `[1, 2, 3, 4]`, check mean and median 2.5, population variance 1.25 and sample variance 5/3.
4. Compare a stable streaming accumulator with a compensated two-pass reference. Repeat with a common offset of 10¹².
5. Add covariance, correlation and simple linear regression. Specify how to handle mismatched lengths, constant inputs and singular fits.
6. Compare regression with a QR least-squares solution. Check the intercept, slope and residuals independently.
7. Reproduce selected [NIST statistical reference datasets](https://www.itl.nist.gov/div898/strd/) with [versioned offline fixtures](verification.md#maintain-reference-data).

Measure one pass, repeated batches and any additional memory for sorting or copying. State whether a calculation can reorder its input.

## 6.2 Probability distributions

Propose `Std.Math.Statistics.Distributions` for uniform, normal and binomial distributions.
Specify parameters, support, density or mass, cumulative probability, upper-tail probability and sampling with an explicit generator.

| Distribution | Reference case | Boundary case |
| --- | --- | --- |
| Continuous uniform | Check the probability of the middle half of the interval. | Reject equal or reversed endpoints. |
| Normal | Check symmetry and a standard normal cumulative probability of 0.5 at zero. | Compare the upper tail at eight standard deviations with an independent high-precision value. |
| Binomial | For four trials with probability 0.5, verify probability 6/16 for two successes. | Check zero trials and success probabilities zero and one. |

For small tails, compute the requested probability directly. Set a relative error limit that excludes zero for a representable positive reference.
Use fixed seeds to check reproducibility. Use analytic values to establish correctness independently of sampling.

## 6.3 Propagate measurement uncertainty

Keep measurement intervals, standard uncertainties and [numerical error bounds](verification.md#establish-reference-values) separate.
Start with first-order propagation for a scalar result. Require sensitivities and the input covariance matrix.
Document units, correlations and the range where linearization is adequate. Require an explicit assumption before treating inputs as independent.

- For the sum of two independent measurements with standard uncertainties 3 and 4 in the same unit, verify a standard uncertainty of 5.
- For twice the same measurement with standard uncertainty 3, verify 6. Subtracting the measurement from itself must give zero uncertainty.
- Check covariance dimensions, symmetry and positive semidefiniteness within a stated tolerance. Include perfect correlation and invalid covariance cases.
- Preserve interval inputs separately. Do not infer a probability distribution from interval endpoints.
- Record limitations for nonlinear responses. Apply these rules to [molar masses](chemistry.md#93-molar-mass-and-solutions) with repeated elements.

## 6.4 Measurements and verification (Windows x86-64)

Measured with [statistics.fpas](../../../benchmarks/std/math/statistics.fpas) on `windows-x86_64`.
The uncached `--release --cache-max-mb 0` build took `2379.38 ms` and produced a `924,180`-byte executable.
The `--quick` checksum is `10494897`, and the full checksum is `15010736`.
Both checksums matched the baseline and stayed identical across SIMD and `FPAS_SIMD=scalar`.
Timings report medians from `5` alternating paired runs after warm-up.
End-to-end process medians were `720.65 ms` (SIMD) vs `721.05 ms` (scalar).

### Workload timings and observed errors

Input sizes are `65,536` observations for summary and quantiles, `4,096` for regression, `16,384` for distributions, and `16x16` for uncertainty.

| Operation | Workload | SIMD median (ms) | Scalar median (ms) | Notes and observed error |
| --- | --- | --- | --- | --- |
| `one_pass_streaming` | `8x` | `90.637` | `88.942` | At `1e12` offset: `1.22e-4` mean error, `1.15e-5` variance error |
| `two_pass_compensated` | `8x` | `73.267` | `73.117` | Faster than streaming; `0.0` error at `1e12` offset |
| `quantiles_unsorted` | `16x`, 5 quantiles | `124.470` | `123.691` | Input is not reordered; each sort allocates `2` buffers (`1,048,736 B`, `2x` `524,288 B` input) |
| `quantiles_sorted` | `16x`, 5 quantiles | `0.044` | `0.043` | `~2,830x` faster on pre-sorted input; `0` sort or copy allocations |
| `regression_simple` | `16x` | `21.089` | `21.029` | Matches QR within `6.04e-14` |
| `regression_qr` | `16x` | `22.020` | `22.317` | Max diff `6.04e-14` vs simple linear regression |
| `distributions_tails_sample` | `4x` | `330.722` | `333.588` | Down from `2207.032 ms` (`6.67x` faster) after removing `NextUInt64` allocations |
| `uncertainty_propagate` | `512x` | `21.941` | `21.880` | Error `0.0` vs independent reference |

### Improvements from Phase 6 fixes

- `Std.Math.Random.NextUInt64` ([random.fpas](../../../src/fpas/std/math/random.fpas)) replaced `uint128` arithmetic and record re-allocation with wrapping 64-bit helpers and in-place counter updates.
  Allocations dropped from `19,595,264` (`13` per call) to `0` across `1,507,328` calls.
  End-to-end SIMD median time dropped from `2626.03 ms` to `720.65 ms` (`3.64x` faster).
  `distributions_tails_sample` dropped from `2207.032 ms` to `330.722 ms` (`6.67x` faster).
- `SimpleLinearRegression` ([regression.fpas](../../../src/fpas/std/math/statistics/regression.fpas)) now computes centered residuals `(Y[I] - MeanY) - Slope * (X[I] - MeanX)`.
  The `1e9`-offset orthogonality test ([statistics.fpas](../../../tests/fpas/std/math/statistics.fpas)) now matches unshifted and centered QR fits within `1e-11`.

### Reference accuracy

- Offline NIST StRD `NumAcc1`..`NumAcc4` ([fixtures.fpas](../../../tests/fpas/std/math/statistics/fixtures.fpas), edition `NIST-StRD-Univariate-v1`): `NumAcc1` error is `0.0`; `NumAcc4` two-pass stddev relative error is `5.59e-9` (exact IEEE-754 `float64` literal quantization floor).
- `Normal.Standard().UpperTail(8.0)`: relative error `1.43e-15` vs Laplace continued fraction (`5.55e-15` vs certified `6.220960574271785e-16`), independently cross-checked with `IntegrateAdaptiveSimpson`.
- `Binomial(100, 0.5).UpperTail(80)`: relative error `6.69e-15` vs exact `uint128` sum.

### Profile and memory (`profile.json`)

The profiled full run took `3352.86 ms` wall time (down from `10580.52 ms`, `3.16x` faster).
ARC accounted for `0.46%` (`15.36 ms`; down from `4.35%`, `460.75 ms`).
The runtime recorded `541,280` managed allocations (`94,598,472 B`, `90.22 MiB`; down from `20,136,593`, `1.96 GB`).
`Std.Math.Random.NextUInt64` recorded `0` allocations (down from `95.2%` of total allocated bytes).
Peak managed heap was `5.57 MiB` with `0` live at exit, and peak RSS was `17.16 MiB`.

### Open findings and limitations

- Paired Linux measurements remain open.
- `Std.Math.Statistics.Descriptive.RunningStats.Push` is now the top allocator in the profile (`525,289` allocations, `63,034,680 B`, `66.6%` of post-fix allocated bytes).
