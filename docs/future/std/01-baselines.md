# Phase 1.4 measurements

Use these measurements to compare changes in [phases 2, 5, 8 and 10](README.md).
The input was revision `dbf64e4e3` with the [phase 1 changes](01-resources.md) in the working tree.
Both targets used x86-64 Release builds. Linux ran under WSL2 on its own Linux filesystem.

## Reproduce the measurements

Build the [benchmark runner](../../pascal/program-structure/cli/benchmarks.md) with `--release`.
Run each group separately with `--only callbacks`, `--only db-sqlite` or `--only math-arithmetic`.
Use `--warmup 1 --iterations 5 --report json --save-profiles .temp-data/profiles` and a separate output file per group.
The runner builds each project once with an isolated cache and `--cache-max-mb 0`.
One extra run per case collects allocation counts and peak memory.

Times are median elapsed milliseconds with median absolute deviation (MAD).
They include process startup, fixture preparation, checksum output and shutdown.
The two systems produced the same checksums, managed allocation counts and managed heap peaks.
Use these measurements within one target. Startup time can dominate a short case.

| Case | Windows median (MAD) | Linux median (MAD) | Allocations | Allocated bytes | Peak heap bytes | Checksum |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `fold-direct` | 13.06 (0.12) | 1.18 (0.04) | 300 | 68,450 | 68,242 | 12288 |
| `fold-local` | 13.66 (0.33) | 1.22 (0.07) | 300 | 68,450 | 68,242 | 12288 |
| `fold-imported` | 12.67 (0.40) | 1.24 (0.06) | 300 | 68,450 | 68,242 | 12288 |
| `fold-copy` | 24.43 (0.78) | 22.98 (1.54) | 4,396 | 33,950,562 | 4,268,169 | 12288 |
| `sqlite-stream-read` | 213.93 (1.51) | 203.65 (0.48) | 1,250,702 | 116,603,458 | 4,223,996 | 486051386 |
| `mul-128` | 13.06 (0.03) | 3.39 (0.36) | 8,025 | 780,311 | 780,215 | 125228761 |
| `mul-1024` | 14.98 (0.17) | 4.62 (0.08) | 13,770 | 1,379,523 | 1,379,427 | 239021347 |
| `mul-8192` | 33.50 (0.23) | 22.84 (0.29) | 98,502 | 10,052,966 | 4,273,954 | 450139222 |

### Compiler costs

The runner records one build time per project. A separate build with `FPAS_PROFILE_OUTPUT` set on the compiler
measures peak resident memory with the same Release and cache settings.
These single observations describe the cost of building the workloads. Use repeated builds to compare compiler changes.

| Group | Windows build ms | Linux build ms | Windows peak RSS bytes | Linux peak RSS bytes |
| --- | ---: | ---: | ---: | ---: |
| `callbacks` | 490.02 | 530.17 | 144,371,712 | 145,788,928 |
| `db-sqlite` | 1,029.78 | 1,155.65 | 148,307,968 | 156,041,216 |
| `math-arithmetic` | 1,009.25 | 1,250.78 | 148,914,176 | 155,807,744 |

## Callback copies

The [fold workload](../../../benchmarks/std/callbacks/callbacks.fpas) visits 4,096 references to one array of 1,024 signed 64-bit integers.
The direct loop, local generic fold and imported [Arrays.Fold](../../../src/fpas/std/collections/arrays.fpas) read the same sequence of indices.
Neither fold allocates an extra payload. The copy control changes one element of a local snapshot on each visit.
The imported fold then accounts for 4,096 additional allocations of 8,272 bytes each.
This comparison detects heap copies of the array. It cannot count register moves or handle copies.
The callback has no captures. Escaping captures and stored callbacks need separate checks in [phase 2](02-functional.md).

## JSON codec and schema boundaries

The [codec checker](../../../src/fpas/compiler/compiler/cli/commands/codec/validate.fpas) starts at a public record.
It reads public fields in declaration order. It accepts booleans, strings, signed and unsigned integers through 128 bits,
`float32`, `float64`, `float128`, `decimal`, plain enums, nested records, dynamic arrays and single options.

- The generator rejects internal or nonpublic types, private fields, owned values, generic records and enums,
  recursive record paths, payload variants, fixed arrays, nested options and unsupported field types such as functions.
- The [native codec tests](../../../tests/native/text/jsoncodec.fpas) exercise private fields, direct and mutual recursion,
  release routines, payload variants, handwritten parity and cache invalidation across projects.
  The remaining exclusions come from the checker. The [optional field reader](../../pascal/std/text/json/codec.md#optional-fields)
  maps both a missing field and explicit JSON null to `None`.
- The [schema tests](../../../tests/fpas/std/text/schema.fpas) exercise an independent Draft 2020-12 validator.
  It compiles boolean and object schemas, resolves local and registered external references without network access,
  compares decimals exactly and counts Unicode scalar values. Formats are annotations unless the caller enables assertions.
  Unsupported dialects fail compilation. An unregistered external reference gives `UnresolvedRef`.
- [Validation limits](../../pascal/std/text/json/schema.md#limits-and-diagnostics) default to 64 reference hops, depth 128,
  64 diagnostics and an exponent span of 1,024 for `multipleOf`.
  Recursion can advance through the instance. A cycle without progress sets `LimitReached`.
  The diagnostic cap sets `Truncated`. Schema generation from FPAS records remains open in [phase 5](05-serialization.md).

## Owned SQLite rows

The [stream workload](../../../benchmarks/std/db/sqlite.fpas) inserts 5,000 rows into an in-memory database.
It scans the rows in key order 20 times. Each callback reads the two integers and ignores the text field `sample`.
The following profile entries cover 100,000 visits on each target.

| Routine | Calls | Direct allocations | Bytes per visit |
| --- | ---: | ---: | ---: |
| [ReadCurrentRow](../../../src/fpas/std/db/sqlite/session.fpas) | 100,000 | 400,000 | 408 |
| [NewRow](../../../src/fpas/std/db/sqlite/values.fpas) | 200,000 | 100,000 | 96 |
| [Row.GetInt64](../../../src/fpas/std/db/sqlite/values.fpas) | 200,000 | 200,000 | 176 |

The cell values and array account for four allocations. The two calls to `NewRow` together add one allocation per visit.
The two getters add two more. These seven allocations total 680 bytes per visit.
The process totals also include text access, byte copying, UTF-8 decoding, inserts and query setup.
Use the routine counts to evaluate [phase 8](08-databases.md) with the same retained-row contract.

## Large products and math layout

The [arithmetic workload](../../../benchmarks/std/math/arithmetic.fpas) cycles through four pairs of signed operands of equal width.
For pair index `i` starting at zero, the seed is `width * 1000003 + i * 97`. The two operands use offsets 1 and 2.
The [schoolbook algorithm](../../../src/fpas/std/math/biginteger/magnitude.fpas) allocates one output array
with room for the sum of the two operand lengths in 32-bit words.

The workload's `--summary` mode prepares the fixtures once. It warms each operation once and times five batches.
Each batch includes digest calculation and final result conversion. The checksums match the process measurements above.

| Bits per operand | Products per batch | Scratch words per product | Scratch bytes per product | Windows batch ms (MAD) | Linux batch ms (MAD) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 128 | 2,000 | 8 | 32 | 0.928 (0.004) | 0.946 (0.027) |
| 1,024 | 200 | 64 | 256 | 0.790 (0.004) | 0.797 (0.032) |
| 8,192 | 12 | 512 | 2,048 | 3.080 (0.042) | 3.244 (0.031) |

The [arithmetic tests](../../../tests/fpas/std/math/biginteger.fpas) cover zero, signs, carry chains and resource limits.
The default [budgets](../../../src/fpas/std/math/biginteger/limits.fpas) allow 65,536 result words and 131,072 scratch words.
The scratch sizes describe the array payload. The process profile also includes allocation headers and fixture generation.

The [directory check](../../pascal/program-structure/cli/lint.md) reports 19 entries in `src/fpas/std/math` against a limit of 15.
Run `fpas lint --syntax-only --limit 1000 src/fpas/std/core.fpasproj` to reproduce the warning.
There are 12 FPAS units, one FPASM file and six source subdirectories.
The subdirectories already group helpers for big integers, linear algebra, numerics, rationals, statistics and transforms.
Moving files inside those groups leaves the count unchanged. Preserve the [public namespaces](../../specs/std-namespaces.md)
when reviewing algorithm groups in [phase 10](10-algorithms.md).

## Paired shrinking

The [paired replay test](../../../tests/fpas/std/testing/shrink.fpas) saves two choices with bounds 0 through 1.
It uses recording format 1, generator `fpas.property` version 1, root seed 1, case index 0 and case seed 2.
The original pair `[1, 1]` fails with label `equal-pair`. Both single reductions pass.
The smaller pair `[0, 0]` fails with the same label. The fixture checks all four replays.
Automatic pair selection within the shrink budget remains open in [phase 10](10-algorithms.md).

[Phase 1](01-resources.md) · [Verification](verification.md)
