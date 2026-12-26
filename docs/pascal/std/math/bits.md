# Std.Math.Bits

Import the unit with `uses Std.Math.Bits as Bits;`.
Pass a signed or unsigned integer of 8, 16, 32, 64 or 128 bits.
The type of `Word` sets the width. For signed values, the routines use the two's complement bit pattern.

| Routine | Result |
| --- | --- |
| `CountOnes(Word)` | Number of set bits as `uint64` |
| `Length(Word)` | Number of significant bits as `uint64`. Zero gives 0. A negative word uses the full width. |
| `LeadingZeros(Word)`, `TrailingZeros(Word)` | Number of zeros at the specified end as `uint64`. Zero gives the bit width. |
| `RotateLeft(Word, Distance)`, `RotateRight(Word, Distance)` | Rotate by the `uint64` distance modulo the bit width. |
| `Reverse(Word)` | Reverse all bits, including leading zeros. |
| `ReverseBytes(Word)` | Reverse the byte order. A single byte stays unchanged. |

Rotations and reversals return the same type as `Word`.
For example, `Bits.CountOnes(cast -1 as int8)` returns 8.
A left rotation of the byte `$81` by 9 positions gives `$03`.

For widths up to 64 bits, a release build can replace the selected routine with a [native word operation](../../program-structure/compiler/native-backend.md#scalar-ssa).
The portable implementation covers 128-bit words and builds without the optimization.
The [differential tests](../../program-structure/compiler/fpasm-tests.md) check both paths.

[Source](../../../../src/fpas/std/math/bits.fpas) ·
[Tests](../../../../tests/fpas/std/math/bits.fpas) ·
[Std.Math](../math.md)
