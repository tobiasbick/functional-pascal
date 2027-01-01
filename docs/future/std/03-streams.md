# Phase 3. Streams and compression

Build a shared byte transfer contract on [phase 1](01-resources.md) lifetimes and [phase 2](02-functional.md) error handling.
[Std.Io.Streams](../../pascal/std/io/streams.md) already opens standard handles and reads UTF-8 lines.
Keep effectful reads separate from copyable collection cursors.

## 3.1. Define the transfer contract

1. Compare generic constraints with synchronous callbacks over borrowed handles.
   Prototype both with a [file](../../pascal/std/io/fs/file.md) and a [pipe](../../pascal/std/io/pipes.md).
   Select one representation that preserves ownership and permits reuse of a caller buffer.
2. Define a read into a nonempty byte range. Return the count, end of input or an expected error.
   Separate temporary lack of progress from end of input. Validate the range before accessing storage.
3. Define a write of a byte range. Return the accepted count. Retry only the unwritten suffix.
   Stop a nonempty write that reports zero progress. Preserve the confirmed count on failure.
4. Define flush separately from close. The creator owns disposal. An adapter must never close a borrowed handle.
   Expose seek and length only for sources that support them.
5. Share one monotonic deadline across retries. Check cancellation between transfers and before waiting.
   Preserve domain errors such as a truncated TLS shutdown. Document which host calls can finish after cancellation.

## 3.2. Build reusable operations

| Operation | Required behavior |
| --- | --- |
| Buffered read and write | Bound capacity, expose unread bytes correctly and flush pending bytes exactly once |
| Exact read and complete write | Reuse existing file behavior. Distinguish an early end from a successful empty request. |
| Copy with a limit | Return transferred bytes and the stop reason. Define the policy for a source longer than the limit. |
| Limited reader | Stop at the boundary without consuming the next protocol field |
| Delimiter and line reader | Retain bytes after a delimiter and handle a delimiter split across blocks |
| Memory source and sink | Read a selected range and enforce the output budget before growth |

Add adapters in dependency order. Start with memory, files and standard handles. Continue with pipes,
[TCP](../../pascal/std/net/sockets.md), [TLS](../../pascal/std/net/tls.md) and [HTTP](../../pascal/std/net/http.md).
Keep protocol-specific adapters in the owning unit. Exclude datagrams from the continuous byte interface.

## 3.3. Chain transformations

- Adapt [gzip](../../pascal/std/compress/gzip.md), [DEFLATE](../../pascal/std/compress/deflate.md),
  [zlib](../../pascal/std/compress/zlib.md) and [Zstandard](../../pascal/std/compress/zstd.md) using their incremental state.
  Drain pending output before requesting more input. Finalize only after a normal end.
- Apply separate encoded, decoded and working memory limits. Treat streamed output as provisional until checksum validation succeeds.
  Use staged files or transactions when a caller requires all-or-nothing publication.
- Add an explicit Zstandard dictionary input. Validate the dictionary identifier, size and format before decoding a dependent frame.
  Test absent, incorrect and reusable dictionaries. Document the supported encoder and decoder profiles separately.
- Feed [CSV](../../pascal/std/encoding/csv.md) and [JSON Lines](../../pascal/std/text/json/lines.md) incrementally.
  Extend the same path with [text decoding](04-text.md). Avoid a second whole-body buffer.

## Acceptance

- Run one contract suite against each adapter. Force one-byte progress, a short write, early end, timeout and cancellation.
- Pause the consumer. Verify that upstream reads stop at the buffer limit. Resume and compare the exact output bytes.
- Stream two input sizes differing by a factor of ten at fixed buffer sizes. Report peak live memory, allocations and throughput.
- Corrupt a final checksum after valid rows. Verify that a staged destination remains unpublished and every handle closes.
- Benchmark memory and file copies against direct calls. Keep the chosen abstraction only after measuring its per-block cost.

[Roadmap](README.md) · [Verification](verification.md)
