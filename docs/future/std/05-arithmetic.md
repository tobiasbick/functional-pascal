# Phase 5. Exact arithmetic

Extend the range of integer and fractional calculations beyond fixed widths.
Keep [Std.Math.Integer](../../pascal/std/math/integer.md) for machine integers and
[Std.Math.Rational.Fraction](../../pascal/std/math/rational.md) for bounded fractions.

## 5.1. Std.Math.BigInteger

1. Define an immutable signed value with private magnitude words.
   Start with 32-bit words in increasing order of significance and 64-bit intermediates.
   Check the maximum product plus carry and partial sum before selecting the inner loop.
2. Keep exactly one zero representation. Remove high zero words and clear the sign of zero.
   Make the default value valid. Keep temporary mutable buffers private to each calculation.
3. Add construction from signed and unsigned integers through 128 bits.
   Handle the minimum signed value without negating it in the source type.
4. Add exact comparison, sign, absolute value, negation, addition and subtraction.
   Separate magnitude comparisons from signed dispatch. Test long carry and borrow chains.
5. Add multiplication with a straightforward word product. Establish allocation and time baselines before optimizing.
6. Implement division by a single word, then division by multiple words.
   Return quotient and remainder together. Reject a zero divisor before allocating scratch space.

Define division to truncate toward zero. For dividend `a` and nonzero divisor `b`, require
`a = q * b + r` and `abs(r) < abs(b)`. A nonzero remainder has the dividend's sign.
Use the same rules in tests and decimal formatting.

## 5.2. Conversion and limits

- Read signed decimal text with an optional leading minus. Require at least one ASCII digit.
  Report the first invalid byte. Reject whitespace and separators. Normalize leading zeros.
- Write canonical decimal text. Check digit and output limits before growing buffers.
- Return a range error on conversion to a machine type if the exact value does not fit.
  Test each signed and unsigned boundary in both directions.
- Define limits for input digits, result words and intermediate storage.
  Check count arithmetic before allocation. Distinguish an exhausted budget from invalid text and division by zero.
- Keep value equality independent of capacity and temporary storage. Check that copied operands stay unchanged.

## 5.3. Arbitrary-precision fractions

Add a proposed `BigFraction` type to `Std.Math.Rational`.
Keep the dependency from fractions to integers. Keep existing bounded callers on their smaller representation.

1. Construct from two big integers or widen an existing fraction exactly.
   Reject a zero denominator. Move the sign to the numerator and normalize zero to zero over one.
2. Reduce using the greatest common divisor of magnitudes. Require a positive denominator.
3. Add comparison, negation, absolute value, reciprocal and the four arithmetic operations.
   Cancel common factors before multiplication. Reduce denominator growth during addition.
4. Narrow only after reduction. Return a range error when either reduced component exceeds its destination.
5. Read and write a canonical numerator and denominator separated by a slash.
   Test huge reducible values and a reciprocal of zero.

## Completion

| Workload | Required evidence |
| --- | --- |
| Small signed operands | Exhaustively compare pairs from -128 through 127 with widened reference operations. |
| Large integers | Check independent decimal fixtures around word boundaries and beyond 128 bits, including all division sign combinations. |
| Fractions | Compare with bounded fractions where representable. Verify normalization and exact cancellation beyond that range. |
| Resource limits | Repeat calculations at the exact limit and one word above. Preserve both operands after failure. |
| Performance | Measure parsing, multiplication, division and fraction reduction at 128, 1,024 and 8,192 bits. |

Run the bounded arithmetic suites and compare executable size for a program that uses only bounded fractions.
Apply the [shared checklist](verification.md) before [phase 6](06-system.md).

## Delivered status

Implemented and verified natively on `windows-x86_64` and `linux-x86_64` (WSL2 Ubuntu):

- **5.1 and 5.2 [Std.Math.BigInteger](../../pascal/std/math/biginteger.md)**:
  Implemented immutable signed arbitrary-precision `BigInt` with private little-endian `uint32` magnitude words (`Limits`, `Magnitude`, `Decimal`).
  Enforces the `(2^32 - 1)^2 + 2*(2^32 - 1) = 2^64 - 1` `uint64` intermediate invariant, canonical zero normalization, and pre-sized working buffers.
  Covers `From*`/`To*` across all 10 signed and unsigned machine integer types through 128 bits, exact comparison, `Negate`, `Abs`, `Add`, `Subtract`, schoolbook `Multiply`, truncating `DivRem`/`Divide`/`Remainder` (Knuth Algorithm D with shift normalization and add-back), Lehmer `Gcd` with `DivRem` fallback, strict signed decimal `Parse` (exact 0-based UTF-8 byte offsets), canonical `ToDecimal`, and independent `MaxWords`, `MaxDecimalDigits`, and `MaxScratchWords` budgets.
  Removed heap-boxed `result`/`option`/record allocations on the happy path in `Limits` (`IsValid`, `FitsAdd`, `CanAddNonNeg`, `CanMulNonNeg`, module-constant `DefaultBudget`) and replaced linear `ShiftLeft32` fixture construction in `arithmetic.fpas` with balanced bottom-up binary merging (`mul-8192` profile: wall `758.98 ms` -> `149.29 ms` / 5.08x, ARC `57.79 ms` -> `6.17 ms` / 9.37x, allocs `483,288` -> `150,374`, bytes `78.2 MiB` -> `14.5 MiB` / -81.5%; all 18 checksums identical).
- **5.3 [Std.Math.Rational.BigFraction](../../pascal/std/math/rational.md#arbitrary-precision-fractions)**:
  Split bounded `Fraction` and `RationalError` into private `Std.Math.Rational.Bounded` with unchanged behavior and contracts.
  Added `BigFraction` and `BigRationalError` in private `Std.Math.Rational.BigFraction`, re-exported from `Std.Math.Rational`.
  Enforces positive coprime denominators, Knuth §4.5.1 reduced-denominator-growth addition/subtraction, pre-multiplication cross-cancellation, narrowing only after reduction, canonical `<num>/<den>` parsing and formatting with exact UTF-8 byte offsets, and `Big.Limits` budgets.

### Independent interop

Exchanged fixtures in both directions with Python 3.14 on WSL2 Linux (`int` and `fractions.Fraction`, `sys.set_int_max_str_digits(20000)`):

- `PYTHON_INTEROP_CLEAN: 51 int pairs (up to 8192-bit), 8 frac pairs (up to 4096-bit)`.
- Verified exact decimal round-trips, `+`, `-`, `*`, truncating `DivRem`, `Gcd`, and canonical `p/q` arithmetic including 16,384-bit products (>4,300 decimal digits), Knuth Algorithm D add-back vectors, all 4 division sign combinations, and huge reducible fractions.

### Bounded-fraction executable size

Measured with `--release --cache-max-mb 0` on a probe importing only `Std.Console` and `Std.Math.Rational` (`Fraction` only):

| Target | Before Phase 5 | After Phase 5 | Delta |
| --- | --- | --- | --- |
| Windows x86-64 | `626196` bytes | `627732` bytes | `+1536` bytes (`+0.25%`) |
| Linux x86-64 (WSL2) | `622852` bytes | `622852` bytes | `0` bytes |

### Test verification

| Target | Command / suite | Result |
| --- | --- | --- |
| Windows x86-64 | `bin\fpas.exe fmt --check` (12 Phase 5 files) | exit `0` |
| Windows x86-64 | `bin\fpas.exe check fpas.workspace` | `111/111` passed (`327125 ms`) |
| Windows x86-64 | `tests/fpas/std/math-tests.fpasproj` | `133 passed, 0 failed` (up from `117` bounded baseline) |
| Windows x86-64 | `tests/native/native-tests.fpasproj --filter BigArithmetic` | `3 passed, 0 failed` (`10703 ms`, `13109 ms`, `12359 ms`) |
| Windows x86-64 | `tests/native/native-tests.fpasproj --filter Phase5` | `3 passed, 0 failed` (`16390 ms`, `15766 ms` with `--timeout-ms 120000`, `14734 ms`) |
| Windows x86-64 | `docs/pascal/std/math` doc examples | `3 passed, 0 failed` (`12344 ms`, `1235 ms`, `1296 ms`) |
| Windows x86-64 | `.\build.ps1 test --all` | CTest `8/8`, workspace `4134 passed, 5 failed` (4 parallel timeouts passed solo: `WasmTargetsCheckOperationsThroughCachedWrappers` `16593 ms`, `WasmTargetsPreserveDiagnosticsAndRejectBlockingWork` `14312 ms`, `WasmTargetsRejectTasksAndAtomicOperations` `19234 ms`, `EmitterChecksBufferLimitsAndSsaModule` `20203 ms`; expected dev-vs-release `PublishedCompilerReproducesItself`) |
| Linux x86-64 (WSL2) | `tests/fpas/std/math-tests.fpasproj` | `133 passed, 0 failed` |
| Linux x86-64 (WSL2) | `tests/native/native-tests.fpasproj --filter BigArithmetic` | `3 passed, 0 failed` (`13580 ms`, `22916 ms`, `10053 ms`) |
| Linux x86-64 (WSL2) | `tests/native/native-tests.fpasproj --filter Phase5` | `3 passed, 0 failed` (`12134 ms`, `24841 ms`, `7783 ms`) |
| Linux x86-64 (WSL2) | `docs/pascal/std/math` doc examples | `3 passed, 0 failed` (`12506 ms`, `1178 ms`, `1169 ms`) |
| Linux x86-64 (WSL2) | `./build.sh test --all` | CTest `8/8`, workspace `4155 passed, 1 failed` (only expected dev-vs-release `PublishedCompilerReproducesItself` `140301 ms`) |

### Benchmarks (`benchmarks/runner/benchmarks.fpasproj -- --only math-arithmetic --iterations 3 --warmup 1`)

Post-optimization numbers (`858.0 KiB` binary on Windows, `852.5 KiB` on Linux; allocation counts identical across both platforms):

| Case | Win Median | Win RSS | Win Alloc | Win Native | Linux Median | Linux RSS |
| --- | --- | --- | --- | --- | --- | --- |
| `parse-128` | `49.915 ms` | `7.5 MiB` | `593.0 KiB` | `960 B` | `15.718 ms` | `3.3 MiB` |
| `parse-1024` | `47.066 ms` | `8.9 MiB` | `1.9 MiB` | `1.9 KiB` | `24.496 ms` | `4.7 MiB` |
| `parse-8192` | `142.956 ms` | `11.7 MiB` | `14.5 MiB` | `37.2 KiB` | `149.570 ms` | `7.7 MiB` |
| `format-128` | `45.183 ms` | `7.6 MiB` | `760.1 KiB` | `960 B` | `8.997 ms` | `3.4 MiB` |
| `format-1024` | `51.136 ms` | `9.0 MiB` | `2.0 MiB` | `1.9 KiB` | `38.319 ms` | `4.9 MiB` |
| `format-8192` | `127.937 ms` | `11.7 MiB` | `14.5 MiB` | `37.2 KiB` | `147.333 ms` | `7.7 MiB` |
| `mul-128` | `44.907 ms` | `8.2 MiB` | `1.3 MiB` | `960 B` | `19.577 ms` | `4.0 MiB` |
| `mul-1024` | `43.265 ms` | `9.0 MiB` | `2.0 MiB` | `1.9 KiB` | `30.128 ms` | `4.9 MiB` |
| `mul-8192` | `139.226 ms` | `11.7 MiB` | `14.5 MiB` | `56.8 KiB` | `203.339 ms` | `7.7 MiB` |
| `divrem-128` | `53.408 ms` | `8.9 MiB` | `1.9 MiB` | `1.9 KiB` | `21.274 ms` | `4.7 MiB` |
| `divrem-1024` | `49.321 ms` | `9.1 MiB` | `2.1 MiB` | `1.9 KiB` | `34.775 ms` | `4.9 MiB` |
| `divrem-8192` | `112.577 ms` | `11.7 MiB` | `14.5 MiB` | `37.2 KiB` | `174.004 ms` | `7.7 MiB` |
| `gcd-128` | `45.886 ms` | `7.7 MiB` | `791.8 KiB` | `960 B` | `7.729 ms` | `3.9 MiB` |
| `gcd-1024` | `53.865 ms` | `9.5 MiB` | `2.4 MiB` | `1.9 KiB` | `33.840 ms` | `5.3 MiB` |
| `gcd-8192` | `141.168 ms` | `11.9 MiB` | `16.1 MiB` | `37.2 KiB` | `139.174 ms` | `8.1 MiB` |
| `frac-128` | `82.078 ms` | `10.1 MiB` | `2.9 MiB` | `1.9 KiB` | `32.486 ms` | `6.0 MiB` |
| `frac-1024` | `64.787 ms` | `10.2 MiB` | `2.9 MiB` | `1.9 KiB` | `42.098 ms` | `6.2 MiB` |
| `frac-8192` | `133.012 ms` | `12.3 MiB` | `16.8 MiB` | `37.2 KiB` | `199.469 ms` | `8.5 MiB` |

### Remaining limits

- `Std.Math.BigInteger.Magnitude.Multiply` uses the schoolbook word product baseline; sub-quadratic multiplication (Karatsuba/Toom-Cook) is left as future optimization.
- Default `Limits` cap values at `MaxWords = 65536`, `MaxDecimalDigits = 1000000`, and `MaxScratchWords = 131072`.
- `BigInt.Parse` and `BigFraction.Parse` accept strict signed decimal input (`-` only, no `+`, whitespace, or separators).
- `src/fpas/std/math` now has 17 entries (lint `wide-directory` warning; limit is 15).
- See [language-gaps.md](../language-gaps.md) for `Std.Text.Utf8.Decode` purity (`FP3076`) and `var` parameters in `pure` functions (`FP3077`).
