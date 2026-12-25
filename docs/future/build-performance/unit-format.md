# Binary format for `.fpunit` and `.fplib`

This document defines the Step 2 wire format for [Unified unit package plan](unit-package-plan.md).
It follows the invalidation contract in [Semantic boundary for `.fpunit`](unit-boundary.md).

## Encoding primitives

Reuse the existing encoder and decoder in [stream.fpas](../../../src/fpas/compiler/compiler/source/wire/stream.fpas) and the 32-bit checksum in `Compiler.Source.Wire`:

- `Number`, `Wide`, `Flag`, `Frame`, `Text`, and `Numbers`.
- Little-endian 32-bit `Checksum` trailer over bytes `0 .. Length - 4`.
- Bounded slice reads so loaders decode only requested sections.

Digest frames hold the 40-byte digests used by [stdunits.fpas](../../../src/fpas/compiler/compiler/workspace/stdunits.fpas).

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
| `InterfaceDigest` | `Frame` (40 bytes) | Exported declarations, type layouts, exported flow facts, and imported `InterfaceDigest` values |
| `BodyDigest` | `Frame` (40 bytes) | Raw source bytes and compiler/target identity |
| Imports | `Count` + `(UnitName: Text, InterfaceDigest: Frame)` | Checked eagerly before trusting any section |
| Section table | 5 pairs of `(Offset: Number, Length: Number)` | Byte ranges relative to the start of the payload area (`0, 0` means absent) |

### Sections

| Index | Name | Loading | Contents |
| --- | --- | --- | --- |
| `0` | `Interface` | Eager | Exported symbols, types, constants, globals, routines, C imports, and compact flow flags per routine slot (`MayReturn`, `HostEffect` restriction code, `ContractCall` allowed) |
| `1` | `Code` | Lazy | Relocatable machine code based on [unitobject.fpas](../../../src/fpas/compiler/compiler/ssa/unitobject.fpas): local tables (`Strings`, `Names`, `TypeKeys`, `Globals`, `CImports`, `CLibraries`) and routine entries keyed by `SlotIndex` (`Flags`, `TailWords`, `EntryOffset`, `Code`, `Links`) |
| `2` | `Templates` | On demand | Compact ASTs and capture metadata for generic record and routine declarations |
| `3` | `Body` | On demand | Checked body and full syntax tree for diagnostics, `fpas query`, `fpas lint`, and refactoring |
| `4` | `Specs` | Lazy | Cached concrete generic specializations owned by this unit: record layouts and field defaults keyed by `TypeInstanceKey`, and specialized routine objects keyed by canonical `Origin.Key` |

Section `1` (`Code`) and Section `4` (`Specs`) omit per-routine `SigKey` checks on the fast path because header digests already guarantee matching interfaces.
They replace `Prebuilt.TrySkipConcrete`, `Prebuilt.TrySkipGeneric`, and unconditional `CompileRecord` execution during warm dev builds.

## `.fplib` layout (library or standard library archive)

A `.fplib` file bundles multiple `.fpunit` payloads and their project metadata into one indexed archive.

| Field | Wire type | Purpose |
| --- | --- | --- |
| Magic | 8 raw bytes (`FPASLIB1`) | Identifies a library archive |
| Format version | `Number` (`1`) | Rejects incompatible layouts |
| Target | `Text` | Target identifier |
| Compiler digest | `Frame` (40 bytes) | Compiler executable digest |
| Library digest | `Frame` (40 bytes) | Content digest of manifests and unit sources |
| Manifest slice | `(Offset: Number, Length: Number)` | Encoded project graph (replaces `std.index`) |
| Unit index | `Count` + `(UnitName: Text, RelPath: Text, InterfaceDigest: Frame, BodyDigest: Frame, Offset: Number, Length: Number)` | Maps each unit to its `.fpunit` slice |
| Payloads | Raw bytes | Manifest slice followed by concatenated `.fpunit` slices |
| Trailer | 4 raw bytes (`U32`) | Checksum covering header, index, and payloads |

When a `.fpunit` is embedded inside a `.fplib`, its inner checksum is omitted (length `0` trailer flag) because the outer archive checksum already covers every byte.

## Validation and fast path

1. Validate magic, version, target, compiler digest, and outer checksum.
2. Check `BodyDigest` for editable local units, or the library digest for read-only archives such as `std.fplib`.
3. Check every `(UnitName, InterfaceDigest)` entry in the header import table against the active workspace.
4. When all checks pass:
   - Load Section `0` (`Interface`) and its flow flags.
   - Skip `Deferred.Drain` string-key checks and link Section `1` (`Code`) by `(UnitIndex, SlotIndex)`.
   - Reuse cached record layouts and generic routines from Section `4` (`Specs`).
   - Slice Section `2` (`Templates`) or Section `3` (`Body`) only when a caller instantiates a new generic or requests diagnostics/queries.
5. When any check fails or a slice is corrupt, discard the cached entry and recompile that unit from source.

## Replaced files

| Current file | Replaced by |
| --- | --- |
| `std/std.index` | Manifest slice inside `std/std.fplib` |
| `std/std.units` | Sections `0`, `2`, and `3` inside `std/std.fplib` |
| `std/<target>.fpstd` | Sections `1` and `4` inside `std/std.fplib` |
| `<cache>/<key>.unit-1` | Section `0` inside `<cache>/<key>.fpunit` |
| `<cache>/<key>.body-1` | Sections `2` and `3` inside `<cache>/<key>.fpunit` |
| `<cache>/objects/<key>.fpobj` | Sections `1` and `4` inside `<cache>/<key>.fpunit` |

`runtime/<target>.fpar` remains separate as the static, demand-linked runtime archive.
