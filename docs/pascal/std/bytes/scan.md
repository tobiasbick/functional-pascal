# Std.Bytes.Scan

Import the unit with `uses Std.Bytes.Scan as Scan;`.
Use `Scan.UntilEither(Data, Start, First, Second)` to find a delimiter in an `array of uint8`.
The search includes the byte at the zero-based `uint64` index `Start`.
Supply two `uint8` values. Pass the same value twice to look for one byte.

The `int64` result is the first matching index in the original array.
If neither byte occurs, the result is `Data.Length()`.
An empty array gives 0. A start position at or past the end also gives the length.
The function reads the input without changing it or copying a slice.

```pascal run
program FindLine;

uses Std.Bytes.Scan as Scan;
uses Std.Console as Console;

begin
  const Data: array of uint8 := [65, 13, 10, 66];
  const Cr: int64 := Scan.UntilEither(Data, 0, 13, 10);
  const Lf: int64 := Scan.UntilEither(Data, 2, 10, 10);
  const EndIndex: int64 := Scan.UntilEither(Data, 3, 13, 10);
  Console.WriteLn($"{Cr} {Lf} {EndIndex}");
end;

end program;

```

```text stdout
1 2 4
```

The [x86-64 kernel](../../../../src/fpas/std/bytes/scan.fpasm) tests 16 bytes at a time.
It combines the two comparison masks and selects the lowest set bit.
The last group of 0 to 15 bytes uses scalar reads.
The [portable implementation](../../../../src/fpas/std/bytes/scan/portable.fpas) provides the same result with a byte loop.
See [FPASM](../../program-structure/compiler/fpasm.md), [line input](../io/streams.md) and the [benchmark results](../../program-structure/compiler/fpasm-benchmarks.md).
