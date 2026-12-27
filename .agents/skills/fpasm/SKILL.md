---
name: fpasm
description: Write, review, test and optimize typed FPASM kernels in .fpasm units for Functional Pascal. Use for block arguments, checked spans, scalar instructions, CPU variants, v16u8 and v32u8 SIMD, FPAS kernel calls or diagnostics FP3201 through FP3204. Use fpas for ordinary .fpas programs.
---

# FPASM kernels

FPASM expresses a small computation as typed instructions in named blocks.
The FPAS compiler checks the control flow and operands, allocates registers and emits native x86-64 code on Windows and Linux.
Use the `fpas` skill for the calling program. Both file types use the same SDK.

## Choose the boundary

- For an existing kernel, check the exported signature and its callers before changing instructions.
- For an optimization, measure the portable FPAS loop with `--release` first.
  Check `fpas doc Std.Math.Bits`, `fpas doc Std.Math.Integer` and `fpas doc Std.Bytes.Scan` for existing operations.
- Keep allocation, I/O, contracts, generic types, error handling and target selection in FPAS.
  Give the kernel a narrow input range and a result you can compare with an independent FPAS implementation.
- Use `fpas env` to check the SDK target. Use `fpas doc fpasm` for a complete scalar search, an FPAS caller and a vector search strategy.
  If that topic is missing, verify which SDK the project uses.

## Write a unit

Use `unit Image.Rows;` in `image/rows.fpasm` and close with `end unit;`.
A unit name has one source file across both suffixes. Use different unit names for portable FPAS and FPASM. Keep CPU variants of an FPASM routine in the same unit.
An FPAS caller imports the unit with `uses Image.Rows as Rows;`. Mark exported routines `public`.

| Position | Form | Constraint |
| --- | --- | --- |
| Signature | `public function Count(Data: array of uint8): uint64;` | Use full FPAS type names. |
| Entry | `block entry:` | First block, no parameters. |
| Definition | `%n: uint64 := span.len Data` | Prefix a register with `%`. Refer to a routine parameter by its name. |
| Loop header | `block test(%i: uint64):` | Give each incoming edge a value of the exact parameter type. |
| Edge | `jump test(%next)` | Omit parentheses for a target without arguments. |
| Conditional | `branch %ok, read, done` | Use a `boolean` condition and supply both destinations. |
| Exit | `return %n`, `return` or `trap 'invalid input'` | A function returns a scalar. A procedure returns without a value. A trap raises `FP5103`. |

Write one label or instruction per line. End headings and closing declarations with semicolons.
Leave instruction lines without semicolons. Use `//` comments.

Define each register once in each body. Its definition must run on every path to each use.
A value defined in just one branch cannot be read after the merge. Pass the selected value as a block argument on each edge.
End every block with one terminator. All blocks must be reachable.

Call only routines in the same unit. Use `call Fill(var Data, Value)` for a procedure or `%n: uint32 := call CountBits(%mask)` for a function.
Keep call parentheses even when there are no arguments.

## Process full vectors and a scalar tail

Save the following two files in an empty directory.
The unit `offset.fpasm` adds a byte to every element, wrapping modulo 256.
The loop starts at zero and advances by 16 only when 16 elements remain.
This maintains `i <= n`, so the unsigned subtraction cannot wrap.

```fpasm
unit Offset;

// Add Delta to each byte of Data modulo 256.
public procedure Apply(var Data: array of uint8; Delta: uint8);
begin
  block entry:
    %n: uint64 := span.len Data
    %delta16: v16u8 := v16u8.splat Delta
    jump test(0)

  block test(%i: uint64):
    %remaining: uint64 := u64.sub %n, %i
    %full: boolean := u64.uge %remaining, 16
    branch %full, chunk, tail(%i)

  block chunk:
    %bytes: v16u8 := span.load<v16u8> Data, %i
    %sum: v16u8 := v16u8.add %bytes, %delta16
    span.store<v16u8> Data, %i, %sum
    %next: uint64 := u64.add %i, 16
    jump test(%next)

  block tail(%j: uint64):
    %more: boolean := u64.ult %j, %n
    branch %more, single, done

  block single:
    %byte: uint8 := span.load<uint8> Data, %j
    %value: uint8 := u8.add %byte, Delta
    span.store<uint8> Data, %j, %value
    %step: uint64 := u64.add %j, 1
    jump tail(%step)

  block done:
    return
end procedure;

end unit;

```

Save the caller as `main.fpas`. The reference function uses a wider integer before reducing the sum.
The comparison covers empty input, each possible tail length, two full vectors and byte overflow.

```pascal run
program CheckOffset;

uses Std.Collections.Arrays as Arrays;
uses Std.Console as Console;

uses Offset as Offset;

function Sample(Index: int64): uint8;
begin
  return cast ((Index + 250) mod 256) as uint8;
end function;

function AddSeven(Value: uint8): uint8;
begin
  return cast (((cast Value as int64) + 7) mod 256) as uint8;
end function;

begin
  for Size: int64 := 0 to 33 do
    const Input: array of uint8 := array.Generate(Size, Sample);
    const Expected: array of uint8 := Arrays.Map(Input, AddSeven);
    var Actual: array of uint8 := Input;

    Offset.Apply(var Actual, 7);
    if Actual <> Expected then
      panic($"mismatch at size {Size}");
    end if;
  end for;

  Console.WriteLn('ok');
end;

end program;

```

```sh
fpas fmt --check offset.fpasm main.fpas
fpas check offset.fpasm
fpas check main.fpas
fpas run main.fpas
fpas build --release main.fpas ./check.exe
./check.exe
```

Each execution must print the same line.

```text stdout
ok
```

On Windows PowerShell, run `.\check.exe`. To locate the implementation from the caller, use `fpas query definition main.fpas --symbol Offset.Apply`.

## Keep spans valid

- A scalar is `boolean`, a signed or unsigned integer of 8, 16, 32 or 64 bits, `float32` or `float64`.
  Use `array of T` for a borrowed span of scalars. Only scalar results can cross the return boundary.
- `span.len Data` counts elements as `uint64`. Use a `uint64` element index even though ordinary FPAS arrays use `int64` indices.
  A scalar access requires `i < n`. Check before the load, including the first iteration.
- `span.load<T> Data, %i` reads a value. `span.store<T> Data, %i, %value` requires a writable span.
  The scalar or vector lane type must match the element type.
- Use `var` in the signature and the call for a writable array. Keep that location distinct from every other array argument.
  Capture any needed length before passing the array by `var`. Read-only arguments can share a location.
- The caller owns the array for the whole call. A helper can borrow the span. It cannot retain it or return it.
  Passing a stored slice supplies a separate array. Changes to that array do not update the source slice.
- `v16u8` is a register or block parameter type. An unaligned load is valid if all 16 bytes fit.
  Establish `i <= n` before testing `n - i >= 16`. A wrapped difference can pass the test incorrectly.
  Use a scalar tail for the last 0 to 15 bytes.

## Select instructions

The prefix fixes the operand type. For example, `u32.add` takes two `uint32` values and produces a `uint32`.
Both operands of a shift use the same type. Comparisons produce `boolean`.
Literal values must fit the expected type. Use `const<uint8> 255` to bind a typed constant.

| Intent | Instructions and semantics |
| --- | --- |
| Integer arithmetic | `add`, `sub` and `mul` keep the low bits. `mul_hi` keeps the upper half of the full product. |
| Integer comparison | Use `eq` or `ne` for equality. Use `ult`, `ule`, `ugt`, `uge` for unsigned values and `slt`, `sle`, `sgt`, `sge` for signed values. |
| Bits | `and`, `or`, `xor`, `not`, `bswap`. Use `popcnt`, `lzcnt` and `tzcnt` on unsigned integers. |
| Shift or rotate | `shl`, `shr`, `rotl`, `rotr` reduce the count modulo the bit width. `sar` copies the sign bit of a signed value. |
| Select | `select<uint32> %ok, %a, %b` chooses `%a` for true. Both inputs must already be defined. Use a branch to guard a load. |
| Float arithmetic | `f32` or `f64` with `add`, `sub`, `mul`, `div` or `sqrt`. Return and store only finite values. |
| Ordered float comparison | `oeq`, `one`, `olt`, `ole`, `ogt`, `oge` all yield false if either operand is NaN. |

### Convert values or preserve bits

- Write `target.cast_source` for a checked numeric conversion. For example, `f64.cast_i32 Sample` converts a signed sample to a double.
  An integer result must be exact and in range. A float result rounds to nearest with ties to even.
  A nonfinite input, overflow to infinity or rounding a nonzero value to zero fails even if the result is unused.
- Use `u8.trunc_i32` to keep low bits. For example, truncating -1 gives 255 while `u8.cast_i32 -1` fails.
  Use `u64.zext_u32` for zero extension and `i64.sext_i8` for sign extension.
- Use `i64.from_u64` to change signedness at the same width. For a float bit pattern, use `f32.bits_to_u32` or `u32.bits_to_f32`.
  The same forms exist at 64 bits.

### Add a CPU variant

- Keep one unannotated baseline. Repeat its exact heading after `@Target.Features('avx2')`.
  Use a single comma-separated list drawn from `avx2`, `fma`, `popcnt`, `bmi1` and `lzcnt`.
  Each larger set must include every smaller set.
- Use `v32u8` only in an `avx2` body. It has the same five operations as `v16u8`.
  Check all 32 bytes before a load or store. The mask includes bit 31.
- Preserve results, rounding, writes and errors. The caller uses the same name for all bodies.
  Compare automatic selection with `FPAS_SIMD=sse2` and `FPAS_SIMD=scalar`. Both settings select the baseline.
  Use `fpas doc fpasm` for a complete example.

### Find a byte in a vector

1. Broadcast the byte once with `v16u8.splat`.
2. Compare a full group with `v16u8.eq`. Matching lanes contain 255 and other lanes contain zero.
3. For two alternatives, combine the comparison vectors with `v16u8.or`.
4. Use `v16u8.movemask` to extract the high bit of each lane into a `uint32`. Bit zero corresponds to the lowest address.
5. For a nonzero mask, apply `u32.tzcnt`. Widen the lane with `u64.zext_u32` before adding the group index.
6. If the mask is zero, continue with the next group. Check the tail for a final match.

## Diagnose and measure

| Code | Inspect first |
| --- | --- |
| `FP3201` | Unit declarations, supported signatures and local call targets |
| `FP3202` | Entry, block targets, reachability, terminators and register definitions on incoming paths |
| `FP3203` | Mnemonic, operand count, widths and literal ranges. See `fpas doc FP3203`. |
| `FP3204` | Span type, access width and write permission |
| `FP3062` or `FP5102` | Overlapping borrows known at compile time or detected at runtime |
| `FP5101` | Out-of-bounds access, invalid conversion or nonfinite float store or return |

Format both sources with `fpas fmt offset.fpasm main.fpas` after edits.
Check the unit independently, then build the importing program.
Compare the same inputs in development and release builds. For a search, include misses, duplicate hits and matches in lanes 0, 15, 16 and 31.
For writes, check untouched regions and any original array that must stay unchanged.
Time the portable and specialized routines on the same data in release mode. Include the real caller before claiming a speedup.
