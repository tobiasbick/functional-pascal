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

## Delivered status

Implemented and verified natively on `windows-x86_64` and `linux-x86_64` (WSL2 Ubuntu):

- **4.1 [Std.Compress.Deflate](../../pascal/std/compress/deflate.md) and [Std.Compress.Zlib](../../pascal/std/compress/zlib.md)**:
  Extracted shared incremental DEFLATE encoding and decoding (`Deflate.Encode`, `Deflate.Inflate`, `Deflate.History`, `Deflate.Huffman`).
  Added RFC 1950 zlib header validation, window-size checks, Adler-32 checksums, and preset-dictionary rejection.
  Routed [`Std.Compress.Gzip`](../../pascal/std/compress/gzip.md) and [`Std.Graphics.Png`](../../pascal/std/graphics/png.md) through the shared units and removed the duplicate `src/fpas/std/compress/gzip/deflate.fpas`.
  Updated `Zlib.DecompressExact` to feed `Inflate.Feed` from offset 2 without copying the entire IDAT payload.
- **4.2 [Std.Compress.Zstd](../../pascal/std/compress/zstd.md)**:
  Implemented a pure FPAS RFC 8878 decoder (`Zstd.Decode`, `Zstd.Fse`, `Zstd.Huffman`, `Zstd.Xxh64`) with raw, RLE, and compressed blocks, 1-stream and 4-stream Huffman and treeless literals, predefined, RLE, FSE, and repeat sequences, repeat offsets `[1, 4, 8]`, cross-block history, XXH64 checksums, concatenated and skippable frames, unknown dictionary ID rejection before output, and independent window, frame, output, and table limits.
  Implemented a compressing encoder (`Zstd.Encode`) with RLE blocks, LZ77 matching, repeat offsets, Huffman literals, predefined and RLE sequence FSE tables, and raw fallback.
  Hoisted `HistData` out of `State` during hot block decoding and moved lookup tables to module constants (`archives-zstd-decode --quick` dropped `150.32 MiB` -> `3.16 MiB`, -97.9% / 47.6x; `39,931` -> `7,265` allocs; wall `139.63 ms` -> `76.74 ms`; `encode-mixed --quick` dropped `3.47 MiB` -> `2.12 MiB`, -39.0%).
- **4.3 [Std.Archive.Zip](../../pascal/std/archive/zip.md) and [Std.Archive.Tar](../../pascal/std/archive/tar.md)**:
  Added single-volume ZIP32 inspection, reading, and writing (`Stored` and `Deflated`, CRC-32, bounded positional `InspectFile`/`ReadEntryFile`, data descriptors, overlap and metadata mismatch checks, and rejection of ZIP64, encryption, multi-disk archives, and symlinks).
  Added sequential USTAR and bounded PAX (`path`/`size`) TAR reading and writing (512-byte checksums, padding, two-zero end blocks, rejection of sparse files and unsupported entry types, and zero coupling to compression codecs).
- **4.4 [Controlled directory extraction](../../pascal/std/archive/extract.md)**:
  Added private `Std.Archive.Paths` and `Std.Archive.Extract` using confined directory-relative `File.OpenRoot`, `File.OpenWriteAt`, `File.MoveAt`, `Directory.CreateAt`, and `Temp.CreateDirectory`.
  Enforces strict path validation, collision detection, symlink and special-file rejection, streaming bounds, atomic temporary-part staging, and rollback that removes only extraction-created entries and leaves the destination unpublished.

### Independent interop

Exchanged fixtures in both directions with Python 3.14 on WSL2 Linux (`zlib`, `compression.zstd` / `libzstd`, `zipfile`, and `tarfile`):

- `Std.Compress.Deflate` <-> `zlib (wbits=-15)` passed in both directions.
- `Std.Compress.Zlib` <-> `zlib (level=9)` passed in both directions.
- `Std.Compress.Zstd` <-> `compression.zstd` (`libzstd`) passed in both directions across 6 payloads (`FPAS / libzstd` bytes):
  `empty 0 -> 13 / 9`, `rle 50000 -> 15 / 20`, `skewed901 901 -> 498 / 377`, `skewed16k 16384 -> 8909 / 6359`, `mixed 162890 -> 11957 / 3174`, `random 16384 -> 16398 / 16394`.
- Benchmark Zstd payloads (`FPAS` encoded sizes and ratios): `rep 8192 -> 85 B [0.010]`, `mixed 6944 -> 2191 B [0.316]`, `incomp 8192 -> 8206 B [1.002]`.
- `Std.Archive.Zip` <-> `zipfile` passed in both directions (`testzip() is None`).
- `Std.Archive.Tar` <-> `tarfile` (`PAX_FORMAT` with long UTF-8 path) passed in both directions.

### Test verification

| Target | Command / suite | Result |
| --- | --- | --- |
| Windows x86-64 | `bin\fpas.exe check fpas.workspace` | `110/110` passed |
| Windows x86-64 | `bin\fpas.exe fmt --check` (Phase 4 files) | exit `0` |
| Windows x86-64 | `bin\fpas.exe lint --syntax-only` (Phase 4 files) | `0` errors |
| Windows x86-64 | `tests/fpas/std/compress-tests.fpasproj` | `30 passed, 0 failed` |
| Windows x86-64 | `tests/fpas/std/archive-tests.fpasproj` | `15 passed, 0 failed` |
| Windows x86-64 | `tests/fpas/std/graphics-tests.fpasproj` | `76 passed, 0 failed` |
| Windows x86-64 | `tests/native/native-tests.fpasproj --filter ArchiveExtract` | `10 passed, 0 failed` |
| Windows x86-64 | `docs/pascal/std/archive` and `docs/pascal/std/compress` doc examples | `1 passed, 0 failed` each (`3797 ms`, `3937 ms`) |
| Windows x86-64 | `.\build.ps1 test --all` | CTest `8/8`, workspace `4106 passed, 7 failed` (2 doc examples fixed and passing; 3 timeouts passed solo: `ProfilesScienceCasesAndSavesProfiles` `108062 ms`, `RejectsPrivatePhase6FieldAccessAndConstruction` `31641 ms`, `EmitterChecksBufferLimitsAndSsaModule` `64188 ms`; `TextureSamplerLifetime` fixed and passing solo `10187 ms`; expected dev-vs-release `PublishedCompilerReproducesItself`) |
| Linux x86-64 (WSL2) | `tests/fpas/std/compress-tests.fpasproj` | `30 passed, 0 failed` |
| Linux x86-64 (WSL2) | `tests/fpas/std/archive-tests.fpasproj` | `15 passed, 0 failed` |
| Linux x86-64 (WSL2) | `tests/fpas/std/graphics-tests.fpasproj` | `76 passed, 0 failed` |
| Linux x86-64 (WSL2) | `tests/native/native-tests.fpasproj --filter ArchiveExtract` | `10 passed, 0 failed` |
| Linux x86-64 (WSL2) | `docs/pascal/std/archive` and `docs/pascal/std/compress` doc examples | `1 passed, 0 failed` each (`5752 ms`, `7894 ms`) |
| Linux x86-64 (WSL2) | `TextureSamplerLifetime` and `EveryCodeHasANegativeTest` (after fix and sync) | `1 passed, 0 failed` each (`10121 ms`, `411 ms`) |
| Linux x86-64 (WSL2) | `./build.sh test --all` | CTest `8/8`, workspace `4098 passed, 15 failed` (2 doc examples fixed and passing; 10 contention failures passed solo: `DrawsAndEditsWithCuiWithoutAWindow` `119983 ms`, `VerifiesPhase3RenderingSelectionAndGameOverlay` `174613 ms`, `RejectsPrivatePhase6FieldAccessAndConstruction` `50201 ms`, `EmitterChecksBufferLimitsAndSsaModule` `59818 ms`, `EveryGuideIsDiscoverableAndItsLookupsResolve` `76622 ms`, `BothInterfacesBuildAndTheirHeadlessTestsRun` `57432 ms`, `StartersPreviewCreateValidateAndRejectOccupiedTargets` `46420 ms`, `SharedRuntimeDependenciesRetainTheirAbiBindings` `44642 ms`, `RejectsMismatchedEpochAndUnitTypesAtCompileTime` `21780 ms`, `RejectsMismatchedAngleAndLengthTypesAtCompileTime` `15815 ms`; `TextureSamplerLifetime` fixed and passing solo `10121 ms`; `EveryCodeHasANegativeTest` passing after full WSL2 sync `411 ms`; contention timeout on `PublishedCompilerReproducesItself`) |

Notes:

- `Tests.Native.Graphics.Renderer.TextureSamplerLifetime` failed after `main` commit `d0e5326a4` updated `src/fpas/std/graphics/vulkan/samplers.fpas` to enable mipmap interpolation (`Mipmap := Filter`, `MaxLod := 14.0` for linear samplers). Updated `tests/native/graphics/samplers.fpas` to match; it now passes on both Windows (`10187 ms`) and WSL2 Linux (`10121 ms`).
- `DiagnosticCodes.EveryCodeHasANegativeTest` (`FP3095`) failed in the stale WSL2 mirror; after syncing the full worktree with `rsync`, it passes on both Windows (`375 ms`) and WSL2 Linux (`411 ms`).
- `PublishedCompilerReproducesItself` compares against a `--release` compiler produced by `dist`/`bootstrap` and does not match a local `dev` build.

### Baseline comparison (gzip and PNG)

Measured with `--iterations 3 --warmup 1`. `images` numbers reflect the post-`Zlib.DecompressExact` zero-copy fix.

| Case | Baseline Win Median | Baseline Win Alloc | Baseline Win Native | Post-P4 Win Median | Post-P4 Win Alloc | Post-P4 Win Native | Post-P4 Linux Median | Post-P4 Linux Alloc | Post-P4 Linux RSS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `gzip-encode` | `193.446 ms` | `16.3 MiB` | `15.3 MiB` | `225.8 ms` | `16.3 MiB` | `15.2 MiB` | `201.8 ms` | `16.3 MiB` | `7.5 MiB` |
| `gzip-decode` | `107.992 ms` | `3.9 MiB` | `1.6 MiB` | `132.2 ms` | `3.9 MiB` | `1.6 MiB` | `117.4 ms` | `3.9 MiB` | `7.5 MiB` |
| `gzip-stream` | `161.549 ms` | `5.0 MiB` | `4.3 MiB` | `190.6 ms` | `5.0 MiB` | `4.4 MiB` | `165.0 ms` | `5.0 MiB` | `7.0 MiB` |
| `png-decode` | `2898.453 ms` | `44.3 MiB` | `41.4 MiB` | `3577.599 ms` | `44.6 MiB` | `41.5 MiB` | `3234.433 ms` | `44.6 MiB` | `7.2 MiB` |
| `png-none` | `3079.850 ms` | `44.3 MiB` | `41.4 MiB` | `3625.914 ms` | `44.6 MiB` | `41.5 MiB` | `3325.545 ms` | `44.6 MiB` | `7.1 MiB` |
| `png-up` | `3066.443 ms` | `44.3 MiB` | `41.4 MiB` | `3584.210 ms` | `44.6 MiB` | `41.5 MiB` | `3425.675 ms` | `44.6 MiB` | `7.0 MiB` |
| `png-average` | `3118.793 ms` | `44.3 MiB` | `41.4 MiB` | `3619.518 ms` | `44.6 MiB` | `41.5 MiB` | `3445.209 ms` | `44.6 MiB` | `7.0 MiB` |
| `png-paeth` | `3228.605 ms` | `44.3 MiB` | `41.4 MiB` | `3337.263 ms` | `44.6 MiB` | `41.5 MiB` | `3367.501 ms` | `44.6 MiB` | `7.1 MiB` |
| `png-large` | `18099.279 ms` | `168.7 MiB` | `167.5 MiB` | `15501.304 ms` | `169.0 MiB` | `167.8 MiB` | `13559.694 ms` | `169.0 MiB` | `8.4 MiB` |
| `png-adam7` | `7334.072 ms` | `43.3 MiB` | `41.4 MiB` | `8248.044 ms` | `43.4 MiB` | `41.5 MiB` | `7589.330 ms` | `43.4 MiB` | `7.3 MiB` |

### Benchmarks (`benchmarks/runner/benchmarks.fpasproj -- --only archives --iterations 3 --warmup 1`)

| Case | Win Median | Win RSS | Win Alloc | Win Native | Linux Median | Linux RSS |
| --- | --- | --- | --- | --- | --- | --- |
| `archives-deflate-encode` | `81.9 ms` | `10.8 MiB` | `3.9 MiB` | `3.8 MiB` | `77.6 ms` | `7.4 MiB` |
| `archives-deflate-decode` | `45.2 ms` | `11.2 MiB` | `10.3 MiB` | `2.0 MiB` | `40.5 ms` | `8.4 MiB` |
| `archives-zlib-encode` | `239.3 ms` | `11.2 MiB` | `5.9 MiB` | `4.1 MiB` | `242.7 ms` | `8.0 MiB` |
| `archives-zlib-decode` | `193.8 ms` | `10.7 MiB` | `3.3 MiB` | `1.5 MiB` | `199.4 ms` | `7.4 MiB` |
| `archives-zstd-encode-rep` | `21.0 ms` | `11.7 MiB` | `10.8 MiB` | `10.1 MiB` | `12.2 ms` | `8.2 MiB` |
| `archives-zstd-encode-mixed` | `73.5 ms` | `13.2 MiB` | `15.0 MiB` | `10.2 MiB` | `66.5 ms` | `9.8 MiB` |
| `archives-zstd-encode-incomp` | `31.9 ms` | `11.6 MiB` | `11.4 MiB` | `11.3 MiB` | `23.7 ms` | `8.3 MiB` |
| `archives-zstd-decode` | `463.9 ms` | `13.3 MiB` | `11.8 MiB` | `8.5 MiB` | `480.6 ms` | `9.7 MiB` |
| `archives-zip-write` | `104.1 ms` | `11.7 MiB` | `16.3 MiB` | `15.3 MiB` | `100.7 ms` | `8.2 MiB` |
| `archives-zip-read` | `42.3 ms` | `11.9 MiB` | `10.0 MiB` | `2.6 MiB` | `41.0 ms` | `9.1 MiB` |
| `archives-tar-write` | `65.5 ms` | `10.5 MiB` | `3.4 MiB` | `3.0 MiB` | `60.8 ms` | `7.0 MiB` |
| `archives-tar-read` | `17.2 ms` | `8.6 MiB` | `1.5 MiB` | `894.8 KiB` | `9.8 ms` | `5.2 MiB` |

### Remaining limits

- `Std.Archive.Zip` supports single-volume ZIP32 (`Stored` and `Deflated`) and rejects ZIP64, encryption, multi-disk archives, and symlinks.
- `Std.Compress.Zlib` rejects preset dictionaries (`FDICT = 1`).
- `Std.Compress.Zstd` rejects frames that require an external dictionary ID.
- `Std.Archive.Tar` supports USTAR plus bounded PAX `path` and `size` records and rejects sparse files, links, and special entry types.
- Inside the Windows container sandbox, `NtSetInformationFile(FileRenameInformation)` with a non-null `RootDirectory` returns `STATUS_INVALID_HANDLE` (`OS error 6`) for `Std.Io.Fs.File.MoveAt`. Outside the sandbox, confined `File.MoveAt` succeeds and `ArchiveExtract` passes all 10 tests.
- See [language-gaps.md](../language-gaps.md) for uniqueness loss on nested `var` buffers (`Zstd.Decode.PushHistoryByte`) and related compiler notes.
