# `.fpasm` syntax and type model

This plan defines the file structure, type rules, safety model, and operation catalog of a `.fpasm` unit.
Return to the [`.fpasm` overview](README.md) for architectural goals and phase ordering.

## Design goals for agents

- **One canonical form:** Every operation has one mnemonic and one fixed operand order. There is no expression nesting, no operator precedence, and no implicit conversion.
- **Explicit types on every binding:** Every virtual register declaration names its exact type (`%sum: uint64 := ...`).
- **Typed literals by slot:** An integer or float literal operand takes the exact type of its operand slot. A literal that does not fit the slot type is an error.
- **Compatible unit header:** Reuse the FPAS `unit` heading, `//` comments, `#if` target directives, annotations, and `public` routine signatures. A caller cannot tell a `.fpasm` export apart from a `.fpas` export.

## File structure

A `.fpasm` file contains one unit heading, optional `#if` target sections, one or more `function` or `procedure` declarations, and `end unit;`.
A `.fpasm` unit has no `uses` clauses, no global variables, and no `record`, `enum`, or `error` declarations.

The example finds the first index of a byte value.
The automatic vectorizer cannot express this kernel, because it needs a lane mask and an early exit.

```text
// [Documentation](../../../docs/pascal/program-structure/compiler/fpasm.md)

unit Std.Text.Bytes.X64;

// Return the index of the first element of Bytes that equals Value.
// Return -1 if no element matches.
public function IndexOfByte(Bytes: array of uint8; Value: uint8): int64;
begin
  block entry:
    %n: uint64 := span.len Bytes
    %needle: v16u8 := v16u8.splat Value
    jump chunk_test(0)

  block chunk_test(%i: uint64):
    %rem: uint64 := u64.sub %n, %i
    %has16: boolean := u64.uge %rem, 16
    branch %has16, chunk, tail_test(%i)

  block chunk:
    %v: v16u8 := span.load<v16u8> Bytes, %i
    %eq: v16u8 := v16u8.eq %v, %needle
    %mask: uint32 := v16u8.movemask %eq
    %hit: boolean := u32.ne %mask, 0
    branch %hit, chunk_found, chunk_next

  block chunk_found:
    %lane32: uint32 := u32.tzcnt %mask
    %lane: uint64 := u64.zext_u32 %lane32
    %at: uint64 := u64.add %i, %lane
    %result: int64 := i64.from_u64 %at
    return %result

  block chunk_next:
    %next: uint64 := u64.add %i, 16
    jump chunk_test(%next)

  block tail_test(%j: uint64):
    %more: boolean := u64.ult %j, %n
    branch %more, tail_step, missing

  block tail_step:
    %b: uint8 := span.load<uint8> Bytes, %j
    %same: boolean := u8.eq %b, Value
    branch %same, tail_found, tail_next

  block tail_found:
    %index: int64 := i64.from_u64 %j
    return %index

  block tail_next:
    %step: uint64 := u64.add %j, 1
    jump tail_test(%step)

  block missing:
    return -1
end function;

end unit;
```

Private helper routines omit `public`.
Other routines in the same unit call them with `call`.

## Type system

### Boundary types

Routine signatures accept only types that need no ARC management inside the body:

| Category | Allowed FPAS types | Passing mode |
| --- | --- | --- |
| Boolean | `boolean` | Value |
| Signed integers | `int8`, `int16`, `int32`, `int64` | Value |
| Unsigned integers | `uint8`, `uint16`, `uint32`, `uint64` | Value |
| Binary floats | `float32`, `float64` | Value |
| Raw C pointer | `cpointer` | Value |
| Flat scalar array | `array of T` where `T` is an integer, float, or `boolean` type above | Value (read-only borrow) or `var` (exclusive mutable borrow) |

Return types allow `boolean`, `int8` through `int64`, `uint8` through `uint64`, `float32`, `float64`, and `cpointer`.
The checker rejects `string`, `decimal`, `float128`, `int128`, `uint128`, `option`, `result`, `record`, `enum`, nested arrays, dictionaries, and callable types at the boundary.

### Body-only register types

Inside a routine body, virtual registers can also hold typed pointers and SIMD vectors:

| Type | Meaning |
| --- | --- |
| `ptr<const T>` | Read-only pointer to contiguous scalar elements of type `T`. |
| `ptr<mut T>` | Writable pointer to contiguous scalar elements of type `T`. |
| `v16u8`, `v16i8`, `v8u16`, `v8i16`, `v4u32`, `v4i32`, `v2u64`, `v2i64`, `v4f32`, `v2f64` | 128-bit vectors. Available in every routine. |
| `v32u8`, `v16u16`, `v8i32`, `v8u32`, `v4u64`, `v8f32`, `v4f64` | 256-bit vectors. Available only in an `avx2` [feature variant](#feature-variants). |

## Safety model

`.fpasm` has two access levels. Use the checked level unless a benchmark shows that the bounds checks cost throughput.

| Level | Operations | Guarantee |
| --- | --- | --- |
| Checked | `span.len`, `span.load<T>`, `span.store<T>` | Each access checks that all touched elements are inside the span. A failed check traps with the `.fpasm` source line. |
| Unchecked | `span.ptr`, `span.mut_ptr`, `ptr.*`, `atomic.*`, `ptr.from_cpointer` | No bounds checks. An out-of-range access is undefined behavior. |

The checker proves types, single assignment, dominance, and `const` versus `mut` access.
It does not prove memory safety of unchecked operations.
The handbook page must state that each unchecked operation is a trust boundary that the author must review.

### Spans

When an `.fpas` caller passes `Src: array of T`, the caller keeps the array alive for the call and passes its payload pointer and element count.
When an `.fpas` caller passes `var Dst: array of T`, the caller makes the buffer exclusive first and passes the writable payload pointer and element count.

| Operation | Input | Result | Rule |
| --- | --- | --- | --- |
| `span.len Param` | Value or `var` array parameter | `uint64` | Element count, not byte count. |
| `span.load<T> Param, %i` | Value or `var` array parameter | `T` | Checked load. If `T` is a vector type, the access covers all lanes from element `%i`. |
| `span.store<T> Param, %i, %v` | `var` array parameter | none | Checked store. Rejected on value parameters. |
| `span.ptr Param` | Value or `var` array parameter | `ptr<const T>` | Unchecked base pointer to element 0. |
| `span.mut_ptr Param` | `var` array parameter | `ptr<mut T>` | Unchecked writable base pointer. Rejected on value parameters. |
| `ptr.from_cpointer %p` | `cpointer` | `ptr<mut uint8>` | Bridge for foreign buffers. |
| `ptr.to_cpointer %p` | `ptr<const T>` or `ptr<mut T>` | `cpointer` | Convert a typed pointer back to `cpointer`. |

Load and store indices count elements, not bytes.
A vector access on a scalar span uses the element type of the span, so vector and scalar loops share one counter.
`span.load<v16u8>` on an `array of uint8` reads elements `%i` through `%i + 15`.

### Aliasing

A `var` span must not overlap another span argument of the same call.

- The checker rejects a call that passes the same binding to a `var` array parameter and to another array parameter.
- At run time, the caller compares the payload pointer of each `var` argument with the other array arguments. On a match, the caller copies the `var` buffer before the call.

### Finite floats

FPAS bindings never hold nonfinite `float32` or `float64` values.
Inside a `.fpasm` body, intermediate float values and vector lanes can be nonfinite.
The compiler checks every float value that leaves the routine:

| Exit | Check |
| --- | --- |
| `return %v` of a `float32` or `float64` value | Trap `FP5101` if `%v` is nonfinite. |
| `span.store` or `ptr.store` of a float scalar or float vector | Trap `FP5101` if any stored lane is nonfinite. |
| Store through a `ptr.from_cpointer` pointer | No check. Foreign memory has no FPAS float invariant. `ptr.from_cpointer` yields `ptr<mut uint8>`, so float values need an explicit bit cast first. |

## Blocks, SSA form, and terminators

- The first block of every routine must be `block entry:` with zero block parameters. Routine parameters are in scope by their declared names as immutable values.
- Every later block has the form `block name:` or `block name(%p1: Type1, %p2: Type2):`.
- Each `%reg` name is assigned at most once in the routine. An instruction can read `%reg` only if its defining block dominates the instruction's block, or if the definition precedes it in the same block.
- Every block ends with exactly one terminator:
  - `jump target(arg1, arg2)`
  - `branch %cond, true_target(...), false_target(...)` (`%cond` must be `boolean`)
  - `return` (in a `procedure`) or `return %val` (in a `function`)
  - `trap 'literal diagnostic message'` (aborts with an FPAS runtime diagnostic and the `.fpasm` source line)

## Operation catalog

Each mnemonic names its exact operand width and semantics.
Every operation has a defined result for every input, except unchecked memory access.

| Group | Representative mnemonics | Behavior |
| --- | --- | --- |
| Constants and casts | `const<uint64> 42`, `i64.from_u64`, `u64.zext_u8`, `i64.sext_i32`, `f32.bits_to_u32`, `u32.bits_to_f32` | Exact width conversions and bit reinterpretation. `i64.from_u64` reinterprets the bits. |
| Wrapping integers | `u64.add`, `u64.sub`, `u64.mul`, `u64.mul_hi`, `i64.mul_hi`, `u64.and`, `u64.or`, `u64.xor`, `u64.not`, `u64.shl`, `u64.shr`, `i64.sar` | Two's-complement modulo arithmetic. Shift counts are masked to the bit width minus one. |
| Bit operations | `u64.popcnt`, `u64.lzcnt`, `u64.tzcnt`, `u64.bswap`, `u64.rotl`, `u64.rotr`, plus `u32` variants and `u16.bswap` | `lzcnt` and `tzcnt` of 0 return the bit width. The backend selects the encoding, see [Bit operation encodings](backend.md#bit-operation-encodings). |
| Comparisons and select | `u64.eq`, `u64.ne`, `u64.ult`, `u64.ule`, `u64.ugt`, `u64.uge`, `i64.slt`, `f32.olt`, `select<T> %cond, %on_true, %on_false` | Produce `boolean` or a branch-free selection. |
| Floating point | `f32.add`, `f32.sub`, `f32.mul`, `f32.div`, `f32.sqrt`, `f32.min`, `f32.max`, `f64.*` | IEEE-754 operations without per-operation traps. See [Finite floats](#finite-floats). |
| Checked memory | `span.load<T>`, `span.store<T>` | See [Spans](#spans). |
| Unchecked memory | `ptr.add<T> %base, %offset`, `ptr.load<T> %base, %index`, `ptr.store<T> %base, %index, %val`, `ptr.load_aligned<V>`, `ptr.store_aligned<V>` | Reads from `ptr<const T>` or `ptr<mut T>`. Writes only to `ptr<mut T>`. Vector access is unaligned unless the mnemonic says `aligned`. |
| Atomics and sync | `atomic.load_acq<uint64>`, `atomic.store_rel<uint64>`, `atomic.cas<uint64>`, `atomic.xchg<uint64>`, `atomic.fetch_add<uint64>`, `atomic.fence_seq_cst`, `cpu.pause` | Lock-free operations on naturally aligned 32-bit and 64-bit integer elements of a `ptr<mut T>`. |
| SIMD | `v4f32.splat`, `v4f32.add`, `v4f32.mul`, `v4f32.hsum`, `v16u8.eq`, `v16u8.movemask`, `v16u8.adds`, `v16u8.avg`, `v4i32.add`, `v8f32.*`, `v8f32.fma`, `v32u8.shuffle` | Fixed-width lane operations, reductions, and lane masks. Some mnemonics require a feature, see [Feature variants](#feature-variants). |

## Feature variants

128-bit SSE2 operations are baseline on x86-64 and are available in every routine.
Other ISA extensions are available only inside feature variants.

A variant set is a group of routines in one unit with the same name and identical signatures:

- Exactly one routine in the set has no feature annotation. It is the baseline routine.
- Each other routine has one `@Target.Features('...')` annotation with a comma-separated feature list.
- Each routine in the set repeats the `public` keyword of the baseline routine.
- Callers name the set, never one variant. The compiler dispatches at run time, see [Variant dispatch](backend.md#variant-dispatch).

```text
// Return the sum of all elements of Values.
public function Sum(Values: array of float32): float32;
begin
  // SSE2 body with v4f32
end function;

@Target.Features('avx2,fma')
public function Sum(Values: array of float32): float32;
begin
  // AVX2 body with v8f32 and v8f32.fma
end function;
```

| Feature | Unlocks |
| --- | --- |
| `avx2` | 256-bit vector types and `v32u8.shuffle`, `v8i32.*`, and other 256-bit operations |
| `fma` | `v4f32.fma`, `v2f64.fma`, `v8f32.fma`, `v4f64.fma`, and scalar `f32.fma`, `f64.fma` |
| `popcnt` | Native `POPCNT` encoding of `popcnt` operations |
| `bmi1` | Native `TZCNT` and `ANDN` encodings |
| `lzcnt` | Native `LZCNT` encoding |

A private routine with a feature annotation can only be called from a variant whose feature list contains all of its features.
`popcnt`, `bmi1`, and `lzcnt` do not change semantics. They only select a shorter encoding.
