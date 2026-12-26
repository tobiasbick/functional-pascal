# Phase 4. General linear algebra

Propose `Std.Math.Linear.Dense` for vectors and rectangular matrices with dimensions known at runtime.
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
