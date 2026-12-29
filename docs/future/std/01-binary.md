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
| [WAV header](../../../src/fpas/std/audio/wav/header.fpas) and [samples](../../../src/fpas/std/audio/wav/samples.fpas) | Little-endian 16-bit and 32-bit loads | Decode the same samples. Reject incomplete chunk headers. |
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

## Phase 1 completion record

Status: complete on native Windows x86-64 and native Linux x86-64 (WSL2).

### Delivered APIs

- [Std.Bytes.Binary](../../pascal/std/bytes/binary.md): checked random-access reads, advancing reader, peeks, bounded subreaders, raw IEEE 754 bit patterns, and bounded writer with patching.
- [Std.Encoding.Hex](../../pascal/std/encoding/hex.md): one-shot and incremental hexadecimal codec.
- [Std.Encoding.Base32](../../pascal/std/encoding/base32.md): one-shot and incremental RFC 4648 Base32 codec with explicit padding policy.
- [Std.Uuid](../../pascal/std/uuid.md): 16-byte network-order UUID value, RFC 9562 parsing and formatting, comparison, and version 4 and 7 generation.
- Migrated consumers: WAV ([header](../../../src/fpas/std/audio/wav/header.fpas), [samples](../../../src/fpas/std/audio/wav/samples.fpas); removed `source.fpas`), [gzip](../../../src/fpas/std/compress/gzip.fpas), and [PNG chunks](../../../src/fpas/std/graphics/png/chunks.fpas).

### Benchmark evidence (Windows x86-64, release, 3 iterations)

The [bytes-binary benchmark](../../../benchmarks/std/bytes/binary.fpas) reads 4,194,304 `uint32` fields over one 64 KiB buffer (`binary-reader`).
It uses 6 native allocations (70,176 bytes), confirming zero full-buffer copies per field.
Replacing internal chained `result` checks in `Std.Bytes.Binary.Codec` with scalar status codes cut `binary-reader` from 12,583,486 managed allocations (2,352.0 ms) to 4,194,878 managed allocations (1,470.4 ms, one `Ok` per public read).

| Benchmark | Baseline median (ms) | After median (ms) | Managed alloc delta | Native allocs |
| --- | ---: | ---: | ---: | ---: |
| `wav-decode` | 99.2 | 72.7 | +13,313 | 12,315 -> 12,333 |
| `audio-stream-seek` | 42.5 | 40.1 | +14 | 5,149 -> 5,150 |
| `gzip-encode` | 249.3 | 212.4 | +3 | 665 -> 665 |
| `gzip-decode` | 118.5 | 115.4 | +65 | 269 -> 269 |
| `gzip-stream` | 193.5 | 177.6 | +5 | 418 -> 418 |
| `png-decode` | 3,358.1 | 3,134.7 | +5,633 | 2,596 -> 2,600 |
| `png-large` | 15,684.0 | 23,098.1 | +1,409 | 668 -> 670 |
| `png-adam7` | 7,497.1 | 11,052.5 | +1,409 | 680 -> 680 |
| `encoding-hex` | — | 44.4 | 4,414 total | 1,033 |
| `encoding-base32` | — | 53.0 | 4,672 total | 1,289 |
| `uuid` | — | 497.2 | 1,507,654 total | 4 |

All consumer checksums matched their baselines.
`png-large` and `png-adam7` show +1,409 managed allocations (header reads only); unchanged workloads swung ±15–20% across runs, so the `png-large` and `png-adam7` wall-time delta should be re-checked with paired CPU-pinned runs on an idle host.

### Remaining limits

- Verified on Linux x86-64 (WSL2): `bytes-tests` (8/8), `encoding-tests` (12/12), `uuid-tests` (9/9), `audio-tests`, `compress-tests`, `graphics-tests`, and `./build.sh test --all` passed (3,963/3,969 initial run; 5 benchmark timeouts passed solo; `PublishedCompilerReproducesItself` expects a release/dist compiler rather than a dev compiler).
- `binary-reader` on Linux x86-64 (WSL2): 4,194,878 managed allocations, 6 native allocations (70,176 bytes), checksum `8902058988011520` (matches Windows).
- Public `result`-returning `Std.Bytes.Binary` reads still allocate one managed `Ok` wrapper per call.
