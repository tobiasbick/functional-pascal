# Phase 3. Streams and compression

Build a shared byte transfer contract on [phase 1](01-resources.md) lifetimes and [phase 2](02-functional.md) error handling.
[Std.Io.Streams](../../pascal/std/io/streams.md) already opens standard handles and reads UTF-8 lines.
Keep effectful reads separate from copyable collection cursors.

## 3.1. Define the transfer contract

[Std.Io.Streams.Transfer](../../pascal/std/io/streams/transfer.md) uses synchronous callbacks.
Each operation borrows the handle separately. The caller retains ownership and can reuse the destination array.
Files keep their own seek and size operations. Flush leaves the handle open.

`Read` distinguishes progress, temporary unavailability and end of input.
`Write` offers a range once. `WriteAll` retries only the unwritten suffix under the original deadline.
It stops on zero progress and preserves the confirmed byte count and the original adapter error.
The [contract tests](../../../tests/native/io/transfer.fpas) cover real files and local pipes, invalid ranges,
cancellation, expiry, short transfers and flush failures. An injected `TlsError.Truncated` checks error propagation.
Protocol adapters remain in step 3.2.

### Compare the two prototypes

The [Release benchmark](../../pascal/program-structure/cli/benchmarks.md#transfer-callbacks) compares two ways
to dispatch a read. Both support borrowed handles. A constraint needs an implementing record for each handle type.
The callback takes an ordinary function and had lower median file times on both hosts.
The pipe timings include the peer write. The difference between the two prototypes was small there.

The input revision was `06cb39437` with phase 2 and step 3.1 applied.
Run the [workload](../../../benchmarks/std/io/transfer.fpas) with `--summary`.
After one warm-up, alternate the order over five rounds. Each cell gives the median milliseconds
for 1,024 blocks of 64 bytes, with the median absolute deviation in parentheses.

| Read path | Windows file | Windows pipe | Linux file | Linux pipe |
| --- | ---: | ---: | ---: | ---: |
| Direct | 2.392 (0.029) | 4.135 (0.020) | 1.456 (0.028) | 4.100 (0.034) |
| Constraint | 2.636 (0.016) | 4.368 (0.022) | 1.665 (0.025) | 4.283 (0.017) |
| Callback | 2.510 (0.066) | 4.313 (0.087) | 1.534 (0.004) | 4.166 (0.028) |
| `Transfer.Read` | 2.924 (0.058) | 4.643 (0.034) | 1.985 (0.027) | 4.549 (0.013) |

Use `--only io-transfer --iterations 5 --warmup 1 --report json` in the runner to profile each case.
Each case returned checksum 217088. The whole-process profiles include file creation and pipe setup.

| Host | Read path | Allocations | Allocated bytes | Peak heap bytes |
| --- | --- | ---: | ---: | ---: |
| Windows x86-64 | Direct or either prototype | 9,607 | 1,085,901 | 1,085,805 |
| Windows x86-64 | `Transfer.Read` | 15,751 | 1,626,573 | 1,626,477 |
| Linux x86-64 on WSL2 | Direct or either prototype | 9,549 | 1,079,676 | 1,079,580 |
| Linux x86-64 on WSL2 | `Transfer.Read` | 15,693 | 1,620,348 | 1,620,252 |

The checked path added three managed allocations per read. Its median overhead relative to direct calls
was 0.44 to 0.52 microseconds per block. The file and pipe APIs still allocate a source array per read.
Use these measurements when choosing buffer sizes in step 3.2.
The runner recorded build times of 661.89 ms on Windows and 724.94 ms on Linux.
Separate uncached builds reached 137,355,264 and 146,182,144 resident bytes respectively.

### Step 3.1 verification

On the same revision, `fpas sdk test --all` checked the workspace and ran the full SDK suite.
Both runs included the 14 transfer tests, handbook examples and offline guide checks.

| Target | Passed | Failed |
| --- | ---: | ---: |
| Windows x86-64 | 4,335 | 0 |
| Linux x86-64 on WSL2 | 4,352 | 0 |

On each host a consumer outside the checkout read `fpas doc Std.Io.Streams.Transfer` and ran the handbook example.
The example also ran as a Release build on `wasi-wasm32`.

## 3.2. Build reusable operations

[Readers](../../pascal/std/io/streams/readers.md) limits input, retains unread bytes and distinguishes
an empty exact read from an early end. A bounded copy stops at the maximum without probing for another byte.
It advances the input only after the destination confirms a write.
[Writers](../../pascal/std/io/streams/writers.md) keeps the unsent suffix across a failed flush.
Both buffers accept capacities from 1 through 65,536 bytes.

[Delimited](../../pascal/std/io/streams/delimited.md) handles overlapping delimiters, split CRLF pairs
and oversize fields. [Memory](../../pascal/std/io/streams/memory.md) selects an input range and checks
the sink budget before appending. The [callback table](../../pascal/std/io/streams/transfer.md#choose-callbacks)
lists the adapters for files, standard handles, local pipes, TCP and TLS.
[Http.ExchangeStreams](../../pascal/std/net/http.md#stream-adapters) connects an upload source and response sink.
UDP retains its datagram API.

### Measure bounded copies

The input revision was `06cb39437` with phase 2 and steps 3.1 and 3.2 applied.
Run the [copy benchmark](../../pascal/program-structure/cli/benchmarks.md#bounded-copies) in Release mode with `--summary`.
Each case copies 1 MiB in 256 blocks of 4 KiB. After one warm-up, alternate case order for five rounds.
The times exclude fixture setup and byte verification. The table gives median milliseconds and median absolute deviations.

| Case | Windows x86-64 ms (MAD) | Linux x86-64 on WSL2 ms (MAD) |
| --- | ---: | ---: |
| Memory, direct | 3.538 (0.200) | 1.307 (0.038) |
| Memory, buffered | 3.657 (0.039) | 2.170 (0.172) |
| File, direct | 3.592 (0.420) | 1.228 (0.090) |
| File, buffered | 4.172 (0.189) | 2.026 (0.032) |

Across two runs of five samples, the extra time per block ranged from 0.46 to 1.87 microseconds
for memory on Windows and 1.83 to 3.37 on Linux. For files the ranges were 2.27 to 3.28 and 3.12 to 3.49.
Use the buffered path for bounded reads, shared deadlines and recovery after partial writes.
Keep direct calls for a dedicated copy loop that needs none of those features.

The runner with `--only io-copy --warmup 1 --iterations 5 --report json` measured complete processes.
The two memory cases made 3,406 and 4,951 allocations respectively on both hosts.
The file cases made 2,379 and 4,692. Every case returned checksum 1048576.
The runner recorded build times of 637.73 ms on Windows and 724.77 ms on Linux.
Separately profiled uncached builds reached 137,797,632 and 146,378,752 resident bytes respectively.

Repeat `copy-file` with `--large` for 10 MiB. Use `--summary` for timing.
In separate single-copy processes, set `FPAS_NATIVE_ARC_STRESS=1` and `FPAS_PROFILE_OUTPUT`
to measure the peak managed heap with deferred reference counts settled.
These profiles include file preparation and verification. Both hosts gave the same counts and peaks.

| Input | Windows MiB/s | Linux MiB/s | Allocations with ARC stress | Peak live bytes |
| --- | ---: | ---: | ---: | ---: |
| 1 MiB | 240 | 494 | 4,738 | 43,998 |
| 10 MiB | 240 | 475 | 43,907 | 44,094 |

The capacity stayed at 4 KiB. The peak grew by 96 bytes. File reads still allocate a temporary array per block.

### Check delimiter boundaries

The [delimiter tests](../../../tests/native/io/delimited.fpas) cover overlapping prefixes and resumption after an interrupted read.
A separate Release check compared the scanner with a direct search in the complete input.
All 3,072 cases passed on each host. To repeat the input, use [Std.Test.Property](../../pascal/std/test/property.md)
generator version 1 with live seeds 3,200 through 3,711.

1. Draw input length, separator length and field budget from `0..96`, `1..7` and `0..40` respectively.
2. Draw the input bytes and then the separator bytes from `0..2`.
3. Use capacities 1, 2, 3, 7, 16 and 128 for the same seed. Compare fields, termination flags, oversize results and end of input.

### Step 3.2 verification

On the same revision, `fpas sdk test --all` checked the workspace and ran all SDK tests.
Both runs included 31 transfer, buffering, delimiter and network adapter cases.
The [Linux TLS fixture](../../../tests/native/net/tls_client.fpas) verified a truncated shutdown through the buffered reader.

| Target | Passed | Failed |
| --- | ---: | ---: |
| Windows x86-64 | 4,352 | 0 |
| Linux x86-64 on WSL2 | 4,369 | 0 |

On each host a consumer outside the checkout looked up all four new units and ran all three handbook examples.
The offline guide and formatting checks passed. A `wasi-wasm32` Release probe read exactly three bytes from
standard input `abcXYZ` and flushed `abc` to standard output.
[Memory streams on WASI](../wasm-gaps.md#memory-streams) remain unavailable.

## 3.3. Chain transformations

[Std.Compress.Streams](../../pascal/std/compress/streams.md) connects incremental gzip, DEFLATE, zlib and
Zstandard codecs to the transfer contract. Each transform has separate wire, plaintext and workspace limits.
It drains pending output before reading again. Only normal end of input starts finalization.
Use `Publish` to stage a file in its destination directory until the codec accepts the complete stream.

[Record readers](../../pascal/std/compress/streams.md#records) pass decoded UTF-8 blocks to CSV and JSON Lines parsers.
Rows stay provisional until the final checksum passes. [Phase 4](04-text.md) covers other text encodings.

The [contract tests](../../../tests/native/io/transforms.fpas) cover all four formats with one-byte blocks, paused input,
a short write followed by failure and retry, truncated input, cancellation, timeout, independent limits and bounded expansion.
A corrupt gzip checksum follows two valid CSV rows. The staging directory remains empty on failure and accepts a retry.
An existing destination stays intact.
After one warm-up, a separate Release probe repeated the checksum failure 100 times.
The process handle count stayed at 99 on Windows. The open descriptor count stayed at 6 on Linux.
The probe checked the empty directory after every failure.

### Interoperability

The [Zstandard tests](../../../tests/fpas/std/compress/zstd.fpas) use a [formatted dictionary](../../pascal/std/compress/zstd.md#dictionaries)
and a dependent frame from libzstd 1.5.7. They check malformed and oversized dictionaries, missing and incorrect identifiers,
one-byte reads and reuse across independent and dependent frames. Encoding produces independent frames.

On Linux, the stream adapter also decoded the 256 training samples as separate frames with one prepared dictionary.
System gzip, zlib and libzstd decoded the outputs of the four streaming encoders.
The plaintext had 144,321 bytes. Byte `I` was `(3 * I + I div 7) mod 251` with zero-based indices.
For raw DEFLATE, the check added the zlib header and Adler-32 trailer from an encoding of the same plaintext.

### Measure gzip decoding

On `06cb39437` with phases 2 and 3 applied, use a Release build and the default 4 KiB input block.
Write 16 or 160 copies of the same gzip member to a file. Each member encodes 65,536 bytes with byte `I mod 251` at index `I`.
Time `Create` and `Copy` between open files. Verify all bytes and end of file outside the timed interval.
Alternate sizes for one warm-up and five measured rounds. The table gives median milliseconds and median absolute deviations.
For separate single-copy profiles, set `FPAS_NATIVE_ARC_STRESS=1` and `FPAS_PROFILE_OUTPUT`.
The allocation and peak managed heap counts include setup and verification.

| Target | Plaintext | ms (MAD) | MiB/s | Allocations | Peak live bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Windows x86-64 | 1 MiB | 39.51 (0.30) | 25.3 | 18,090 | 330,511 |
| Windows x86-64 | 10 MiB | 377.89 (2.13) | 26.5 | 175,874 | 330,511 |
| Linux x86-64 on WSL2 | 1 MiB | 38.73 (0.18) | 25.8 | 18,090 | 330,225 |
| Linux x86-64 on WSL2 | 10 MiB | 391.95 (5.41) | 25.5 | 175,874 | 330,225 |

Peak live storage stayed constant on each host. Allocation volume grew with the number of members.
See [bounded copies](#measure-bounded-copies) for the direct and buffered file and memory comparisons.

### Step 3.3 verification

A consumer outside each checkout looked up both exports, ran the handbook example and checked 512 round trips.
Use [property generator](../../pascal/std/test/property.md) version 1 with live seeds 3,300 through 3,427.
Draw a length in `0..96`, encoder and decoder block sizes in `1..16` and bytes in `0..255`.
Set the plaintext limit to the exact length and compare every byte for each of the four formats.
A `wasi-wasm32` Release probe compressed standard input in three-byte blocks. Node.js decoded the gzip output.

Both native hosts passed `fpas fmt --check` for the changed compression sources and tests.
The published SDKs passed `fpas sdk test --all`, including the workspace check, the compression examples,
the dictionary fixture and the four stream tests.

| Target | Passed | Failed |
| --- | ---: | ---: |
| Windows x86-64 | 4,357 | 0 |
| Linux x86-64 on WSL2 | 4,374 | 0 |

[Roadmap](README.md) · [Verification](verification.md)
