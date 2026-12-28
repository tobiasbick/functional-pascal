# Phase 1. Binary data and identifiers

Provide one checked way to read and write binary fields. Use it for file formats and identifiers.
Start from [Std.Bytes](../../pascal/std/bytes.md), [Std.Bytes.Scan](../../pascal/std/bytes/scan.md) and [Std.Encoding.Base64](../../pascal/std/encoding/base64.md).

## 1.1. Std.Bytes.Binary

1. Define a reader over a byte array snapshot with a start, an exclusive end and a position.
   Report positions relative to the original input. Use byte counts for all ranges.
2. Add a checked read at an offset for unsigned 32-bit values. Require an explicit byte order.
   Build the advancing reader on the same operation. Share range checks across widths.
3. Add signed and unsigned 8, 16, 32, 64 and 128-bit values. Use two's complement for signed fields.
   Omit the order parameter for a single byte. Preserve floating-point bit patterns as unsigned fields.
4. Add peek, skip, bounded subreaders and byte extraction. Define when an operation copies a range.
   A child reader cannot see the next field after its assigned range.
5. Add a writer with a byte limit, append operations and checked replacement of an existing field.
   Use [Std.Bytes](../../pascal/std/bytes.md) for growth. Reject replacement beyond the written range.

Check the position before subtracting it from the end. Compare the requested count with the remaining count.
Report an invalid range, short input or output limit with the failing position and required byte count.
A failed operation must preserve position and output. A successful read advances by exactly the field width.
Keep file I/O and record layout policy outside the reader.

## 1.2. Migrate three readers

| Consumer | Replace | Regression check |
| --- | --- | --- |
| [WAV fields](../../../src/fpas/std/audio/wav/source.fpas) | Little-endian 16-bit and 32-bit loads | Decode the same samples. Reject incomplete chunk headers. |
| [Gzip trailer](../../../src/fpas/std/compress/gzip.fpas) | Little-endian 32-bit loads | Keep CRC and size failures distinct. Split a trailer across chunks. |
| [PNG chunks](../../../src/fpas/std/graphics/png/chunks.fpas) | Big-endian 32-bit loads | Keep length and CRC checks. Reject a truncated length before allocation. |

Measure repeated reads over one large buffer. Check that the reader does not copy the full input per field.
Preserve each consumer's public error family and offsets.

## 1.3. Std.Encoding.Hex and Std.Encoding.Base32

- Encode byte arrays to ASCII and decode ASCII to bytes. Return the first invalid byte offset.
- Emit lowercase Hex. Accept either case. Reject odd digit counts, prefixes and separators.
- Use the RFC 4648 Base32 alphabet. Emit uppercase. Select required or omitted padding explicitly.
- Reject invalid final group lengths, misplaced padding and nonzero unused bits.
- Add incremental states after the one-shot vectors pass. Carry incomplete groups across calls.
  Finalization checks the last group. Reject further input after finalization.

Check empty input, each possible final group, invalid bytes at both ends and all byte values.
Compare one-shot output with every partition of short input.

## 1.4. Std.Uuid

Define a value with 16 bytes in network order. Support equality, bytewise ordering, parsing and formatting.
Parse exactly five hexadecimal groups of widths 8, 4, 4, 4 and 12. Emit lowercase.
Preserve all bits on input. Expose the version and variant separately from syntax validation.

1. Generate version 4 from [system random bytes](../../pascal/std/crypto/random.md).
2. Generate version 7 with a 48-bit Unix millisecond field from [Std.Time](../../pascal/std/time.md) and fresh random bits.
3. Set the version and variant fields explicitly. Propagate clock, range and random source errors.
4. Test fixed byte sequences and time boundaries through private input functions.
   Equal timestamps and clock rollback carry no generation-order guarantee.

## Completion

Check independent byte vectors in both directions, including signed minima and UUID version bits.
Run the three consumer suites and compare throughput and allocation counts with their baselines.
Apply the [shared checklist](verification.md) before [phase 2](02-diagnostics.md).
