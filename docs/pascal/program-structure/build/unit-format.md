# Binary format for `.fpunit` and `.fplib`

This page defines the wire format for local unit packages (`.fpunit`) and bundled library archives (`.fplib`).
See [Unit objects](unit-objects.md) for the `SectionCode` bundle format and [Build caches](../cli/cache.md#native-unit-packages) for cache storage rules.
See [Semantic boundary proposal](../../../future/build-performance/unit-boundary.md) for proposed invalidation changes.

## Encoding primitives

The codecs reuse the encoder and decoder in [stream.fpas](../../../../src/fpas/compiler/compiler/source/wire/stream.fpas) and the 32-bit checksum in `Compiler.Source.Wire`:

- `Number`, `Wide`, `Flag`, `Frame`, `Text`, and `Numbers`.
- Little-endian 32-bit `Checksum` trailer over bytes `0 .. Length - 4`.
- Bounded slice reads so loaders decode only requested sections.

Digest frames hold the 40-byte digests used by [stdunits.fpas](../../../../src/fpas/compiler/compiler/workspace/stdunits.fpas).

## `.fpunit` layout (one compiled unit)

Each `.fpunit` file contains a header, five optional section ranges, the section payloads, and a checksum trailer.

### Header (eager)

| Field | Wire type | Purpose |
| --- | --- | --- |
| Magic | 8 raw bytes (`FPASUNT1`) | Identifies a single unit package |
| Format version | `Number` (`1`) | Rejects incompatible layouts |
| Target | `Text` | Target identifier (for example `windows-x86_64`) |
| Compiler digest | `Frame` (40 bytes) | Rejects packages built by another compiler binary |
| Unit name | `Text` | Qualified unit name or `$program` |
| `InterfaceDigest` | `Frame` (40 bytes) | Interface digest for cross-unit checks |
| `BodyDigest` | `Frame` (40 bytes) | Body digest for local unit checks |
| Imports | `Count` + `(UnitName: Text, InterfaceDigest: Frame)` | Checked eagerly before trusting a package |
| Section table | 5 pairs of `(Offset: Number, Length: Number)` | Byte ranges relative to the start of the payload area (`0, 0` means absent) |

### Sections

| Index | Name | Loading | Contents |
| --- | --- | --- | --- |
| `0` | `Interface` | Eager | Exported symbols, types, constants, globals, routines, C imports, and summary flags |
| `1` | `Code` | Lazy | Relocatable machine code bundle encoded by [unitobject.fpas](../../../../src/fpas/compiler/compiler/ssa/unitobject.fpas) |
| `2` | `Templates` | On demand | Compact ASTs and capture metadata for generic declarations |
| `3` | `Body` | On demand | Checked body and full syntax tree for diagnostics, `fpas query`, `fpas lint`, and refactoring |
| `4` | `Specs` | Lazy | Cached generic specialization bundles encoded by [unitspecs.fpas](../../../../src/fpas/compiler/compiler/ssa/unitspecs.fpas) |

## `.fplib` layout (library or standard library archive)

A `.fplib` file bundles multiple `.fpunit` payloads and their project metadata into one indexed archive.

| Field | Wire type | Purpose |
| --- | --- | --- |
| Magic | 8 raw bytes (`FPASLIB1`) | Identifies a library archive |
| Format version | `Number` (`1`) | Rejects incompatible layouts |
| Target | `Text` | Target identifier |
| Compiler digest | `Frame` (40 bytes) | Compiler executable digest |
| Library digest | `Frame` (40 bytes) | Content digest of manifests and unit sources |
| Manifest slice | `(Offset: Number, Length: Number)` | Encoded project graph |
| Unit index | `Count` + `(UnitName: Text, RelPath: Text, InterfaceDigest: Frame, BodyDigest: Frame, Offset: Number, Length: Number)` | Maps each unit to its `.fpunit` slice |
| Payloads | Raw bytes | Manifest slice followed by concatenated `.fpunit` slices |
| Trailer | 4 raw bytes (`U32`) | Checksum covering header, index, and payloads |

An embedded `.fpunit` inside a `.fplib` omits its inner checksum (zero trailer length) because the outer archive checksum covers every byte.

## Validation and loading

1. Validate magic, format version, target, compiler digest, and outer checksum.
2. Check `BodyDigest` for editable local units, or the library digest for read-only archives such as `std/std.fplib`.
3. Check every `(UnitName, InterfaceDigest)` entry in the header import table.
4. Load Section `0` (`Interface`) eagerly, and slice Section `1` (`Code`), Section `2` (`Templates`), Section `3` (`Body`), or Section `4` (`Specs`) on demand.
5. Discard the cached entry and recompile that unit from source when a check fails or a slice is corrupt.

`runtime/<target>.fpar` remains separate as the static, demand-linked [runtime archive](runtime-archive.md).

## Source

- [Unified `.fpunit` codec](../../../../src/fpas/compiler/compiler/workspace/fpunit.fpas)
- [Generic specialization section codec](../../../../src/fpas/compiler/compiler/ssa/unitspecs.fpas)
- [Unified `.fplib` archive codec](../../../../src/fpas/compiler/compiler/workspace/fplib.fpas)
- [Standard-library archive builder](../../../../src/fpas/compiler/compiler/output/stdlib.fpas)
- [Unit package tests](../../../../tests/fpas/compiler/unit/fpunit.fpas)
