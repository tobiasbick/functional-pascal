# FPASM units

An FPASM unit contains typed routines for small loops and arithmetic.
The compiler checks their operands, selects x86-64 instructions and allocates registers.
The caller uses a normal FPAS import and the native FPAS calling convention.
Start with [a runnable byte search](../../agents/fpasm.md) or look up [a mnemonic](#operations).

## Files and declarations

Save the unit in a file with the `.fpasm` suffix.
Use the [unit path](../projects/units.md) for its qualified name.
For example, `ByteScan.X64` uses `bytescan/x64.fpasm`.
If both `bytescan/x64.fpas` and `bytescan/x64.fpasm` exist, the compiler reports a name conflict.
Use different unit names for portable FPAS and FPASM implementations.
Use [target directives](../../language/basics/target-directives.md) to select an import at compile time.
For CPU selection at run time, declare [variants](#cpu-variants) in one FPASM unit.

The file starts with a unit heading and ends with `end unit;`.
Declare at least one function or procedure. Omit `public` for a helper that only this unit can call.
Use `//` comments and the usual FPAS signatures. The [grammar](../../../specs/grammar.ebnf) has separate start rules for the two file types.
A unit can import `Std.Execution.Atomics` once for its [cell types](#atomic-cells).
Keep other imports, globals, user types, generic parameters, contracts and external declarations in the FPAS caller.

| Type | Parameter | Function result | Register or block parameter |
| --- | --- | --- | --- |
| `boolean` | Value | Yes | Yes |
| `int8`, `int16`, `int32`, `int64` | Value | Yes | Yes |
| `uint8`, `uint16`, `uint32`, `uint64` | Value | Yes | Yes |
| `float32`, `float64` | Value | Yes | Yes |
| `array of T` for a scalar above | Read-only or `var` span | No | No |
| `A.I32`, `A.U32`, `A.I64`, `A.U64` | Shared cell reference | No | No |
| `v16u8` | No | No | Yes |
| `v32u8` | No | No | Only in a body that requires `avx2` |

## CPU variants

Declare one baseline body without an annotation.
To add a variant, repeat the heading and put `@Target.Features('avx2')` before it.
Use the same visibility, parameter names, modes, types and result in each declaration.
A private helper can also have variants.
Each body has its own entry block, labels and registers.

Write one single-quoted list of lowercase names. Separate names with a comma without spaces.
Each list must add at least one feature to the next smaller set.
For example, `'avx2'` and `'avx2,fma'` form a valid chain. The sets `'avx2'` and `'popcnt'` do not.
Declaration order and the order of names in a list have no effect.
The checker rejects empty lists, unknown names, repeated names and duplicate sets.

| Feature | Effect in this body |
| --- | --- |
| `avx2` | Permit 32-byte vectors. Require OS support for XMM and YMM state. |
| `fma` | Require FMA and OS support for AVX state. Multiply and add still round separately. |
| `popcnt` | Use `POPCNT` for population counts. |
| `bmi1` | Use `TZCNT` for trailing zeros. |
| `lzcnt` | Use `LZCNT` for leading zeros. |

Each call enters one routine. The [runtime CPU check](native-vector-loops.md#runtime-cpu-selection) selects the most specific supported set.
If no set matches, the call runs the baseline. Both `FPAS_SIMD=scalar` and `FPAS_SIMD=sse2` select the baseline.
The baseline can use `v16u8` on both x86-64 targets.
Call helpers by name. A call cannot bypass the feature check or request a particular body.

The compiler checks all bodies on every host and combines their effects, including calls to helpers.
The author must preserve results, rounding, writes and errors across bodies.
Compare the same inputs in all modes. See [the search kernel](../../../../src/fpas/std/bytes/scan.fpasm) for a complete example.

## Blocks and control flow

Write `begin` and start with `block entry:`. The entry block has no parameters.
Give each subsequent block a unique name. Every block must be reachable.
Write one label or instruction per line. End only the import, routine heading, `end function`, `end procedure` and unit delimiters with semicolons.

Define a register with its type, as in `%next: uint64 := u64.add %i, 1`.
A register name starts with `%`. A routine parameter has no prefix.
Define each register once in the routine. Give it a different name from each routine parameter.
An instruction must follow the definition of its inputs on every path from entry.
At a merge, declare block parameters such as `block test(%i: uint64):`.
Each incoming edge supplies values with the declared types, in order.

End each block with one of these instructions.

| Form | Effect |
| --- | --- |
| `jump test(%next)` | Pass the next index to `test`. Omit parentheses for a target without parameters. |
| `branch %ok, found(%i), missing` | Take the first edge when the Boolean is true. Otherwise take the second. |
| `return %value` | Return a scalar from a function. A literal or a parameter can also supply the result. |
| `return` | Leave a procedure. |
| `trap 'invalid input'` | Stop with `FP5103` and the message at the instruction line. |

Call a routine in the same unit with `call Fill(var Data, %byte)`.
For a function, bind its result with `%x: uint32 := call Count(%mask)`.
Keep the parentheses for a call without arguments.
Calls preserve the declared span access and propagate writes and atomic effects to the caller.
An FPASM routine cannot call an ordinary FPAS routine, allocate a managed value or retain a reference.

## Operations

Use a register, a parameter or a literal in each value slot.
The expected type determines the literal range. Write conversions explicitly.
Use the short prefixes `u8`, `u16`, `u32`, `u64`, `i8`, `i16`, `i32`, `i64`, `f32` and `f64` only in mnemonics.
For example, `u32.add` has two `uint32` operands and a `uint32` result.

### Integers

The prefix fixes the type of every operand, including a shift count.
The result has the same type except for comparisons, which return `boolean`.

| Suffix | Inputs | Meaning |
| --- | --- | --- |
| `add`, `sub`, `mul` | Two integers | Keep the low bits of the result at the declared width. |
| `mul_hi` | Two integers | Return the upper half of the full product with the specified signedness. |
| `and`, `or`, `xor` | Two integers | Apply the operation to each pair of bits. |
| `not` | One integer | Invert all bits. |
| `shl`, `shr` | Value and count | Shift left or right. Fill the empty bits with zeros. |
| `sar` | Signed value and count | Shift right and copy the sign bit. |
| `rotl`, `rotr` | Value and count | Rotate left or right. |
| `bswap` | One integer | Reverse the byte order. A byte stays unchanged. |
| `popcnt` | One unsigned integer | Count the set bits. |
| `lzcnt`, `tzcnt` | One unsigned integer | Count leading or trailing zeros. Zero gives the bit width. |
| `eq`, `ne` | Two integers | Test equality or inequality. |
| `ult`, `ule`, `ugt`, `uge` | Two unsigned integers | Compare in unsigned order. |
| `slt`, `sle`, `sgt`, `sge` | Two signed integers | Compare in signed order. |

Shifts and rotations reduce the count modulo the bit width.
The compiler also recognizes [portable bit operations](../../std/math/bits.md) and [wrapping arithmetic](../../std/math/integer.md#explicit-overflow-handling) in ordinary release builds.

### Floats

Use `add`, `sub`, `mul` and `div` with two operands or `sqrt` with one.
The `f32` and `f64` prefixes set the precision of the operands and the result.
The ordered comparisons `oeq`, `one`, `olt`, `ole`, `ogt` and `oge` return false if either operand is NaN.
Intermediate values can be infinite or NaN. A float store or return checks the value first.
A nonfinite value stops execution at that instruction with `FP5101`.

### Constants, selection and conversion

| Example | Rule |
| --- | --- |
| `const<uint8> 255` | Bind one literal of the scalar type. |
| `select<uint32> %ok, %a, %b` | Choose the first value for true and the second for false. Both values have the named register type. |
| `i64.from_u64 %bits` | Change integer signedness at the same width. |
| `u64.zext_u32 %mask` | Widen an unsigned input and fill high bits with zeros. |
| `i64.sext_i8 %delta` | Widen a signed input and fill high bits with the sign bit. |
| `u8.trunc_i32 %word` | Keep the low bits in a narrower integer. |
| `f32.bits_to_u32 %x`, `u32.bits_to_f32 %bits` | Copy bits between a float and an unsigned integer of the same width. Both directions also accept 64 bits. |
| `f64.cast_i32 %sample` | Convert a signed 32-bit sample to its exact `float64` value. |
| `f32.cast_f64 %x` | Round a `float64` value to `float32`. |
| `i32.cast_f64 %x` | Require an exact integer in the `int32` range. |

### Checked numeric conversions

Write `target.cast_source` with the short prefixes of the two numeric types.
All signed and unsigned integers through 64 bits, `float32` and `float64` can be the source or target.
The operand must have the declared source type. The result register must have the target type.
Boolean values, vectors and spans do not have numeric casts.

The [FPAS conversion rules](../../language/basics/primitive-types.md#conversions) apply at the instruction.
An integer result must be exact and in range. For example, `i8.cast_f64 127.0` gives 127.
Values of 127.5 and 128.0 both fail.
A float result rounds to the nearest value, with ties to even.
The conversion preserves signed zero and permits subnormal results.
It rejects a nonfinite input, overflow to infinity and a nonzero value that rounds to zero.
An invalid conversion raises `FP5101` even if the program never uses the result.
For example, `u8.cast_i32 -1` fails. The bit operation `u8.trunc_i32 -1` gives 255.

### Atomic cells

Declare `uses Std.Execution.Atomics as A;` after the unit heading.
Create the [shared cell](../../std/execution/atomics.md) in FPAS and pass the reference by value.
For example, `Counter: A.I32` accepts a signed 32-bit cell.
The type determines every integer input and result of the access. Omit type arguments.
The first operand must name a matching cell parameter. A helper can take the same reference.
A cell cannot cross a block edge as a register, become a span or supply a kernel result.

| Instruction for `Counter: A.I32` | Result and order |
| --- | --- |
| `%x: int32 := atomic.load Counter` | Acquire the current value. |
| `atomic.store Counter, %x` | Release the new value. |
| `%old: int32 := atomic.exchange Counter, %x` | Replace the value with `%x`. Return the old value with acquire-release ordering. |
| `%old: int32 := atomic.fetch_add Counter, -1` | Add modulo the payload width. Return the old value with acquire-release ordering. |
| `%old: int32 := atomic.compare_exchange Counter, %expected, %desired` | Return the old value. Write `%desired` exactly on equality with `%expected`. Success has acquire-release ordering. Failure has acquire ordering. |
| `atomic.fence` | Issue a sequentially consistent fence. |
| `cpu.pause` | Give the CPU a spin hint. No synchronization or scheduler yield. |

Each operation is impure, even if its result is unused.
Effects propagate through helpers and CPU variants. A contract or parallel initializer cannot call the routine.
Use the [ticket example](../../agents/fpasm.md#share-an-integer-between-workers) or inspect the [lowering and raw memory rules](atomics.md).
See [measurements](atomic-benchmarks.md) to compare a kernel with the direct FPAS operations.

### Checked spans

A span borrows the payload address and the element count of an array for the duration of a call.
The caller keeps the array alive. A helper can receive a span from its caller.
The code cannot store the span itself or return it.

| Instruction | Rule |
| --- | --- |
| `span.len Data` | Return the element count as `uint64`. |
| `span.load<T> Data, %i` | Read the scalar or vector at the `uint64` element index. |
| `span.store<T> Data, %i, %x` | Write to a `var` span. The value has type `T`. |

The scalar or lane type must match the element type.
A scalar needs one element. A vector needs 16 or 32 bytes.
The length must cover all lanes and the index must be at most the length minus the lane count.
This rule also covers an empty span and the largest unsigned index.
A failed access raises `FP5101` before it reads or writes a lane.

On x86-64, the compiler can combine two, four or eight descending byte reads into one little-endian word load.
The code must read consecutive bytes from the same span, extend each byte, shift it into position and combine the parts with OR.
The compiler keeps the individual reads when an intermediate value has another use or when you debug the program.
The combined load checks the byte range before it reads memory.
A failure identifies the first invalid read in source order, even when the index wraps.

Read-only parameters can share a location.
For a `var` parameter, pass a location that is separate from all other array arguments.
The compiler reports a known overlap as `FP3062`. A dynamic overlap raises `FP5102` before the body runs.
Different locations can initially hold the same array. The compiler and runtime separate shared storage before a write.
The original array stays unchanged in other bindings.
See [exclusive access](../../language/functions/var-parameters.md#exclusivity-and-overlap-checks).

The caller evaluates arguments and their index expressions once, in source order.
The [FPAS borrow rule](../../language/functions/var-parameters.md#exclusivity-and-overlap-checks) also applies here.
After a `var` argument borrows a binding, a later argument cannot read that binding.
The entry code prepares all writable arrays before it takes any payload address.
Each array owns one contiguous allocation. A slice produces a separate array.
FPASM has no argument type for a partial view into that allocation.
Consequently, two nonempty array payloads can overlap only if they belong to the same object.
The runtime checks exclusivity along the full path, including shared parents, deferred releases and weak references.
It copies a shared payload and stores the copy in the caller's location.
The entry keeps all owners live while helpers use address and length pairs.
The compiler records a use of the owners at each exit and each loop back edge.
This keeps temporary arrays alive in a loop that can end only when a checked operation fails.

### Byte vectors

`v16u8` contains 16 lanes of type `uint8`. `v32u8` contains 32 lanes and requires `avx2`.
Lane 0 corresponds to the lowest address. A vector load or store accepts an unaligned address.
Use the same vector type for both operands and the result of a binary vector operation.

| SSE2 | AVX2 | Result |
| --- | --- | --- |
| `v16u8.splat` | `v32u8.splat` | Repeat one byte in all lanes. |
| `v16u8.eq` | `v32u8.eq` | Set each lane to 255 for equal bytes or 0 for different bytes. |
| `v16u8.or` | `v32u8.or` | Combine the bits of corresponding lanes. |
| `v16u8.add` | `v32u8.add` | Add corresponding bytes modulo 256. |
| `v16u8.movemask` | `v32u8.movemask` | Copy bit 7 of lane `i` to bit `i` of a `uint32`. |

For a 16-byte vector, mask bits 16 to 31 are zero. The 32-byte form uses all 32 bits.
Use `u32.tzcnt` on a nonzero mask to find the first matching lane.
See the [SSE2 search](../../../../benchmarks/fpasm/bytescan/x64.fpasm) for a complete loop with a scalar tail.

### Native code

All variants share a call boundary and a single SSA graph.
The verifier requires a successful AVX2 check on every path to each 32-byte operation and block argument.
At a join it keeps only features that all incoming paths guarantee.

The allocator shares registers 2 through 15 between XMM and YMM values. It reserves registers 0 and 1 for temporaries.
On Windows the function saves and restores the lower 128 bits of each used register from XMM6 through XMM15.
On Linux all vector registers are caller-saved. Values that must survive a call spill on either target.
A spill uses two untraced stack words for XMM or four for YMM.
The baseline uses `MOVDQA` for aligned XMM slots.
On paths that use YMM registers, the encoder uses VEX for both vector widths and `VMOVDQU` for spills.
The encoder reads the source byte of `splat` and writes the result of `movemask` directly in the assigned registers.
For a spilled operand it uses a temporary register.
On paths with YMM registers it emits `VZEROUPPER` before calls, traps and returns.

The encoder uses the assigned base, index and value registers for scalar and vector memory operations.
It tests the index before it calculates the address unless it can prove that all elements fit.
For a vector, the check first subtracts the lane count from the length. It rejects a borrow or an index above the result.

### Bounds checks

The compiler uses the final verified SSA graph. Debug builds keep the checks.
A proof must hold on every path to the access. It uses the same SSA length and index as the access.

- A strict unsigned bound such as `index < length` proves a scalar access.
  The compiler also recognizes the false branch of `index >= length` and comparisons with the operands exchanged.
- A successful load or store proves the same interval for later accesses on that path.
  An offset and all lanes must fit in the interval. A 32-byte read can cover a 16-byte write at offset 16.
- For `length - index >= width`, the compiler also proves `index <= length`.
  An initial value can be zero, the length, an index bounded earlier or the unsigned minimum of a start and the length.
  Each loop increment must fit in the width that its branch guarantees. The length must stay constant in the loop.
  This permits a 16-byte tail after a loop with a 32-byte step.
- For `index <= length - width` with a constant width, the compiler first needs an independent proof of `length >= width`.
  This lets a loop compute the last valid start once without an unsigned subtraction that wraps.
- An unrelated count, an unchecked join or a sum such as `index + width` that can wrap gives no proof.

In release builds the compiler can check a complete loop of 16-byte or 32-byte groups at entry.
The loop must use a single counter and continue while `next < limit`.
The difference between the limit and the initial index must be positive and divisible by the step.
For each span, the compiler checks `limit <= length` and `base <= length - limit`.
If any test fails, the loop uses its original checks. It can still succeed, for example on a partial final count.
If an access fails, earlier writes remain visible and the diagnostic identifies the first failing instruction.

See [bounds checks and loop placement](fpasm-ranges.md) for measurements and examples.

## Checking and tools

Run `fpas check search.fpasm` for a single unit. Build a program or project that imports it.
Use `fpas fmt` for both file types. Run `fpas doc fpasm` for the installed guide.
Use `fpas query definition` or `fpas query refs` to follow calls between files.
For a routine with variants, `fpas doc` and [source queries](../cli/source-queries.md) show one symbol and its feature sets.

| Diagnostic | Check |
| --- | --- |
| `FP3201` | Unit declarations, signatures, feature lists, variant headings and local call targets |
| `FP3202` | Entry, reachability, terminators, branch targets and register definitions |
| `FP3203` | Mnemonics, required features, operand types, literal ranges and argument counts |
| `FP3204` | Span access, element types, write permission and atomic cell operands |

The self-hosted compiler checks and emits FPASM.
Keep the C [bootstrap](../build/bootstrap.md) dependency tree in FPAS.
Use the [test matrix](fpasm-tests.md) and the [benchmark results](fpasm-benchmarks.md) to check a change.

## Compiler sources

- The [parser](../../../../src/fpas/compiler/compiler/syntax/fpasm/parser.fpas) reads each instruction into the shared syntax tree.
- The [annotation reader](../../../../src/fpas/compiler/compiler/syntax/fpasm/variants.fpas) uses the [feature names](../../../../src/fpas/compiler/compiler/source/target/features.fpas).
  The [variant checker](../../../../src/fpas/compiler/compiler/semantic/fpasm/variants.fpas) groups declarations before the compiler restores cached analysis.
- The semantic driver checks [signatures](../../../../src/fpas/compiler/compiler/semantic/fpasm/signatures.fpas), [control flow](../../../../src/fpas/compiler/compiler/semantic/fpasm/dominance.fpas), [instructions](../../../../src/fpas/compiler/compiler/semantic/fpasm/verify.fpas), [operand types](../../../../src/fpas/compiler/compiler/semantic/fpasm/operands.fpas) and the [operation catalog](../../../../src/fpas/compiler/compiler/semantic/fpasm/catalog.fpas).
- [Helper calls](../../../../src/fpas/compiler/compiler/semantic/fpasm/calls.fpas) and [caller locations](../../../../src/fpas/compiler/compiler/semantic/expressions/calls/kernelaliases.fpas) use the ordinary call and borrow checks.
- [Lowering](../../../../src/fpas/compiler/compiler/lowering/fpasm.fpas) builds the graph from [block edges](../../../../src/fpas/compiler/compiler/lowering/fpasm/blocks.fpas), [values](../../../../src/fpas/compiler/compiler/lowering/fpasm/values.fpas) and [operations](../../../../src/fpas/compiler/compiler/lowering/fpasm/operations.fpas).
- The [call boundary](../../../../src/fpas/compiler/compiler/lowering/fpasm/boundary.fpas) keeps the roots live and passes the address and count to helpers. The [SSA verifier](../../../../src/fpas/compiler/compiler/ssa/kernelcheck.fpas) checks the internal types.
  [Feature analysis](../../../../src/fpas/compiler/compiler/ssa/featureguards.fpas) tracks successful checks through branches and loops.
- The [CPU probe](../../../../src/fpas/compiler/compiler/backend/x64/machine/cpu.fpas) supplies the cached mask for variants and automatic loops.
  The [VEX encoder](../../../../src/fpas/compiler/compiler/backend/x64/vex.fpas) handles optional vector instructions.
- The x86-64 backend emits [scalar operations](../../../../src/fpas/compiler/compiler/backend/x64/machine/kernels.fpas), [checked spans](../../../../src/fpas/compiler/compiler/backend/x64/machine/spans.fpas) and [SSE2 and AVX2 byte vectors](../../../../src/fpas/compiler/compiler/backend/x64/machine/bytevectors.fpas).
- The [packed load pass](../../../../src/fpas/compiler/compiler/ssa/passes/packedloads.fpas) recognizes little-endian word assembly in FPASM.
- The [range analysis](../../../../src/fpas/compiler/compiler/ssa/spanranges.fpas) proves individual accesses.
  The [loop guards](../../../../src/fpas/compiler/compiler/backend/x64/machine/spanloops.fpas) select a checked or a fast loop at entry.
- The [XMM encoder](../../../../src/fpas/compiler/compiler/backend/x64/xmm.fpas) handles registers and spills.
  The [machine code stage](native-backend.md#machine-code-stage) emits scaled memory operands.
- FPAS and FPASM share the [numeric conversion encoder](../../../../src/fpas/compiler/compiler/backend/x64/machine/conversions.fpas).
  It converts integers directly to the target precision and checks float-to-integer conversions with a round trip.
