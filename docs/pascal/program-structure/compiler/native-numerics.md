# Native numbers and C values

The [native compiler](native-compiler.md) stores `float16`, `float32` and `float64` as raw bits in one word.
Unused high bits are zero. The runtime skips these words.
[Compact arrays](native-layout.md#object-kinds) store only the bytes of each element.

The runtime stores `int128`, `uint128`, `float128` and `decimal` in managed cells.
Each cell contains the format ID and two words of payload. A cell contains no references.

## Numeric operations

FPAS checks the format of each boxed operand. The result format determines whether the runtime allocates a cell.
It orders finite binary floats by sign and magnitude and treats both signed zeros as equal.
Decimal comparison scales the coefficient of the operand with the larger exponent.
The comparison stops as soon as the scaled coefficient exceeds the other coefficient.
Structural equality uses the same ordering for numeric fields and array elements.
The [comparison layout tests](../../../../tests/native/numerics/comparisonlayouts.fpas)
check the descriptor depth limit and the final payload of a large enum.
Dictionary indexes hash the numeric value. Signed zeros share a hash, as do
equal decimal keys with different scales.
The [numeric key fixture](../../../../tests/native/numerics/numeric_keys.fpas)
checks lookup, replacement, removal and snapshots with scalar floats, boxed numbers and compound keys.

FPAS converts binary floats and integers with an unsigned significand and a binary exponent.
Conversions between decimal and binary formats use an exact rational before rounding.
Conversion to an integer requires an integral value in the integer range.
If a nonzero value rounds to zero, the conversion reports a range error.

FPAS computes checked 128-bit integer operations on word pairs.
Adding or subtracting a one-word offset leaves the high word unchanged unless a carry or borrow occurs.
Multiplication splits only the two low words into 32-bit halves.
Division by a 32-bit integer carries the remainder into the next half-word.
For larger divisors, long division starts at the highest possible quotient bit.
The [wide integer tests](../../../../tests/native/numerics/wide_integers.fpas) cover word boundaries, signed limits, overflow and zero divisors.

The software routines compute binary and decimal arithmetic with exact integer coefficients.
Each routine rounds once to nearest with ties to even and preserves signed zeros and subnormal values.
Arithmetic uses caller-owned scratch storage. Large cross-radix conversions allocate temporary limbs.
The emitter uses scalar SSE2 for `float32` with ties-to-even, masked exceptions, and subnormals.
If the processor uses other settings, FPAS performs the operation with integer arithmetic.

FPAS formats numeric values for assertion reports and debugger previews.
See [numeric support](../runtime/runtime-support.md#numeric-support) for display precision and notation.
The native runtime reports numeric failures through the managed unwind path.
The C numeric library serves the bootstrap compiler and the IR backend.

| Source | Responsibility |
| --- | --- |
| [numbers.fpas](../../../../src/fpas/runtime/native/runtime/numbers.fpas) | Numeric dispatch, addition, subtraction and status checks |
| [numbers/representation.fpas](../../../../src/fpas/runtime/native/runtime/numbers/representation.fpas) | Cell validation, boxing, and exact bits |
| [numbers/ordering.fpas](../../../../src/fpas/runtime/native/runtime/numbers/ordering.fpas) | Numeric ordering and dictionary key hashing |
| [numbers/conversion.fpas](../../../../src/fpas/runtime/native/runtime/numbers/conversion.fpas) | Conversions within the integer and binary formats |
| [numbers/decimalcast.fpas](../../../../src/fpas/runtime/native/runtime/numbers/decimalcast.fpas) | Decimal conversions and cross-radix scratch storage |
| [numbers/display.fpas](../../../../src/fpas/runtime/native/runtime/numbers/display.fpas) | Diagnostic number formatting |
| [numbers/limbs.fpas](../../../../src/fpas/runtime/native/runtime/numbers/limbs.fpas) | Unsigned multi-word arithmetic |
| [numbers/real.fpas](../../../../src/fpas/runtime/native/runtime/numbers/real.fpas) | Real arithmetic and finite encoding |
| [numbers/rounding.fpas](../../../../src/fpas/runtime/native/runtime/numbers/rounding.fpas) | Radix scaling and rounding |
| [wideinteger.fpas](../../../../src/fpas/runtime/native/runtime/wideinteger.fpas) | 128-bit arithmetic and bit operations |
| [widebits.fpas](../../../../src/fpas/runtime/native/runtime/widebits.fpas) | Arithmetic and shifts on two words |
| [Runtime numeric entry points](../runtime/runtime-abi.md) | Numeric dispatch arguments and scratch storage |
| [numbers.h](../../../../src/bootstrap/runtime/numbers.h) | Storage formats and numeric dispatch for the emitter |

## C value conversion

The x86-64 emitter arranges integer and vector registers and stack arguments.
FPAS checks strings for embedded zero bytes before it passes the borrowed text address.
An immutable string records a successful check for subsequent calls.
The managed frame keeps each borrowed string live throughout the call.

FPAS passes `float32` and `float64` values as raw bits and checks whether each float result is finite.
An optional C pointer maps `None` to C `NULL` and a nonzero address to `Some`.
Returning `NULL` for a non-null `cpointer` reports `FP5206`.

The [FPAS library loader](native-libraries.md) loads the library and resolves symbols.
A bounded cache stores successful symbol lookups.
See [C imports](../../language/functions/c-imports.md) for the value and ABI contract.

| Source | Responsibility |
| --- | --- |
| [foreign.fpas](../../../../src/fpas/runtime/native/runtime/foreign.fpas) | FPAS validation, C value conversion, and saved error codes |
| [foreign/text.fpas](../../../../src/fpas/runtime/native/runtime/foreign/text.fpas) | UTF-16 and wide-string conversion for C text boundaries |
| [x64/foreign.c](../../../../src/bootstrap/codegen/x64/foreign.c) | System V and Microsoft x64 argument and result placement |

The [floating-format fixture](../../../../tests/native/numerics/floating_formats.fpas) checks rounding,
subnormal values, signed zeros, decimal ordering, and range failures.
On Linux it also checks `float32` arithmetic with the processor set to round upward.
The [numeric rounding fixture](../../../../tests/native/numerics/numeric_rounding.fpas) checks ties
at the `decimal` and `float128` precision and at their smallest subnormal values.
It also checks cross-radix conversion at the `float128` subnormal limit.
The [calling convention fixture](../../../../tests/native/ffi/calling_convention.fpas) checks
mixed register and stack arguments and non-finite results.
