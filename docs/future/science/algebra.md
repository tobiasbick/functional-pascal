# Phase 4. General linear algebra

Sections 4.1, 4.2, and the direct solvers in Section 4.3 (Householder QR and Cholesky) are implemented in [Std.Math.Linear.Dense](../../pascal/std/math/linear/dense.md).
The iterative symmetric eigensolver, singular value decomposition, and Section 4.4 (`Std.Math.Linear.Sparse`) remain open extensions.
Keep fixed-size geometry and rotations in [Std.Math.Linear](../../pascal/std/math/linear.md).
Use [physical quantities](units.md) at the boundary. Require a consistent scale for each equation and unknown.

## 4.1 Dense storage and operations

1. Start with finite `float64` elements. Use the [storage study](performance.md) to select a contiguous layout and traversal order.
2. Specify indexing, shape, empty inputs, ownership, aliasing and whether a transpose needs a copy.
3. Check dimensions, element counts and byte counts before allocation. Reject incompatible shapes before accessing any element.
4. Add vector addition, scaling, dot products, scaled norms, transposition, matrix-vector products and matrix multiplication.
5. Check rectangular products by hand. Test identity matrices, a single row, a single column and incompatible dimensions.

Document accumulation order. Measure construction, copying, execution and scratch storage separately for small and large inputs.

## 4.2 First solver

Use LU factorization with partial pivoting for square systems. Record row exchanges and allow reuse for multiple right-hand sides.
Specify the pivot policy and distinguish singular systems from poorly conditioned systems.
Solve the system directly. Keep formation of an explicit inverse outside the first delivery.

- For rows `[0, 2]` and `[1, 3]` with right-hand side `[4, 7]`, verify the solution `[1, 2]` and a row exchange.
- Reuse the factorization with `[2, 2]` and verify `[-1, 1]`.
- Reject the singular matrix with rows `[1, 2]` and `[2, 4]`. Test a small perturbation separately.
- Check the permuted factorization and compute the residual from the original inputs. Preserve those inputs for verification.

Use the [verification rules](verification.md) to set separate bounds for the solution and the scaled residual.
Record the norm and the convention for a zero denominator. Include a poorly conditioned case where a small residual can hide a large solution error.

## 4.3 Further dense solvers

Deliver each method separately. Specify supported shapes, failure cases and storage before exposing the API.

| Method | Intended use | Independent checks |
| --- | --- | --- |
| Householder QR | Least squares with independent columns | Check reconstruction, orthogonality and the residual against each column. Test dependent columns. |
| Cholesky | Symmetric positive definite systems | Reconstruct the matrix. Reject asymmetric and indefinite inputs. |
| Symmetric eigensolver | Real eigenvalues and orthonormal eigenvectors | Check each eigenpair and orthogonality. Compare invariant subspaces for repeated eigenvalues. |
| Singular value decomposition | Rank estimation and least squares with dependent columns | Check reconstruction, orthogonality and nonnegative ordered singular values. Include rectangular and rank-deficient cases. |

Define rank thresholds relative to problem scale. For iterative methods, report work, convergence and the reason for stopping.
Share QR with [regression](statistics.md) and the square solver with [nonlinear systems](numerics.md).

## 4.4 Sparse matrices

Propose `Std.Math.Linear.Sparse` when a workload demonstrates that dense storage limits the problem size.
Start with compressed sparse rows and matrix-vector multiplication. Define the treatment of duplicate entries and explicit zeros.
Check row offsets, column bounds, empty rows and the final entry count. Compare small examples with the dense operation.
Report memory and work against the number of stored entries. Evaluate iterative solvers separately for a specified matrix class.

## 4.5 Measurements and verification (Windows x86-64)

Measured with [dense.fpas](../../../benchmarks/std/math/dense.fpas) on Windows x86-64.
The uncached `--release --cache-max-mb 0` build took `2306.99 ms` and produced an `879,124`-byte executable.
The `--quick` checksum is `81765`, and the full checksum is `292521` (identical across SIMD and `FPAS_SIMD=scalar`).
Timings report medians from `5` alternating paired SIMD and `FPAS_SIMD=scalar` runs after warm-up.
End-to-end process medians were `374.09 ms` (SIMD) vs `647.82 ms` (scalar).

### Small-tier timing (`n = 8`, `16x8` QR, `2048` repeats)

| Operation | SIMD median (ms) | SIMD gain |
| --- | --- | --- |
| `small_construct` | `8.932` | `1.06x` |
| `small_transpose` | `2.667` | `1.05x` |
| `small_matmul` | `4.982` | `1.44x` |
| `small_lu_factor` | `4.673` | `1.04x` |
| `small_lu_solve` | `3.521` | `1.00x` |
| `small_qr` | `18.096` | `0.96x` |
| `small_cholesky` | `5.799` | `1.11x` |

### Large-tier timing (`n = 256`, `512x32` QR, `65,536` vector length)

| Operation | Repeats | SIMD median (ms) | SIMD gain |
| --- | --- | --- | --- |
| `large_construct` | `8` | `18.285` | `1.01x` |
| `large_transpose` | `16` | `8.388` | `0.98x` |
| `large_vec_axpy_dot` | `64` | `40.115` | `1.31x` |
| `large_matvec` | `64` | `17.392` | `1.69x` |
| `large_matmul` | `4` | `13.260` | `15.92x` AVX2 gain (vs scalar `211.091 ms`) |
| `large_lu_factor` | `4` | `74.846` | `1.00x` |
| `large_lu_solve4` | `16` | `32.160` | `1.02x` |
| `large_qr` | `16` | `35.722` | `1.03x` |
| `large_cholesky` | `4` | `46.892` | `1.00x` |

### Scaled residuals

| Check | Largest observed scaled residual |
| --- | --- |
| `small_lu` | `1.15e-16` |
| `large_lu` | `6.94e-16` |
| `small_qr` | `1.96e-16` |
| `large_qr` | `8.74e-15` |
| `small_cholesky` | `7.41e-17` |
| `large_cholesky` | `1.50e-16` |

### Profile and scratch storage

From `profile.json`, the profiled full run took `1314.51 ms` wall time.
ARC accounted for `1.80%` (`23.66 ms`).
The runtime recorded `196,961` managed allocations (`193.73 MiB` cumulative, `8.61 MiB` peak managed heap, `0` live at exit) and `20.85 MiB` peak RSS.

- `Transpose`, `Multiply`, and `FactorCholesky` allocate `1` explicit output or factor buffer per call.
- `FactorLu` allocates `1` copy-on-write factor buffer and `1` `Perm` index array.
- `FactorQr` allocates `1` copy-on-write reflector buffer and the `RDiag` and `Betas` vectors.

### Open limitations

- Paired Linux measurements remain open.
- The iterative symmetric eigensolver, singular value decomposition, and `Std.Math.Linear.Sparse` remain open.
