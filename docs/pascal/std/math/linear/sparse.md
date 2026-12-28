# Std.Math.Linear.Sparse

Use compressed sparse rows (CSR) when most entries are zero and you need matrix-vector products.
Import `Std.Math.Linear.Sparse` as `Sparse` and [`Std.Math.Linear.Dense`](dense.md) as `Dense`.
The two units share the dense `Vector` type.

## Construct a matrix

`Sparse.Matrix.FromCsr(Rows, Columns, RowOffsets, ColumnIndices, Values)` returns a matrix or a `SparseError`.
Indices and offsets use zero-based `int64` values. Entries use `float64`.
The matrix keeps immutable snapshots of the arrays. Subsequent writes to the input arrays use copy-on-write.

For example, the rows `[1, 2]`, `[2, 4]`, and `[0, 0]` use these arrays.

| Array | Values | Meaning |
| --- | --- | --- |
| `RowOffsets` | `[0, 2, 4, 4]` | Row `i` starts at offset `i` and ends before offset `i + 1`. Repeated offsets describe empty rows. |
| `ColumnIndices` | `[0, 1, 0, 1]` | Column of each stored value |
| `Values` | `[1.0, 2.0, 2.0, 4.0]` | Nonzero values in row order |

Inspect a matrix with `Rows()`, `Columns()`, and `NonzeroCount()`.
The constructor requires canonical rows. It reports the first error it encounters.

| Error | Requirement |
| --- | --- |
| `InvalidShape(Rows, Columns)` | Each dimension must fit a dense vector, from zero through `Dense.MaxElements`. The product can exceed this limit. |
| `InvalidLengths(Offsets, Indices, Values)` | Supply `Rows + 1` offsets and one column index per stored entry. |
| `InvalidOffset(Index, Offset)` | Offsets start at zero, never decrease, stay within the entry count and end at that count. For zero rows use `[0]`. |
| `InvalidColumn(Index, Column)` | Each column must be in `[0, Columns)`. |
| `UnorderedColumn(Index)` | Columns must increase strictly within each row. Combine duplicates before construction. |
| `ExplicitZero(Index)` | Omit both signs of zero, including any zero from combining duplicates. |

## Multiply by a vector

`Sparse.MultiplyVector(A, X)` returns a `Dense.Vector` of length `A.Rows()`.
It returns `SparseError.DimensionMismatch(Expected, Actual)` if `X.Length()` differs from `A.Columns()`.
Each row starts at zero and accumulates products in increasing column order.
An empty row produces zero. The same [checked arithmetic](../../math.md) applies as in the dense product.

For `R` rows and `Z` stored entries, validation and multiplication each take `O(R + Z)` work.
The three arrays use `8 * (R + 1 + 2 * Z)` bytes of payload.
Multiplication reads one vector component per entry and allocates an `8 * R` byte output payload.
The [benchmark](../../../../../benchmarks/std/math/dense.fpas) compares with a dense product at 256 rows.
At 65,536 rows the tridiagonal matrix has 196,606 entries and uses 3,669,992 bytes.
Dense storage would require 32 GiB, above the dense matrix limit.

## Source

- [Compressed matrix and multiplication](../../../../../src/fpas/std/math/linear/sparse.fpas)
- [Validation and dense comparisons](../../../../../tests/fpas/std/math/linear/sparse.fpas)
- [Example with a rank-deficient system](../../../../../examples/std/math/linear/spectral.fpas)
