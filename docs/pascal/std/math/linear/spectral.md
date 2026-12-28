# Eigenpairs and singular values

Import [`Std.Math.Linear.Dense`](dense.md) as `Dense`.
Use `FactorSymmetricEigen` for real symmetric matrices.
Use `FactorSvd` for a rectangular matrix, a rank estimate or a least-squares problem with dependent columns.
Both methods preserve the input and take an explicit sweep budget.

## Symmetric eigenpairs

`Dense.FactorSymmetricEigen(A, MaxSweeps)` returns a `Dense.EigenFactorization` or a `Dense.SpectralError`.
The matrix must be nonempty and square. Each upper entry must equal its reflected lower entry.

- `Eigenvalues` lists the real eigenvalues in ascending order, including repeated values.
- Column `i` of `Eigenvectors` is a unit vector `v` that satisfies `A v ≈ Eigenvalues.Get(i) v`.
  The columns are orthonormal. A repeated eigenvalue determines a subspace.
  To compare two bases of that subspace, compare their projectors `V Vᵀ`.
- `Sweeps` and `Rotations` report the work.

A cyclic Jacobi sweep visits each pair `p < q` in row order.
The solver skips a pair if `abs(A[p,q]) <= ε * max(abs(A[p,p]), abs(A[q,q]))`, where `ε = Dense.Float64Epsilon`.
Otherwise it applies a plane rotation on both sides and accumulates the same rotation in the eigenvectors.
It scales small inputs up and reserves headroom for large intermediate values.
The final eigenvalues use the original scale.
Scaling a matrix that spans nearly the full `float64` range can lose entries below the smallest representable working value.
Each sweep takes `O(n³)` work. The working matrix and eigenvector basis each need `n²` elements.

## Thin singular value decomposition

For a nonempty `m × n` matrix let `k = min(m, n)`.
`Dense.FactorSvd(A, MaxSweeps)` returns a `Dense.SvdFactorization` or a `Dense.SpectralError`.
Use the following methods on a successful factorization `F`.

| Method | Result |
| --- | --- |
| `F.SingularValues()` | The `k` nonnegative singular values in descending order, including zeros |
| `F.Left()` | The `m × k` matrix `U` with orthonormal columns |
| `F.Right()` | The `n × k` matrix `V` with orthonormal columns. Transpose it for `A ≈ U diag(σ) Vᵀ`. |
| `F.Rank()` | Number of retained directions |
| `F.SolveLeastSquares(B)` | A vector of length `n` that minimizes the residual for the retained directions and has minimum Euclidean norm |
| `F.Sweeps()`, `F.Rotations()` | Completed sweeps and pair updates |

The default relative cutoff is `max(m, n) * ε`.
Set a different cutoff with `Dense.FactorSvdWithTolerance(A, MaxSweeps, RelativeRankTolerance)`.
The solver retains each `σᵢ > RelativeRankTolerance * σ₀`.
A zero matrix has rank zero. A zero tolerance retains every positive computed singular value.
The cutoff changes the rank and the solve, while the factors still include all `k` directions.
Roundoff limits the accuracy of very small singular values.

Reuse the factorization for several vectors `B` of length `m`.
The solve projects `B` onto the retained columns of `U`, divides by their singular values and combines the corresponding columns of `V`.
The projections and sums use `float128`. A rank-zero solve returns a zero vector.

The one-sided Jacobi method rotates pairs of columns of `A`, or of `Aᵀ` when `m < n`.
It keeps unit directions and binary lengths separately, so a small column can coexist with a large one.
A pair needs an update if its normalized dot product exceeds `8 * ε` in magnitude.
If the scaled cross product is subnormal or rounds to zero, the solver projects the smaller column directly.
It computes the rotation from the binary lengths to preserve small components of the singular vectors that still fit in `float64`.
After cancellation of proportional columns, the solver discards a remainder only if its relative norm and each component are within `4 * ε` of the shared direction's scale.
For zero columns it completes the basis by projecting coordinate vectors twice against the earlier columns.
Each sweep takes `O(m n k)` work. The working arrays use `m n + k²` matrix elements and `O(k)` additional entries.
The final sorted bases occupy another `m n + k²` elements.

## Sweep budgets and errors

A sweep counts when it updates at least one pair.
A pass with no required updates confirms convergence and consumes no budget.
A budget of zero therefore accepts an already diagonal symmetric matrix or an SVD input whose working columns are already orthogonal.
The [example](../../../../../examples/std/math/linear/spectral.fpas) uses known inputs.
Handle the following `Dense.SpectralError` cases for other data.

| Error | Meaning |
| --- | --- |
| `EmptyInput` | One or both dimensions are zero. |
| `NotSquare(Rows, Columns)`, `Asymmetric(Row, Column)` | The input fails an eigensolver requirement. |
| `InvalidSweepLimit`, `InvalidRankTolerance` | A budget or relative tolerance is negative. |
| `NotConverged(Sweeps, Rotations)` | Another update is necessary after the last permitted sweep, or basis completion failed. The error reports the work performed. |
| `DimensionMismatch(Expected, Actual)` | The least-squares vector has the wrong length. |
| `OutOfRange` | An eigenvalue, singular value or solution component exceeds the finite `float64` range. |

## Source

- [Public dense API](../../../../../src/fpas/std/math/linear/dense.fpas)
- [Jacobi rotations and ordering](../../../../../src/fpas/std/math/linear/dense/jacobi.fpas)
- [FPASM rotation and normalization](../../../../../src/fpas/std/math/linear/dense/rotation.fpasm)
- [Symmetric eigensolver](../../../../../src/fpas/std/math/linear/dense/eigen.fpas)
- [Thin SVD and minimum-norm solve](../../../../../src/fpas/std/math/linear/dense/svd.fpas)
- [Spectral tests](../../../../../tests/fpas/std/math/linear/spectral.fpas)
- [Benchmark](../../../../../benchmarks/std/math/dense.fpas)
