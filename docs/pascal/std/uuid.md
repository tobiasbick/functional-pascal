# Std.Uuid

Use `Std.Uuid` to parse, format, inspect, compare, and generate RFC 9562 UUID values.
A `Uuid` stores 16 bytes in big-endian network order with private `High` and `Low` fields.

## Constants and types

| Symbol | Meaning |
| --- | --- |
| `Nil` | The all-zero UUID (`00000000-0000-0000-0000-000000000000`). |
| `Max` | The all-one UUID (`ffffffff-ffff-ffff-ffff-ffffffffffff`). |
| `Variant` | `Ncs` (`0xxx`), `Rfc9562` (`10xx`), `Microsoft` (`110x`), or `Future` (`111x`). |
| `UuidError` | Failure returned by decoding, parsing, and generation routines. |

## Parse, format, and inspect

- `FromBytes(Data)` decodes 16 big-endian bytes into a `Uuid` and preserves every bit. It returns `InvalidLength(Data.Length())` for any other length.
- `ToBytes(Value)` encodes `Value` into 16 big-endian bytes.
- `Parse(Text)` accepts canonical 36-byte hyphenated text (`8-4-4-4-12` hexadecimal digits in either case) and preserves every bit, including `Nil`, `Max`, unknown versions, and non-RFC variants.
- `Format(Value)` returns the canonical 36-character lowercase hyphenated ASCII string.
- `Compare(Left, Right)` returns `-1`, `0`, or `1` in unsigned bytewise network order.
- `Version(Value)` returns the 4-bit version nibble (`0..15`) from the high nibble of octet 6.
- `VariantOf(Value)` classifies the high bits of octet 8.
- `UnixMilliseconds(Value)` returns `Some(Ms)` for RFC 9562 version 7 UUIDs and `None` otherwise.

## Generate UUIDs

- `FromRandomV4(Entropy)` requires 16 bytes and sets version `4` and variant `Rfc9562`.
- `FromPartsV7(Timestamp, Entropy)` requires a nonnegative Unix instant that fits in 48 unsigned milliseconds (`0..281474976710655`) and 10 bytes of entropy for octets `6..15`. It writes the 48-bit timestamp, sets version `7`, and sets variant `Rfc9562`.
- `NewV4With(SupplyRandom)` requests 16 bytes from `SupplyRandom` and maps random errors to `RandomUnavailable`.
- `NewV7With(SupplyTime, SupplyRandom)` reads `SupplyTime`, validates the timestamp range before calling `SupplyRandom(10)`, and maps clock or random errors to `ClockUnavailable` or `RandomUnavailable`.
- `NewV4()` calls `NewV4With(Random.RandomBytes)`.
- `NewV7()` calls `NewV7With(Time.Now, Random.RandomBytes)`.

`NewV7` and `FromPartsV7` do not maintain global state. Equal timestamps and clock rollbacks succeed with valid version and variant bits.

## Errors

| Variant | Cause |
| --- | --- |
| `InvalidLength(Length)` | A byte array did not have the required length (16 for raw UUIDs and v4 entropy, 10 for v7 entropy). |
| `InvalidSyntax(Position)` | Input text did not match canonical `8-4-4-4-12` hyphenated syntax at zero-based byte `Position`. |
| `RandomUnavailable(Cause)` | The random byte supplier returned `Cause`. |
| `ClockUnavailable(Cause)` | The clock supplier returned `Cause`. |
| `TimestampOutOfRange` | The Unix instant is negative, has an invalid fraction, or exceeds `281474976710655` milliseconds. |

## Source and tests

- [Implementation](../../../src/fpas/std/uuid.fpas)
- [Tests](../../../tests/fpas/std/uuid/uuid.fpas)
- [Test manifest](../../../tests/fpas/std/uuid-tests.fpasproj)
