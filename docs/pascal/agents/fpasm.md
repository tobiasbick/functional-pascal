# Call an FPASM kernel

Use FPASM for a small loop when a benchmark shows a benefit.
Write the caller in FPAS. Use the same unit names, parameter modes and scalar types in both files.
The compiler checks the complete unit and generates native code for x86-64 on Windows and Linux.

## Find the first matching byte

Start in an empty directory with the SDK on your `PATH`.
Save this unit as `search.fpasm`.
The loop passes the index to the next block. The test precedes the load, so empty input returns -1.

```fpasm
unit Search;

// Return the first index of Value in Bytes. Return -1 if no byte matches.
public function IndexOfByte(Bytes: array of uint8; Value: uint8): int64;
begin
  block entry:
    %n: uint64 := span.len Bytes
    jump test(0)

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

## Process 16 bytes at a time

Use `v16u8.splat` to broadcast the search byte.
When 16 bytes remain, use `span.load<v16u8>` to load a group.
Use `v16u8.eq` and `v16u8.movemask` to get one bit for each matching lane.
For a nonzero mask, `u32.tzcnt` gives the first matching lane. Add that lane to the group index.
Use the scalar loop for the last 0 to 15 bytes.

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
