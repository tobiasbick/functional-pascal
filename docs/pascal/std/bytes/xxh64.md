# Std.Bytes.Xxh64

Use `Std.Bytes.Xxh64` to compute a 64-bit XXH64 checksum.
The [Zstandard codec](../compress/zstd.md) and [compiler archives](../../program-structure/build/unit-format.md) use the low 32 bits with seed zero.
XXH64 detects accidental changes. It provides no authentication.

## Check a byte range

Import the unit with `uses Std.Bytes.Xxh64 as Xxh64;`.
Use `Xxh64.Sum(Data, First, Past, Seed)` for a range in an array of `uint8`.
The range includes `First` and excludes `Past`.
Both offsets must satisfy `0 <= First <= Past <= Data.Length()`.
The seed and the result have type `uint64`.

For example, `Xxh64.Sum('abc'.ToUtf8Bytes(), 0, 3, 0)` returns `$44BC2CF5AD770999`.

## Check a stream

1. Set `var State: Xxh64.State := Xxh64.Start(Seed);`.
2. Call `Xxh64.Update(var State, Chunk)` for each byte array in order. An empty chunk leaves the state unchanged.
3. Read `Xxh64.Digest(State)` at any time. You can continue to add chunks after this call.

The result depends on the seed and the bytes. Chunk boundaries do not affect it.
A copy of the state retains its checksum when you update the original.

## Implementation and tests

- The [checksum unit](../../../../src/fpas/std/bytes/xxh64.fpas) keeps four accumulators and the final incomplete 32-byte stripe.
- The [FPASM kernel](../../../../src/fpas/std/bytes/xxh64/stripes.fpasm) reads complete stripes directly from the input.
- The [tests](../../../../tests/fpas/std/bytes/xxh64.fpas) cover fixed vectors, unaligned ranges, split inputs and state copies.
