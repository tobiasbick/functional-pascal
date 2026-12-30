# Std.Bytes.Scan

Import the unit with `uses Std.Bytes.Scan as Scan;`.
Use `Scan.UntilEither(Data, Start, First, Second)` to find a delimiter in an `array of uint8`.
The search includes the byte at the zero-based `uint64` index `Start`.
Supply two `uint8` values. Pass the same value twice to look for one byte.

The `int64` result is the first matching index in the original array.
If neither byte occurs, the result is `Data.Length()`.
An empty array gives 0. A start position at or past the end also gives the length.
Both searches read the input without changing it or copying a slice.

Use `Scan.UntilNonAscii(Data, Start)` to find the first byte with a value of 128 or more.
It returns the length for an ASCII remainder or a start at or past the end.
The x86-64 kernel reads the high bits of 16 bytes at once. It checks the last 0 to 15 bytes separately.
Use [`Utf8.ValidPrefixLength`](../text/utf8.md) to check the remaining UTF-8 bytes from that position.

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

The [x86-64 delimiter kernel](../../../../src/fpas/std/bytes/scan.fpasm) tests 32 bytes at a time with AVX2 and 16 bytes with SSE2.
The [CPU check](../../program-structure/compiler/fpasm.md#cpu-variants) selects the implementation at run time.
The kernel compares the two search bytes once before the loop.
For equal bytes it makes one comparison per group or scalar byte.
For different bytes it combines two comparison vectors.
For this case the SSE2 implementation first checks whether the array contains at least 16 bytes.
It then computes the last valid group start once. See [the bounds checks](../../program-structure/compiler/fpasm.md#bounds-checks).
The lowest set bit in the mask gives the first matching lane.
The scalar tail tests the second byte only if the first test fails.
If 16 to 31 bytes remain after the AVX2 loop, the kernel checks one 16-byte group.
The last group of 0 to 15 bytes uses scalar reads.
The [portable implementation](../../../../src/fpas/std/bytes/scan/portable.fpas) reads each byte once and compares that value with both search bytes.
See [FPASM](../../program-structure/compiler/fpasm.md), [line input](../io/streams.md) and the [search measurements](../../program-structure/compiler/fpasm-ranges.md#delimiter-search).
