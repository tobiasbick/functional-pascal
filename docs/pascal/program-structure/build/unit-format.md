# Binary format for `.fpunit` and `.fplib`

This page defines the wire format for local unit packages (`.fpunit`) and bundled library archives (`.fplib`).
See [Unit objects](unit-objects.md) for the `SectionCode` bundle format and [Build caches](../cli/cache.md#native-unit-packages) for cache storage rules.
See [Incremental builds](../cli/cache.md#incremental-builds) for the checks that determine which units FPAS can reuse.

## Encoding primitives

The codecs share the [stream encoder and decoder](../../../../src/fpas/compiler/compiler/source/wire/stream.fpas) and the [32-bit checksum](../../../../src/fpas/compiler/compiler/source/wire.fpas).

- `Number`, `Wide`, `Flag`, `Frame`, `Text`, and `Numbers`.
- The four-byte trailer stores the low 32 bits of [XXH64](../../std/bytes/xxh64.md) in little-endian order. Use seed zero and include all bytes before the trailer.
- Bounded slice reads so loaders decode only requested sections.

Each content digest contains an eight-byte length and 32 SHA-256 bytes.

## `.fpunit` layout (one compiled unit)

Each `.fpunit` file contains a header, four optional section ranges, the section payloads, and a checksum trailer.

### Header (eager)

| Field | Wire type | Purpose |
| --- | --- | --- |
| Magic | 8 raw bytes (`FPASUNIT`) | Identifies a single unit package |
| Format version | `Number` (`2`) | Rejects incompatible layouts |
| Target | `Text` | Target identifier (for example `windows-x86_64`) |
| Compiler digest | `Frame` (40 bytes) | Identifies the [unit producer](unit-objects.md#prebuilt-standard-library-archive) |
| Unit name | `Text` | Qualified unit name or `$program` |
| `InterfaceDigest` | `Frame` (40 bytes) | Interface digest for cross-unit checks |
| `BodyDigest` | `Frame` (40 bytes) | Body digest for local unit checks |
| Imports | `Count` + `(UnitName: Text, InterfaceDigest: Frame)` | Checked eagerly before trusting a package |
| Section table | 4 pairs of `(Offset: Number, Length: Number)` | Byte ranges relative to the start of the payload area (`0, 0` means absent) |

### Sections

| Index | Name | Loading | Contents |
| --- | --- | --- | --- |
| `0` | `Interface` | Eager | Exported symbols, types, constants, globals, routines, C imports, and summary flags |
| `1` | `Code` | Lazy | Relocatable machine code bundles |
| `2` | `Body` | On demand | Checked body and full syntax tree for diagnostics, `fpas query`, `fpas lint`, and refactoring |
| `3` | `Specs` | Lazy | Generic specialization bundles and validation stamps |

The `Code` and `Specs` sections start with the text `FPAS OBJ 10 <target>` and a bundle count.
Each entry contains a list of validation stamps and one [unit object](unit-objects.md).
The list is empty for `Code`. A `Specs` entry has one stamp for each routine, in routine order.
The decoder checks every field against the section boundary and rejects trailing bytes.

### Checked symbols

The [symbol codec](../../../../src/fpas/compiler/compiler/semantic/driver/cache/body.fpas) writes declarations and local symbols in separate sections.
Each section starts with its own row count.
The declaration section also records the total number of symbols.
A unit with many exported names can have no local rows.
The reader checks each count against the bytes in that section and verifies the total when it loads the body.

The workspace owns the table that maps declaration keys to symbol IDs.
Each nested frame shares the archive bytes and has a separate end offset and text table.
A failed read cannot consume bytes from the next frame.
The checker applies a decoded section only after all its rows pass validation.

### Flow summaries

The interface payload stores a versioned [flow summary](../../../../src/fpas/compiler/compiler/semantic/driver/cache/summary.fpas).
An empty summary frame requires a new validation pass.
A verified summary contains the format version, flow stamp, export digest, public facts and local checks.
The checker computes the export digest from the exact bytes of the public facts.
A reader verifies the digest before it decodes those facts.
The public facts include the parallel execution flag.
Local call targets, indirect checks and the startup flag follow the public frame.
An exported symbol can record forbidden effects, writable parameter positions and the callback positions required for a pure call.
The positions use declaration order. The export fingerprint covers both lists.
When the summary fails validation, the checker analyzes the body again before it uses the guarantee.

## `.fplib` layout (library or standard library archive)

A `.fplib` file bundles multiple `.fpunit` payloads and their project metadata into one indexed archive.
The reader checks each range against the data in the archive.
The same rule applies to standalone units.
Each encoded offset and length must fit in a nonnegative signed 32-bit field.

| Field | Wire type | Purpose |
| --- | --- | --- |
| Magic | 7 raw bytes (`FPASLIB`) | Identifies a library archive |
| Format version | `Number` (`2`) | Rejects incompatible layouts |
| Target | `Text` | Target identifier |
| Compiler digest | `Frame` (40 bytes) | Unit producer digest |
| Library digest | `Frame` (40 bytes) | Content digest of manifests and unit sources |
| Manifest slice | `(Offset: Number, Length: Number)` | Encoded project graph |
| Unit index | `Count` + `(UnitName: Text, RelPath: Text, InterfaceDigest: Frame, BodyDigest: Frame, Offset: Number, Length: Number, Specializations: Texts)` | Maps each unit to its `.fpunit` slice and generic routines |
| Payloads | Raw bytes | Manifest slice followed by concatenated `.fpunit` slices |
| Trailer | 4 raw bytes (`U32`) | Checksum covering header, index, and payloads |

The reader maps a generic routine key to its candidate units in archive order.
The compiler opens only those candidates and checks the unit stamp, signature and compilation mode before reuse.
An absent key needs no scan of the unit payloads.

An embedded `.fpunit` inside a `.fplib` omits its inner checksum (zero trailer length) because the outer archive checksum covers every byte.
For a standalone package in a larger buffer, compute the checksum from the start of its slice to the start of its trailer.

Two archives can have the same library digest and different payload bytes.
For example, the builder can change the order of the embedded units while the sources stay the same.
The [project build cache](../cli/cache.md#incremental-builds) uses a separate fingerprint of the complete archive, including the trailer.

## Standard library build

The [builder](../../../../src/fpas/compiler/compiler/output/stdlib.fpas) reads the manifests and unit sources into one file cache.
The [SDK index](../../../../src/fpas/compiler/compiler/workspace/sdkindex.fpas) and the semantic checker use the same source bytes.
An [in-memory program](../../../../src/fpas/compiler/compiler/output/stdarchive.fpas) imports the public units of the workspace roots.
The [checker](../../../../src/fpas/compiler/compiler/analysis/stdunits.fpas) also checks private units in each referenced project.
These units stay private when a program imports the library.

The builder uses the checked units for both the semantic payloads and native code.
It packs both into `std.fplib` without writing intermediate archives.
The [SDK tests](../../../../tests/fpas/compiler/conformance/build/sdkcache.fpas) cover changes to exports, invalid private units and referenced projects.

## Validation and loading

1. Validate magic, format version, target, compiler digest, and outer checksum.
2. Check the library digest for an archive and the source digest of each requested unit.
   The requested unit header must match the name and both digests in the index.
   Its target and compiler digest must also match the archive header.
3. Check every `(UnitName, InterfaceDigest)` entry in the header import table.
4. Read Section `0` (`Interface`) and keep the matching Section `2` (`Body`) for later decoding.
   For an SDK unit, keep its range in the verified archive.
   For a native build, keep each verified package header until lowering completes.
   The compiler uses these headers for both local and SDK code. It reads specialization providers from the same SDK index.
   The body, code, and specializations use ranges in the same bytes, even if another build replaces the file.
   A check that needs no native output keeps only the local body bytes.
   Read Section `1` (`Code`) and Section `3` (`Specs`) as needed.
5. Discard the cached entry and recompile that unit from source when a check fails or a slice is corrupt.

`runtime/<target>.fpar` remains separate as the static, demand-linked [runtime archive](runtime-archive.md).

The [stream reader](../../../../src/fpas/compiler/compiler/source/wire/stream.fpas) uses `Past` as the exclusive end of an embedded payload.
It checks each field before it reads bytes or allocates an array.
The [stream tests](../../../../tests/fpas/compiler/unit/byteblocks.fpas) cover truncated fields followed by valid data and independent writer snapshots.

## Source

- [Unified `.fpunit` codec](../../../../src/fpas/compiler/compiler/workspace/fpunit.fpas)
- [Verified packages](../../../../src/fpas/compiler/compiler/workspace/cache/units.fpas)
- [Code and specialization section codec](../../../../src/fpas/compiler/compiler/backend/x64/object/codec.fpas)
- [Selection and partial updates of routine bundles](../../../../src/fpas/compiler/compiler/backend/x64/object/bundles.fpas)
- [Unified `.fplib` archive codec](../../../../src/fpas/compiler/compiler/workspace/fplib.fpas)
- [Standard-library archive builder](../../../../src/fpas/compiler/compiler/output/stdlib.fpas)
- [Unit package tests](../../../../tests/fpas/compiler/unit/fpunit.fpas)
