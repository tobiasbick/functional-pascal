# Std.Math.Linear.Dense

Import `Std.Math.Linear.Dense` as `Dense`.
The unit provides runtime-sized `float64` vectors, rectangular matrices, LU, Householder QR, and Cholesky.
See [spectral factorizations](spectral.md) for symmetric eigenpairs, thin SVD, and least squares with dependent columns.
Use [Std.Math.Linear.Sparse](sparse.md) to multiply a compressed matrix by a dense vector.
Use [`Std.Math.Linear`](../linear.md) for fixed-size 2D, 3D, and 4D geometry and quaternions.

```pascal run
program DenseDemo;

uses Std.Console as Console;
uses Std.Math.Linear.Dense as Dense;

begin
  const System: Dense.Matrix := Dense.Matrix.FromRows([[0.0, 2.0], [1.0, 3.0]]).Unwrap();
  const Rhs1: Dense.Vector := Dense.Vector.FromArray([4.0, 7.0]).Unwrap();
  const Rhs2: Dense.Vector := Dense.Vector.FromArray([2.0, 2.0]).Unwrap();
  const Lu: Dense.LuFactorization := Dense.FactorLu(System).Unwrap();
  const Sol1: Dense.Vector := Lu.Solve(Rhs1).Unwrap();
  const Sol2: Dense.Vector := Lu.Solve(Rhs2).Unwrap();
  const ScaledRes: float64 := Dense.ScaledResidualInfinityNorm(System, Sol1, Rhs1).Unwrap();

  const Singular: Dense.Matrix := Dense.Matrix.FromRows([[1.0, 2.0], [2.0, 4.0]]).Unwrap();
  const RejectedAtStep1: boolean := case Dense.FactorLu(Singular) of
    when Ok(_): false;
    when Error(const Cause: Dense.DenseError): Cause is Dense.DenseError.Singular(1);
  end case;

  const Design: Dense.Matrix := Dense.Matrix.FromRows(
    [[1.0, 0.0], [1.0, 1.0], [1.0, 2.0], [1.0, 3.0]]
  ).Unwrap();
  const Samples: Dense.Vector := Dense.Vector.FromArray([1.0, 2.0, 4.0, 5.0]).Unwrap();
  const Fit: Dense.Vector := Dense.SolveLeastSquaresQr(Design, Samples).Unwrap();

  Console.WriteLn($'swaps={Lu.RowExchangeCount()} x1=[{Sol1.Get(0):F1}, {Sol1.Get(1):F1}]');
  Console.WriteLn($'x2=[{Sol2.Get(0):F1}, {Sol2.Get(1):F1}] res={ScaledRes:F1}');
  Console.WriteLn($'singular at step 1={RejectedAtStep1}');
  Console.WriteLn($'qr fit=[{Fit.Get(0):F1}, {Fit.Get(1):F1}]');
end;

end program;

```

```text stdout
swaps=1 x1=[1.0, 2.0]
x2=[-1.0, 1.0] res=0.0
singular at step 1=true
qr fit=[0.9, 1.4]
```

## Storage, layout, and ownership

- `Vector` and `Matrix` store `float64` values in one contiguous `array of float64`.
- `Matrix` uses zero-based row-major storage where entry `(Row, Column)` sits at `Row * Columns + Column`.
- Every constructor checks shape arithmetic and byte counts before allocation. One value can hold at most `MaxElements = 1073741824` elements (`8 GiB` payload); invalid or overflowing shapes return `DenseError.InvalidShape`.
- Empty shapes (`0`-length vectors, `0 x 0`, `0 x C`, and `R x 0` matrices) work in storage, norms, transposes, and compatible arithmetic. Direct solvers reject empty inputs with `DenseError.EmptyInput`. Spectral factorizations return `SpectralError.EmptyInput`.
- Values follow FPAS value semantics with copy-on-write on mutation. Factorizing a matrix preserves the original inputs for residual checks.
- `Matrix.Transpose` and `MatrixTranspose` always return an independent contiguous row-major copy. Use `MultiplyTransposeVector` to compute `A^T * v` without copying `A`.
- `Dot`, `MultiplyVector`, and `Multiply` accumulate left-to-right across `0 .. K - 1`. `Multiply` loops in `ikj` order and skips exact zero multipliers.

## Vector operations

| Operation | Behavior |
| --- | --- |
| `Vector.Empty()`, `Vector.Zeros(N)`, `Vector.Filled(N, V)` | Construct zero-length or constant vectors |
| `Vector.FromArray(Values)`, `Vector.Generate(N, ElementAt)` | Construct a vector from an array or index callback |
| `V.Length()`, `V.IsEmpty()`, `V.Get(I)`, `V.WithAt(I, Val)`, `V.ToArray()` | Inspect length, read or replace one element, or extract the array |
| `VectorAdd(L, R)`, `VectorSubtract(L, R)`, `VectorAxpy(Alpha, X, Y)` | Element-wise sum, difference, and `Alpha * X + Y` |
| `VectorNegate(V)`, `VectorScale(V, Factor)` | Negate or scale every element |
| `Dot(L, R)` | Left-to-right inner product |
| `VectorNorm1(V)`, `VectorNorm2(V)`, `VectorNormInfinity(V)` | L1, scaled Euclidean L2, and L-infinity norms |
| `VectorDistance2(L, R)` | Scaled Euclidean distance between two vectors |

## Matrix operations

| Operation | Behavior |
| --- | --- |
| `Matrix.Empty()`, `Matrix.Zeros(R, C)`, `Matrix.Filled(R, C, V)`, `Matrix.Identity(N)` | Construct empty, constant, or identity matrices |
| `Matrix.FromRowMajor(R, C, Values)`, `Matrix.FromRows(Rows)`, `Matrix.Generate(R, C, EntryAt)` | Construct from flat row-major data, nested rows, or a callback |
| `Matrix.FromColumnVector(V)`, `Matrix.FromRowVector(V)` | Lift a vector into an `N x 1` or `1 x N` matrix |
| `M.Rows()`, `M.Columns()`, `M.ElementCount()`, `M.IsEmpty()`, `M.IsSquare()` | Inspect matrix shape |
| `M.Get(R, C)`, `M.WithAt(R, C, V)`, `M.Row(R)`, `M.Column(C)`, `M.ToRowMajorArray()` | Read entries, slices, or backing storage, or return an updated copy |
| `M.Transpose()`, `MatrixTranspose(M)` | Return a contiguous row-major transpose |
| `MatrixAdd(L, R)`, `MatrixSubtract(L, R)`, `MatrixNegate(M)`, `MatrixScale(M, Factor)` | Element-wise matrix arithmetic |
| `MatrixNorm1(M)`, `MatrixNormInfinity(M)`, `MatrixNormMaxAbs(M)`, `MatrixNormFrobenius(M)` | Induced 1-norm, infinity-norm, max-abs entry, and scaled Frobenius norm |
| `MultiplyVector(A, X)`, `MultiplyTransposeVector(A, X)`, `Multiply(A, B)` | Compute `A * X`, `A^T * X`, and `A * B` |
| `Residual(A, X, B)`, `ScaledResidualInfinityNorm(A, X, B)` | Compute `A * X - B` and the scaled infinity-norm residual |

## Direct solvers

The direct solvers below return `result of (T, DenseError)`.
The unit provides no explicit matrix inverse; factor once and call `Solve` or `SolveMatrix` for each right-hand side.

### Partial-pivoting LU

| Operation | Behavior |
| --- | --- |
| `DefaultPivotTolerance(N)` | Return `N * Float64Epsilon` for positive `N` |
| `FactorLu(A)`, `FactorLuWithTolerance(A, RelTol)` | Compute `P * A = L * U` for square nonempty `A` |
| `SolveLu(A, B)` | Factor `A` and solve `A * X = B` in one call |
| `Lu.Dimension()`, `Lu.RowExchangeCount()`, `Lu.Permutation()`, `Lu.PivotRatio()` | Inspect size, swap count, row permutation, and `min(|u_kk|) / max(|u_kk|)` |
| `Lu.Determinant()`, `Lu.Lower()`, `Lu.Upper()` | Compute determinant or materialize `L` and `U` |
| `Lu.PermuteVector(V)`, `Lu.PermuteMatrix(M)` | Apply row permutation `P` |
| `Lu.Solve(B)`, `Lu.SolveMatrix(BMat)` | Reuse the factorization across one or many right-hand sides |

- Pivoting chooses the largest magnitude in the remaining column. A step fails with `DenseError.Singular(Step)` when the best pivot is `0.0` or at most `RelativePivotTolerance * MatrixNormMaxAbs(A)`.
- A poorly conditioned system can still factor if pivots stay above the cutoff. Check `Lu.PivotRatio()` and `ScaledResidualInfinityNorm(A, X, B)` on the original inputs.
- `ScaledResidualInfinityNorm` computes `||A * X - B||_inf / (||A||_inf * ||X||_inf + ||B||_inf)` using a `float128` denominator. When the denominator is `0.0`, it returns `0.0` if the residual is `0.0`, and the unscaled residual norm otherwise.

### Householder QR

| Operation | Behavior |
| --- | --- |
| `FactorQr(A)`, `FactorQrWithTolerance(A, RelTol)` | Compute `A = Q * R` for `M >= N > 0` |
| `SolveLeastSquaresQr(A, B)` | Solve `min ||A * X - B||_2` in one call |
| `Qr.Rows()`, `Qr.Columns()`, `Qr.DiagonalRatio()`, `Qr.UpperR()` | Inspect dimensions, `min(|r_kk|) / max(|r_kk|)`, and `N x N` factor `R` |
| `Qr.ApplyQT(V)`, `Qr.ApplyQ(V)` | Apply `Q^T` or `Q` to a vector without forming `Q` |
| `Qr.ThinQ()`, `Qr.FullQ()` | Materialize `M x N` thin `Q` or `M x M` full `Q` |
| `Qr.SolveLeastSquares(B)` | Reuse the QR factorization for another right-hand side |

- Reflectors scale each column by its maximum absolute entry before computing norms to avoid intermediate overflow or underflow.
- `FactorQr` uses default relative rank tolerance `M * Float64Epsilon` scaled by `MatrixNormMaxAbs(A)`. A column with norm at or below that cutoff returns `DenseError.RankDeficient(Column)`.
- Inputs with `M < N` return `DenseError.Underdetermined(M, N)`.

### Cholesky

| Operation | Behavior |
| --- | --- |
| `FactorCholesky(A)`, `FactorCholeskyWithTolerance(A, RelSymTol)` | Compute `A = L * L^T` for symmetric positive-definite `A` |
| `SolveCholesky(A, B)` | Factor `A` and solve `A * X = B` in one call |
| `Chol.Dimension()`, `Chol.Lower()`, `Chol.LogDeterminant()` | Inspect size, lower-triangular `L`, or `ln(det(A)) = 2 * sum(ln(L_ii))` |
| `Chol.Solve(B)`, `Chol.SolveMatrix(BMat)` | Reuse the factorization across one or many right-hand sides |

- `FactorCholesky` enforces exact symmetry (`|A[i, j] - A[j, i]| = 0.0`) and returns `DenseError.Asymmetric(Row, Column)` on mismatch.
- `FactorCholeskyWithTolerance` accepts entries within `RelSymTol * MatrixNormMaxAbs(A)` and averages off-diagonal pairs.
- Each diagonal step rejects `A[i, i] <= 0.0` or `Diag <= N * Float64Epsilon * A[i, i]` with `DenseError.NotPositiveDefinite(Index)`.

## Errors and boundaries

| `DenseError` variant | Meaning |
| --- | --- |
| `InvalidShape(Rows, Columns)` | Negative dimension or element/byte count above `MaxElements` |
| `LengthMismatch(Expected, Actual)` | Flat array length or row length does not match the shape |
| `DimensionMismatch(LR, LC, RR, RC)` | Operand shapes do not match the requested operation |
| `EmptyInput` | Factorization or solver received a zero-sized input |
| `NotSquare(Rows, Columns)` | LU or Cholesky received a non-square matrix |
| `Underdetermined(Rows, Columns)` | QR received a matrix with `Rows < Columns` |
| `Asymmetric(Row, Column)` | Cholesky input failed the symmetry check |
| `NotPositiveDefinite(Index)` | Cholesky pivot failed the positive-definite check |
| `Singular(Step)` | LU pivot fell at or below the singularity cutoff |
| `RankDeficient(Column)` | QR column norm fell at or below the rank cutoff |

- Keep [`Std.Units`](../../units.md) conversions outside dense matrices and vectors. Extract canonical SI `float64` values at the solver boundary and wrap the solved entries back into typed quantities.
- Intermediate float overflow or nonfinite results follow FPAS checked arithmetic and raise runtime diagnostic `FP5101`. See [finite real arithmetic](../../math.md).

## Source

- [Public facade](../../../../../src/fpas/std/math/linear/dense.fpas)
- [Dense storage](../../../../../src/fpas/std/math/linear/dense/storage.fpas)
- [Dense operations](../../../../../src/fpas/std/math/linear/dense/ops.fpas)
- [LU solver](../../../../../src/fpas/std/math/linear/dense/lu.fpas)
- [Householder QR solver](../../../../../src/fpas/std/math/linear/dense/qr.fpas)
- [Cholesky solver](../../../../../src/fpas/std/math/linear/dense/cholesky.fpas)
- [Unit tests](../../../../../tests/fpas/std/math/linear/dense.fpas)
- [Native tests](../../../../../tests/native/numerics/dense.fpas)
- [Example](../../../../../examples/std/math/linear/dense.fpas)
- [Benchmark](../../../../../benchmarks/std/math/dense.fpas)
