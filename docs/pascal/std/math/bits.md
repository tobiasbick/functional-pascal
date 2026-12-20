# Std.Math.Bits

Use `Std.Math.Bits` for bit operations on `uint64` words. Import the unit
with `uses Std.Math.Bits as Bits;`. All results are `uint64`.

| Routine | Result |
| --- | --- |
| `CountOnes(Word)` | Number of set bits |
| `Length(Word)` | Number of bits needed to represent the word. Zero uses zero bits. |
| `LeadingZeros(Word)`, `TrailingZeros(Word)` | Number of zero bits at one end. Zero has 64 at either end. |
| `RotateLeft(Word, Distance)`, `RotateRight(Word, Distance)` | Rotation by `Distance mod 64` bits |
| `Reverse(Word)` | Word with all 64 bits in reverse order |
| `ReverseBytes(Word)` | Word with its eight bytes in reverse order |

[Source](../../../../src/fpas/std/math/bits.fpas) ·
[Tests](../../../../tests/fpas/std/math/bits.fpas) ·
[Std.Math](../math.md)
