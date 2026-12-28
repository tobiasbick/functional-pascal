# Native integer operations

The [x86-64 backend](native-backend.md#x64-lowering) selects instructions from the operation, integer width and register allocation.
FPAS and FPASM share [operand selection](../../../../src/fpas/compiler/compiler/backend/x64/machine/operands.fpas).
The operation determines whether the code must check for overflow.

## Operand selection

The [encoder](../../../../src/fpas/compiler/compiler/backend/x64/encoding.fpas) omits copies between identical registers.
For memory operands, it uses the shortest displacement that preserves the address.
An address through `RBP` or `R13` needs an explicit displacement even at offset zero.
An address through `RSP` or `R12` needs a scale, index and base byte.

For commutative operations, the encoder can exchange the two input locations after evaluation.
This allows it to reuse the destination and read the other input from a register, a frame slot or an immediate.
It keeps narrow results in `RAX` until the width and range checks finish.
For an addition or subtraction that needs no overflow flags, `LEA` can combine a register and a signed displacement in a new register.

Signed multiplication and wrapping products can use `IMUL` with a register, memory operand or sign-extended immediate.
Checked signed products test the overflow flag.
Checked unsigned products use `MUL` and test the carry flag.
Wrapping products keep the low bits.

A mask that keeps the low 8 or 16 bits can use a zero-extending register move.
A 32-bit register write clears the upper half, even when the source and destination are the same register.
For shifts by a known distance, the encoder omits a shift by zero and uses the short instruction for a shift by one.
FPAS checks the shift distance against the operand width. FPASM reduces the distance modulo the width.

## Integer range checks

For a positive constant divisor `2^k`, the compiler can replace `div` with a logical right shift
by `k` and `mod` with a mask of `2^k - 1`. This applies to `uint64` and to nonnegative
`int64` values such as lengths, zero-based ascending counters and values masked below the sign bit.
A divisor of one also works for negative dividends. Other signed divisions retain truncation
toward zero. Division by zero and signed overflow keep their original diagnostics.

Within one block, a remainder can reuse the previous integer quotient if both operations have the same operands.
The division has already checked the divisor and the result.
For 64-bit words, the compiler can then compute `N - (N div D) * D` with a word product and subtraction.
It keeps the division in place to preserve the first failing instruction.

The [guarded arithmetic pass](../../../../src/fpas/compiler/compiler/ssa/passes/guardedarithmetic.fpas) uses the condition on the only edge into a block.
For a 64-bit addition, subtraction or product with a constant, both ends of the permitted range must fit the result type.
An unsigned difference also fits when the comparison orders the operands.
The [tests](../../../../tests/fpas/compiler/unit/ssaguardedarithmetic.fpas) check both branch directions, overflow at either end, joins, narrow integers and debug builds.

## Division by constants

The [constant divisor encoder](../../../../src/fpas/compiler/compiler/backend/x64/machine/fixeddivision.fpas) uses the magnitude of the divisor.
It negates the quotient for a negative divisor. The remainder keeps the sign of the dividend.
Zero and signed division by −1 keep their existing checks.
For an unsigned divisor greater than 2⁶³, a comparison selects a quotient of zero or one.

For a power of two, a negative dividend needs a bias of one less than the divisor.
The arithmetic right shift then rounds toward zero.
For a remainder, the code masks the biased dividend and subtracts the bias.

For other divisors `D`, the compiler computes a multiplier `M = ceil(2^(64 + s) / D)`.
It doubles a quotient and residue to test successive shifts `s`.
The excess `M × D − 2^(64 + s)` must be at most `2^s` for unsigned words or less than `2^(s + 1)` for signed words.
This bounds the error in the scaled quotient to less than `1 / D` for every dividend.

For a multiplier that fits one word, the high half of the product and the shift give the quotient for nonnegative inputs.
For negative inputs, adding one corrects the downward rounding, including exact multiples.
An unsigned multiplier can require a 65th bit.
In that case, let `H` be the high word of the product of dividend `N` and the low word of `M`.
The code computes `H + ((N - H) shr 1)` to include the extra bit and perform the first shift without overflow.
It then applies the remaining shifts.

For `mod`, the code subtracts the product of the quotient and the divisor from the dividend.
The [SSA pass](native-backend.md#scalar-ssa) can reuse an earlier quotient even when the divisor is a variable.

## Correctness checks

The [integer fixture](../../../../tests/native/numerics/ssa_integer_arithmetic.fpas) compares constant and variable divisors near zero and at the signed and unsigned limits.
The [native tests](../../../../tests/native/numerics/scalarssa.fpas) also check masks, shift distances and overflow in signed, unsigned and narrow products.
The [integer benchmarks](../cli/benchmarks.md#workloads) measure products, signed and unsigned time conversions and identifier calculations separately.
