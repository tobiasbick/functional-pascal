# Phase 6. Statistics and probability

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
