# Std.Bytes.Binary

Import with `uses Std.Bytes.Binary as Binary;`.
Use this unit for checked random-access reads, bounded sequential reading, and limit-enforced writing over byte arrays.
It keeps file I/O and record layout rules outside the reader and writer.

## Types

- `ByteOrder` selects `LittleEndian` or `BigEndian` for multi-byte fields. Single-byte operations omit this parameter.
- `BinaryError` reports `InvalidRange(Position, Required)`, `UnexpectedEof(Position, Required)`, or `LimitExceeded(Position, Required)`.
- `Reader` holds an immutable byte array snapshot, an inclusive `Start`, an exclusive `EndPos`, and a current `Pos`.
- `Writer` wraps a [Std.Bytes](../bytes.md) buffer with an explicit maximum byte count up to `Bytes.MaxLength`.

All fields of `Reader` and `Writer` are private.

## Bounds and positions

Every operation reports positions relative to the original input array.
Constructors establish `0 <= Start <= Pos <= EndPos <= Data.Length()`. Navigation preserves these bounds.
Each read checks that the requested byte count is nonnegative and fits in `EndPos - Pos`.
This prevents integer overflow on large requested counts.

A failed read, peek, skip, subreader, reserve, append, or replacement leaves the reader position and writer contents unchanged.
A successful advancing read, skip, or subreader moves `Pos` forward by the exact byte width.

## Random-access reads

Use `GetU8`, `GetI8`, `GetU16`, `GetI16`, `GetU32`, `GetI32`, `GetU64`, `GetI64`, `GetU128`, and `GetI128` to read directly from an `array of uint8` at an `int64` offset.
Signed fields use two's complement decoding without overflowing casts.
An offset below zero or above `Data.Length()` returns `InvalidRange(Offset, Width)`.
A field that extends past `Data.Length()` returns `UnexpectedEof(Offset, Width)`.

## Floating-point bit patterns

- `Float32ToBits` and `Float64ToBits` return raw IEEE 754 bits, including `-0.0`, infinity, and NaN payloads.
- `TryFloat32FromBits` and `TryFloat64FromBits` convert finite bit patterns through [Std.Interop.C](../interop-c.md) and return `None` for NaN or infinity.
- `ReadFloat32Bits` and `ReadFloat64Bits` return raw unsigned bits so callers keep NaN payloads and infinity intact.
- `WriteFloat32`, `WriteFloat64`, `SetFloat32`, and `SetFloat64` encode the raw IEEE 754 bit pattern in the chosen byte order.

## Reader operations

Create a reader with `FromBytes(Data)` or `FromRange(Data, Start, Count)`.
Both constructors keep a zero-copy snapshot of `Data`.
Query bounds with `Position`, `StartOffset`, `EndOffset`, `Remaining`, and `IsEmpty`.
The advancing integer readers check the width before updating the position.
They decode from the saved input array so that the reader can advance without a copy per field.
The [allocation test](../../../../tests/native/benchmarks/benchmarks.fpas) checks repeated 32-bit reads.

- Advancing reads: `ReadU8`, `ReadI8`, `ReadU16`, `ReadI16`, `ReadU32`, `ReadI32`, `ReadU64`, `ReadI64`, `ReadU128`, `ReadI128`, `ReadFloat32Bits`, and `ReadFloat64Bits`.
- Non-advancing peeks: `PeekU8`, `PeekI8`, `PeekU16`, `PeekI16`, `PeekU32`, `PeekI32`, `PeekU64`, `PeekI64`, `PeekU128`, `PeekI128`, and `PeekBytes`.
- Navigation: `Skip(var R, Count)` returns the new position.
- Bounded views: `PeekSubReader(R, Count)` and `SubReader(var R, Count)` return a zero-copy child limited to `[R.Pos, R.Pos + Count)`. A child cannot read past its assigned range.
- Copying extraction: `ReadBytes(var R, Count)` copies `Count` bytes (`0` returns `[]`). `ReadRemaining(var R)` copies the unread tail and advances `Pos` to `EndOffset`.

## Writer operations

Create a writer with `NewWriter()` (limit `Bytes.MaxLength`) or `WithLimit(MaxBytes)`.
`WithLimit` rejects values below `0` or above `Bytes.MaxLength` with `InvalidRange(0, MaxBytes)`.
Query state with `Written`, `Limit`, and `RemainingCapacity`.
`Reserve(var W, Count)` reserves space for `Count` additional bytes and returns the new total reserved target.
`Finish(W)` returns an `array of uint8` snapshot of the written bytes.

- Append operations return `Ok(StartOffset)` or `Error(LimitExceeded(Written, Width))`: `WriteU8`, `WriteI8`, `WriteU16`, `WriteI16`, `WriteU32`, `WriteI32`, `WriteU64`, `WriteI64`, `WriteU128`, `WriteI128`, `WriteFloat32`, `WriteFloat64`, and `WriteBytes`.
- Replacement operations return `Ok(Offset)` or `Error(InvalidRange(Offset, Width))`: `SetU8`, `SetI8`, `SetU16`, `SetI16`, `SetU32`, `SetI32`, `SetU64`, `SetI64`, `SetU128`, `SetI128`, `SetFloat32`, `SetFloat64`, and `SetBytes`.

Replacement operations reject negative offsets and ranges that extend past `Written(W)`.

## Source and tests

- [Public API](../../../../src/fpas/std/bytes/binary.fpas)
- [FPASM word reads and two's complement conversions](../../../../src/fpas/std/bytes/binary/words.fpasm)
- [Private codec helpers](../../../../src/fpas/std/bytes/binary/codec.fpas)
- [Tests](../../../../tests/fpas/std/bytes/binary.fpas)
- [Test project manifest](../../../../tests/fpas/std/bytes-tests.fpasproj)
