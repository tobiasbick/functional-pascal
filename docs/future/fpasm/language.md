# `.fpasm` syntax and type model

This proposal defines the checked operations for phases 1 and 2.
The [work order](README.md#work-order) lists the separate decisions for later extensions.

## Design goals for agents

- Give each operation one mnemonic and one operand order.
- Declare the type of each virtual register, as in `%sum: uint64 := u64.add %x, %y`.
- Give each literal the type of its operand slot. Reject a literal that does not fit.
- Use one instruction per line. Expressions cannot nest. Conversions must be explicit.
- Reuse the FPAS unit heading, `//` comments, target directives and public routine signatures.

## File structure

A file contains one unit heading, optional `#if` sections, one or more routine declarations and `end unit;`.
A unit cannot declare `uses` aliases, global variables or new types.
Private helpers omit `public`. A `call` can name only a routine in the same unit.
Each helper follows the same boundary rules as a public routine.
Forwarding a span to a helper cannot extend the borrow or grant additional access.

## Byte search

`IndexOfByte` returns the zero-based index of the first matching byte, or `-1` if no byte matches.
For example, searching `[3, 7, 7]` for `7` returns `1`. Searching an empty array returns `-1`.

Phase 1 uses a scalar loop over the entire input.
Phase 2 adds the following SSE2 loop to the [x86-64 unit](README.md#portable-fallback-pattern).
The scalar tail visits only the bytes that remain after the last complete group.

```text
unit ByteScan.X64;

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

Each bit in `%mask` corresponds to one byte. Bit 0 represents the byte at `%i`.
For a nonzero mask, the trailing zero count gives the first matching lane.
If bytes 15 and 16 match, the first group yields index 15.
No load may read past the last byte, even when the next address is accessible.

## Type system

### Boundary types

Phase 1 accepts the following parameters. Phase 2 keeps the same signatures.

| Category | FPAS types | Passing mode |
| --- | --- | --- |
| Boolean | `boolean` | Value |
| Signed integers | `int8`, `int16`, `int32`, `int64` | Value |
| Unsigned integers | `uint8`, `uint16`, `uint32`, `uint64` | Value |
| Binary floats | `float32`, `float64` | Value |
| Flat array of a scalar listed above | `array of T` | Read-only borrow or exclusive `var` borrow |

Only the listed scalar types can be function results.
Reject other types, including `cpointer of T`, managed references, nested arrays, records and callable types.
Only an array parameter can take `var`.

### Body-only register types

Phase 2 adds `v16u8`, a vector of 16 unsigned bytes.
A vector can be an SSA value or a block argument. It cannot cross a routine boundary.
The [later extensions](#later-extensions) have separate type and access rules.

## Safety model

### Spans

The caller keeps each array alive for the entire call.
A span borrows the payload address and the element count. It owns no reference.
A routine cannot return a span or save it beyond the call.

| Operation | Operand rule | Result |
| --- | --- | --- |
| `span.len Param` | Any array parameter | Element count as `uint64` |
| `span.load<T> Param, %i` | Any array parameter and a `uint64` index | A value of type `T` |
| `span.store<T> Param, %i, %v` | A `var` array parameter, a `uint64` index and a value of type `T` | No result |

The scalar type or vector lane type must match the array element type exactly.
Indices count elements. A scalar access touches one element. A `v16u8` access touches 16 consecutive bytes.
Check that the lane count fits the length before subtracting it.
Then require `index <= length - lanes`.
On failure, trap at the instruction before accessing any lane.
An empty span permits `span.len` and no load or store.

### Aliasing

A `var` span must have exclusive access to its elements throughout the call.
Two read-only spans can share a buffer.

- Apply the [FPAS borrow rules](../../pascal/language/functions/var-parameters.md#exclusivity-and-overlap-checks) to each argument.
- Reject a statically known overlap between a `var` array location and any other array argument location.
- If an overlap involving a `var` location becomes known only at run time, report `FP5102` before the body runs.
- Distinct locations can hold the same array value. The [caller](backend.md#array-boundary) must separate shared storage before passing a writable span.

### Finite floats

Intermediate `float32` and `float64` values can be nonfinite.
Before returning a float or storing one in a span, check that it is finite.
On failure, trap with `FP5101` at the offending instruction.
If a later extension adds float vectors or typed pointer stores, apply the rule to every lane before writing any lane.

## Blocks, SSA form, and terminators

The first block is `block entry:` with no block parameters.
Use `block name:` or `block name(%p1: Type1, %p2: Type2):` for each subsequent block.
Routine parameters are immutable names. A `var` span permits writes to its elements.

Define each `%reg` once per routine. Block parameters count as definitions.
Within one block, a definition must precede every use.
Across blocks, the defining block must dominate every use.

End each block with one terminator.

| Form | Rule |
| --- | --- |
| `jump target(args)` | Match the target parameters in number, order and type. Omit parentheses for zero arguments. |
| `branch %cond, yes, no` | Use a `boolean` condition and the same target rules as `jump`. |
| `return` or `return value` | A procedure returns no value. A function returns a register, parameter or literal of its result type. |
| `trap 'literal message'` | Abort with a runtime diagnostic at the source line. |

## Operation catalog

The [frontend catalog](frontend.md#module-layout) must specify every supported combination of operand and result types.
The table gives representative scalar operations and the complete vector subset for phase 2.

| Group | Mnemonics | Behavior |
| --- | --- | --- |
| Constants and casts | `const<uint64>`, `i64.from_u64`, `u64.zext_u32`, `i64.sext_i32`, `f32.bits_to_u32`, `u32.bits_to_f32` | Reinterpret equal-width values or extend with zero or sign bits as specified. |
| Wrapping integers | `u64.add`, `u64.sub`, `u64.mul`, `u64.mul_hi`, `i64.mul_hi` | Use the low half for wrapping arithmetic. Use the high half of the full product for `mul_hi`. |
| Bitwise operations | `u64.and`, `u64.or`, `u64.xor`, `u64.not`, `u64.shl`, `u64.shr`, `i64.sar` | Reduce shift counts modulo the operand width. |
| Bit counts and permutations | `u32.tzcnt`, `u64.popcnt`, `u64.lzcnt`, `u16.bswap`, `u64.rotl`, `u64.rotr` | Zero has as many leading and trailing zeros as the bit width. See [encodings](backend.md#bit-operation-encodings). |
| Comparisons and selection | `u8.eq`, `u32.ne`, `u64.ult`, `u64.uge`, `i64.slt`, `f32.olt`, `select<T>` | Comparisons return `boolean`. Selection takes a Boolean condition and two values of the same type. |
| Floating point | `f32.add`, `f32.sub`, `f32.mul`, `f32.div`, `f32.sqrt` and their `f64` forms | Apply the [finite float rule](#finite-floats) at exits. |
| Checked memory | `span.len`, `span.load<T>`, `span.store<T>` | Apply the [span rules](#spans). |
| Byte broadcast | `v16u8.splat` | Copy one `uint8` value to all 16 lanes. |
| Byte comparison | `v16u8.eq` | Compare two vectors. Each equal lane yields 255. Each unequal lane yields 0. |
| Byte mask | `v16u8.movemask` | Copy the high bit of lane `i` to bit `i` of a `uint32`. Clear bits 16 through 31. |

## Later extensions

The following operations require separate decisions [after phase 2](README.md#after-phase-2).
The initial checker must reject them.

### Feature variants

A variant set has one baseline routine without a feature annotation.
Each additional body specifies its required features once, as in `@Target.Features('avx2,fma')`.
All bodies have the same unit, name, visibility and signature.
Callers name the set. They cannot call a specialized body directly.

Treat each feature list as a set. Only the baseline can have an empty set.
For every pair of bodies, one feature set must be a strict subset of the other.
This gives each CPU one most specific eligible body.
For example, the baseline, `'avx2'` and `'avx2,fma'` form a valid chain in any declaration order.
Reject duplicate sets and incomparable sets such as `'avx2'` and `'popcnt'` for the same routine.
See [variant dispatch](backend.md#variant-dispatch) for CPU and operating system checks.

| Required feature | Candidate operations |
| --- | --- |
| `avx2` | 256-bit vectors such as `v32u8`, `v8i32` and `v8f32` |
| `fma` | Explicit fused operations on scalar or 128-bit float values |
| `avx2` and `fma` | `v8f32.fma` and `v4f64.fma` |
| `popcnt`, `bmi1` or `lzcnt` | Native encodings of `popcnt`, `tzcnt` or `lzcnt`, respectively |

Each variant must preserve the baseline result.
Do not replace a multiply and an add with a fused operation if it changes rounding.

### Unchecked pointers

Limit the first pointer proposal to addresses derived from a span.
The author must prove that every access stays within the borrowed storage and meets any alignment requirement.
Out-of-range access is undefined. Unchecked access never removes the type, mutability or finite float checks.

| Operation | Rule |
| --- | --- |
| `span.ptr Param` | Borrow a `ptr<const T>` from any span of `T`. |
| `span.mut_ptr Param` | Borrow a `ptr<mut T>` only from a `var` span of `T`. |
| `ptr.add<T>` | Count elements of `T`. Preserve the source borrow, element type and access rights. |
| `ptr.load<T>` and `ptr.store<T>` | Load through either pointer type. Store only through `ptr<mut T>`. |

A derived pointer expires with its source borrow.
Block arguments and selections must preserve the origin and permissions of the pointer.
Reject a merge if the checker cannot prove these properties.
Reject pointer returns, pointer arguments to other routines and stores of pointer values.
Forbid conversions to or from integers, unrelated element types and C pointers.
In particular, exclude `ptr.to_cpointer` and `ptr.from_cpointer`.
A future [C pointer](../../pascal/language/functions/c-imports.md#typed-c-pointers) interface needs its own lifetime and access rules.

### Atomic memory

A writable array borrow grants exclusive access. An atomic operation needs storage that multiple workers can share.
Ordinary spans, derived pointers and C pointers do not grant that permission.
Keep atomics disabled until a separate shared-storage design defines how callers acquire and release access.

Require a stable address, natural alignment and one 32-bit or 64-bit integer type per shared cell.
The owner must keep the cell alive until every user has released it.
Forbid copying, moving or freeing live shared storage and mixing atomic and ordinary accesses to the same cell.

| Proposed operation | Ordering and result |
| --- | --- |
| `atomic.load_acq` | Acquire. Return the observed value. |
| `atomic.store_rel` | Release. Publish the new value. |
| `atomic.cas` | Strong compare-and-swap. Use acquire-release on success and acquire on failure. Return the observed old value. |
| `atomic.xchg` and `atomic.fetch_add` | Acquire-release. Return the old value. Addition wraps at the cell width. |
| `atomic.fence_seq_cst` | Sequentially consistent fence. All such fences participate in one total order. |
| `cpu.pause` | Spin-loop hint. It provides no synchronization. |

An acquire that reads from a release must observe the writes published by that release.
The compiler and the processor must both preserve these ordering guarantees.
