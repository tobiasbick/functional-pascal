# Std.Math.Integer

Use `Std.Math.Integer` for integer arithmetic.
Import the unit with `uses Std.Math.Integer as Integer;`.

## Explicit overflow handling

Both operands must have the same [integral type](../../language/types/generics.md#type-constraints),
signed or unsigned, from 8 through 128 bits. The compiler infers `T` from the operands.

| Operation | Return the low N bits as `T` | Return `option of [T]` |
| --- | --- | --- |
| Addition | `WrappingAdd(Left, Right)` | `CheckedAdd(Left, Right)` |
| Subtraction | `WrappingSubtract(Left, Right)` | `CheckedSubtract(Left, Right)` |
| Multiplication | `WrappingMultiply(Left, Right)` | `CheckedMultiply(Left, Right)` |

Wrapping computes modulo 2^N for an N-bit type and interprets signed results
in two's complement. Checked routines return `Some(value)` for an exact result
and `None` on overflow or underflow. For example, with `A: uint8` equal to 255
and `B: uint8` equal to 1, `Integer.WrappingAdd(A, B)` returns 0 and
`Integer.CheckedAdd(A, B)` returns `None`. Ordinary `A + B` still fails with `FP5101`.

For widths up to 64 bits, a release build can use a [native word operation](../../program-structure/compiler/native-backend.md#scalar-ssa) for each wrapping routine.
The portable implementation covers 128-bit values and builds without the optimization.
See the [boundary tests for all ten types](../../../../tests/fpas/compiler/integer_overflow.fpas) and the [benchmark comparison](../../program-structure/compiler/fpasm-benchmarks.md).

## Other integer operations

| Routine | Result |
| --- | --- |
| `Magnitude(Value)` | Absolute magnitude as `uint64`, including for the minimum `int64` |
| `Sign(Value)` | `int64` value -1, 0, or 1 |
| `Min(Left, Right)`, `Max(Left, Right)` | Smaller or greater signed value |
| `Clamp(Value, Low, High)` | Signed value restricted to `[Low, High]`. Requires `Low <= High`. |
| `Gcd(Left, Right)` | Greatest common divisor. `Gcd(0, 0)` returns 0. |
| `Lcm(Left, Right)` | Least common multiple. Either zero argument makes the result 0. |
| `Sqrt(Value)` | Greatest integer whose square is at most `Value` |
| `Factorial(Value)` | Product of the integers from 1 through `Value`, with `Factorial(0) = 1` |
| `Permutations(Total, Count)` | Number of ordered selections without replacement |
| `Combinations(Total, Count)` | Number of unordered selections without replacement |

From `Gcd` onward, the routines accept and return `uint64`. Both selection
routines return zero for `Count > Total`, and one for `Count = 0`.
Products and result conversions use checked arithmetic. Supply arguments
whose result fits in `uint64`. For example, `Factorial(20)` fits and
`Factorial(21)` reports overflow.

[Source](../../../../src/fpas/std/math/integer.fpas) ·
[Tests](../../../../tests/fpas/std/math/integer.fpas) ·
[Std.Math](../math.md)
