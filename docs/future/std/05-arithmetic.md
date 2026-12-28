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
