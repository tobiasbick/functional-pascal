# Call an FPASM kernel

Use FPASM for a small loop when a benchmark shows a benefit.
Write the caller in FPAS. Use the same unit names, parameter modes and scalar types in both files.
The compiler checks the complete unit and generates native code for x86-64 on Windows and Linux.

## Find the first matching byte

Start in an empty directory with the SDK on your `PATH`.
Save this unit as `search.fpasm`.
The baseline calls a scalar helper. The AVX2 variant tests 32 bytes at a time and calls the same helper for the tail.
Both versions check the remaining length before a load. An empty input returns -1.

```fpasm
unit Search;

// Search Bytes for Value from Start through the end.
function Tail(Bytes: array of uint8; Value: uint8; Start: uint64): int64;
begin
  block entry:
    %n: uint64 := span.len Bytes
    jump test(Start)

  block test(%i: uint64):
    %more: boolean := u64.ult %i, %n
    branch %more, read, missing

  block read:
    %byte: uint8 := span.load<uint8> Bytes, %i
    %same: boolean := u8.eq %byte, Value
    branch %same, found, advance

  block advance:
    %next: uint64 := u64.add %i, 1
    jump test(%next)

  block found:
    %result: int64 := i64.from_u64 %i
    return %result

  block missing:
    return -1
end function;

// Return the first index of Value in Bytes. Return -1 if no byte matches.
public function IndexOfByte(Bytes: array of uint8; Value: uint8): int64;
begin
  block entry:
    %result: int64 := call Tail(Bytes, Value, 0)
    return %result
end function;

@Target.Features('avx2')
public function IndexOfByte(Bytes: array of uint8; Value: uint8): int64;
begin
  block entry:
    %n: uint64 := span.len Bytes
    %needle: v32u8 := v32u8.splat Value
    jump test(0)

  block test(%i: uint64):
    %remaining: uint64 := u64.sub %n, %i
    %full: boolean := u64.uge %remaining, 32
    branch %full, read, last

  block read:
    %group: v32u8 := span.load<v32u8> Bytes, %i
    %equal: v32u8 := v32u8.eq %group, %needle
    %mask: uint32 := v32u8.movemask %equal
    %hit: boolean := u32.ne %mask, 0
    branch %hit, found, advance

  block advance:
    %next: uint64 := u64.add %i, 32
    jump test(%next)

  block found:
    %lane: uint32 := u32.tzcnt %mask
    %offset: uint64 := u64.zext_u32 %lane
    %index: uint64 := u64.add %i, %offset
    %result: int64 := i64.from_u64 %index
    return %result

  block last:
    %tail: int64 := call Tail(Bytes, Value, %i)
    return %tail
end function;

end unit;

```

Save the caller as `example.fpas`. The portable loop supplies an independent result.

```pascal run
program Example;

uses Std.Console as Console;

uses Search as Search;

function Portable(Bytes: array of uint8; Value: uint8): int64;
begin
  for I: int64 := 0 to Bytes.Length() - 1 do
    if Bytes[I] = Value then
      return I;
    end if;
  end for;

  return -1;
end function;

begin
  const Bytes: array of uint8 := [3, 7, 7];
  const Found: int64 := Search.IndexOfByte(Bytes, 7);
  const Missing: int64 := Search.IndexOfByte([], 7);
  if (Found <> Portable(Bytes, 7)) or (Missing <> -1) then
    panic('Byte search failed');
  end if;

  var Long: array of uint8 := array.CreateFilled(65, cast 3 as uint8);
  for At: int64 in [64, 32, 31] do
    Long[At] := 7;
    if Search.IndexOfByte(Long, 7) <> Portable(Long, 7) then
      panic('Wrong lane or tail');
    end if;
  end for;

  Console.WriteLn($"first={Found} empty={Missing}");
end;

end program;

```

```text stdout
first=1 empty=-1
```

Format both files. Build the caller and run the executable.

```sh
fpas fmt search.fpasm example.fpas
fpas check example.fpas
fpas build --release example.fpas ./example.exe
./example.exe
```

## Select a CPU variant

Keep one unannotated baseline. Repeat its exact heading under `@Target.Features('avx2')`.
The compiler checks both bodies and the caller sees one routine.
Use `fpas doc Std.Bytes.Scan.UntilEither` to see the variants of the SDK search.

Use one comma-separated list per body. The names are `avx2`, `fma`, `popcnt`, `bmi1` and `lzcnt`.
Each larger set must contain all features of every smaller set.
For example, you can add `'avx2,popcnt'` after `'avx2'`.
The order of the declarations does not affect selection.
Keep results, rounding, writes and errors identical.

The runtime picks the most specific set that the CPU and operating system support.
Set `FPAS_SIMD` to `sse2` or `scalar` before starting the executable to test the baseline.
Leave it unset for automatic selection.

Use `v16u8` for 16-byte groups on either target.
Use `v32u8` only in a body that requires `avx2`.
The lowest address gives bit 0 of the mask. For a nonzero mask, `u32.tzcnt` gives the first matching lane.
Advance by the group width only after a full group. Check the remaining bytes with a smaller group or a scalar loop.

## Convert numbers

Write the target type before `.cast_` and the source type after it.
Both positions accept `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64`, `f32` and `f64`.
Write the full type name on the destination register.

| Instruction | Result |
| --- | --- |
| `%wide: float64 := f64.cast_i32 Sample` | Convert an `int32` sample exactly. |
| `%out: float32 := f32.cast_f64 %wide` | Round to the nearest `float32`. A tie selects the even significand. |
| `%index: uint64 := u64.cast_f32 %out` | Require an exact, nonnegative integer in range. |
| `%delta: int8 := i8.cast_i32 Sample` | Require a value from -128 through 127. |

Invalid conversions raise `FP5101` at the instruction, even when the result is unused.
A float conversion preserves signed zero. It rejects nonfinite inputs, overflow and any nonzero value that rounds to zero.
Use `u8.trunc_i32` to keep only the low byte. For example, `u8.trunc_i32 -1` gives 255 and `u8.cast_i32 -1` fails.

## Share an integer between workers

Save this unit as `tickets.fpasm`. Use the same cell type in the kernel and its FPAS caller.
The caller creates the cell. The kernel increments it and returns its previous value.

```fpasm
unit Tickets;

uses Std.Execution.Atomics as Cells;

public function Next(Counter: Cells.U64): uint64;
begin
  block entry:
    %old: uint64 := atomic.fetch_add Counter, 1
    return %old
end function;

end unit;

```

Save the caller as `issue.fpas`. Build it with `fpas build issue.fpas ./issue.exe`.

```pascal run
program Issue;

uses Std.Console as Console;
uses Std.Execution.Atomics as Cells;

uses Tickets as Tickets;

begin
  const Counter: Cells.U64 := Cells.NewU64(7);
  const First: uint64 := Tickets.Next(Counter);
  const Next: uint64 := Cells.LoadU64(Counter);
  Console.WriteLn($"{First} {Next}");
end;

end program;

```

```text stdout
7 8
```

Use `I32`, `U32`, `I64` or `U64`. Pass the reference by value.
Keep a strong reference in each worker. A copy of the reference shares the same cell.
Only `Std.Execution.Atomics` can appear in the `uses` clause of an FPASM unit.

Use `atomic.load` for acquire and `atomic.store` for release.
`atomic.exchange`, `atomic.fetch_add` and `atomic.compare_exchange` return the old integer.
A successful update has acquire-release ordering. A failed comparison has acquire ordering.
Use `atomic.fence` for a sequentially consistent fence. `cpu.pause` only hints at a short spin.
Call `fpas doc Std.Execution.Atomics` for the FPAS equivalents.

## Correct common errors

- Keep one instruction per line. Start the routine with `block entry:`.
- Declare each register once. To merge values from different paths, use a block parameter.
- Use `uint64` for the element index. A vector load must fit in the array.
- To write an array, use `var` in the signature and the call. Pass distinct locations.
- Convert a nonfinite intermediate to a finite result before a float return or store.
- Run `fpas doc FP3203` for operand errors. Use `fpas query definition example.fpas --symbol Search.IndexOfByte` to locate the routine.

<!-- repository-only -->
See the [instruction reference](../program-structure/compiler/fpasm.md) and [measured byte searches](../program-structure/compiler/fpasm-benchmarks.md).
<!-- /repository-only -->
