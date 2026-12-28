# Phase 4. Compression and archives

Publish bounded byte codecs and archive operations with separate ownership.
Build on [phase 1](01-binary.md) and preserve the behavior of [gzip](../../pascal/std/compress/gzip.md)
and [PNG](../../pascal/std/graphics/png.md).

## 4.1. Extract the shared compression operations

The [private DEFLATE decoder](../../pascal/std/compress/deflate.md) already serves gzip and PNG.
Inventory the encoder, sliding history, checksums and wrapper-specific checks before moving code.
Keep internal unit names distinct from the proposed public units.

1. Define an incremental operation with input consumed, output produced and a state.
   Distinguish need for input, need for output, end of stream and invalid data.
2. Track cumulative output and working memory independently. Allow a zero output budget for an empty stream.
   Return the first unconsumed input position so a container can read its trailer.
3. Implement one-shot calls through the same state machine. Require an explicit finish on the last chunk.
   Reject truncation and trailing bytes in strict single-stream calls.
4. Expose raw streams through `Std.Compress.Deflate`. Share stored, fixed and dynamic block handling.
5. Add `Std.Compress.Zlib` for header validation, window size and Adler-32.
   Reject preset dictionaries until dictionary selection has a public contract.
6. Route PNG and gzip through the shared implementation. Preserve PNG size checks and gzip member boundaries.

## 4.2. Std.Compress.Zstd

Target the Zstandard frame format in RFC 8878. Plan an FPAS implementation.
Set independent caps on window size, frame count, output bytes and temporary tables.
Treat an advertised size as an input claim. Verify it against produced bytes.

- Read frame headers and raw and repeated-byte blocks first.
- Add compressed blocks, literal decoding, sequence tables, repeat offsets and cross-block history.
- Verify content checksums when present. Define concatenated and skippable frame behavior.
  Reject unknown dictionary IDs before emitting output from that frame.
- Write valid frames with bounded blocks. Add match selection and compressed blocks.
  Compare encoded size, time and memory on repetitive, mixed and incompressible data.

Require independent decoding of compressed output. A writer limited to raw blocks leaves this milestone open.

## 4.3. Std.Archive.Zip and Std.Archive.Tar

| Step | ZIP | TAR |
| --- | --- | --- |
| Inspect | Read central directory entries with bounded offsets and counts. | Read USTAR headers in 512-byte blocks and validate checksums. |
| Read | Match local names, methods, lengths and data descriptors to the directory. Check CRC-32. | Stream payloads and padding. Validate the end marker and reject a partial header. |
| Write | Support stored and DEFLATE entries. Finalize the directory once. | Write regular files and directories, padding and end blocks. |
| Profile | Start with single-volume ZIP32. Reject encryption, ZIP64 and unsupported methods explicitly. | Add bounded PAX path and size records. Reject sparse files and unsupported entry types. |

Keep listing and reading independent of extraction. Use bounded positional reads for ZIP and sequential reads for TAR.
Detect range overflow, overlapping ZIP data and metadata that changes the meaning of the selected entry.
Compose TAR with a compression stream outside the archive unit.

## 4.4. Extract into a controlled directory

1. Open a new private destination with [directory-relative operations](../../pascal/std/io/fs/file.md#open-relative-to-a-directory).
2. Validate every effective entry name after decoding and applying overrides.
   Reject absolute paths, drive names, parent traversal, device names, alternate streams and ambiguous separators.
3. Detect collisions under the target filesystem's naming rules. Reject links, special files and overwrites.
   Enforce containment at each open. Keep extraction unavailable if a target lacks a required operation.
4. Bound entry count, path depth, per-entry bytes and total expanded bytes during writes.
5. Write to temporary entries. Publish only verified files. On failure remove only entries created by this extraction.
   Report incomplete cleanup and leave the destination unpublished.

## Completion

Exchange fixtures in both directions with independent readers and writers for all five units.
Test split headers, checksum failures, exact output limits, invalid distances and truncated trailers.
Exercise duplicate paths, link substitution, interruption and disk errors. Verify an outside sentinel remains unchanged.
Compare gzip and PNG results and memory use with the original baselines.
Apply the [shared checklist](verification.md) before [phase 5](05-arithmetic.md).
