# Unit objects

By default, `build`, `run` and `test` compile in development mode.
FPAS can reuse native code for individual routines when it must rebuild an executable.
Use `--release` for whole-program optimization and inlining.
Release and debugger builds bypass unit objects.

The `PureScalar` flag identifies checked routines that can participate in scalar call reuse.
A prebuilt header has no executable SSA graph for [constant evaluation](../compiler/native-backend.md#scalar-ssa).
The optimizer keeps the call when it cannot inspect the body.

## Build and link flow

1. The compiler checks the sources and records a fingerprint for each unit and its transitive imports.
2. Before lowering, the compiler prepares the unit-object cache and the standard-library archive index.
3. Lowering registers declarations and emits reachable bodies on demand. Each eligible routine records its declaring unit in `ObjectUnit`.
   When a unit already has a valid prebuilt bundle whose signature and outgoing references resolve in the active image, lowering records the prebuilt header and enqueues its callees without constructing SSA.
4. For a live local unit without a valid object, the compiler generates and saves the eligible routines together.
5. Before backend code generation, the linker can materialize missing type descriptors, globals, C libraries, C imports, and prebuilt routine stubs from the bundle link manifests.
6. The backend traverses prebuilt dependencies during reachability, checks the routine key, signature, flags and relocation targets, and emits any missing or incompatible routine from its SSA graph.

The compiler keeps the selected objects with each target until it writes that executable.
Non-nested generic specializations, generic record members, closures, nested routines and array factory wrappers carry canonical link keys so both those routines and their callers can reuse cached code.
A cached unit can contain a subset of its routines. An empty object records that the build found no eligible routines.

## Wire format

Local unit packages (`.fpunit`) and the standard-library archive (`std/std.fplib`) wrap these bundles in their `SectionCode` slice. See [unit format](unit-format.md) for the outer package and archive headers.

A code bundle contains a length-prefixed `FPAS OBJ 7 <target>` header, a fingerprint, tables for names, strings, types, globals, global initializer keys, owned global initializer keys, record release routine keys, C imports and C libraries, routine entries, and a framed link manifest payload.
Each routine stores its canonical key, structural signature key, declaring unit name, capture count, callable signature type key, optional generic origin, flags, maximum tail-call argument count, entry offset, x86-64 code and relocation entries.
The link manifest payload starts with a local string table and stores length-framed type entries (including layouts, release routine names, generic origins and C aggregates), globals (including initializer routine names, mutability and ownership), C libraries and C imports.
The linker skips type bodies for keys it already knows. Each new type must fit its own frame.
The manifest tests use the same decoder and linker as the compiler.
Decoders can skip already-known type entries in constant time without parsing their bodies or decoding their strings.
A checksum covers the bundle.
When the outer package or archive already verified its checksum, the loader calls `DecodeTrusted` to skip a second checksum pass.

The lower-level standard-library bundle format starts with a length-prefixed `FPAS STD 7 <target>` header.
Its index maps each unit name to a byte range. The index has its own checksum.
The compiler reads the bundle into memory and decodes only the requested entries.

## Prebuilt standard-library archive

The SDK build generates one archive in `std/`.

| Command | Output | Contents |
| --- | --- | --- |
| `fpas runtime std-lib OUTPUT` | `std.fplib` | Project manifests, unit interfaces, deferred bodies, and relocatable native code for the target |

FPAS validates the archive against the compiler, target, and SDK fingerprints.
If the archive is missing or its checksum fails, FPAS reads the standard library from source.
It also validates each unit against its source and imports, including edits in a copy selected with `--std-root`.

The [build driver](build-source.md#build-driver) writes `fpas.units` or `fpas.exe.units` next to the executable.
This file contains three SHA-256 values in lowercase hexadecimal, without separators.
They identify the executable, the unit producer and the first two fields together.
The [cache reader](../../../../src/fpas/compiler/compiler/workspace/cache.fpas) checks the executable and the checksum.
A missing or invalid record selects the exact executable digest.
Build receipts and test executables always use the exact compiler digest.

An edit to CLI help can retain compatible unit data.
Changes to compiler semantics, serialization, code generation or the runtime invalidate that data.
When the SDK manifests, paths and declared unit names still match, a local build can keep the archive as a cache.
FPAS checks the current source digest and import stamps before it uses an entry.
It compiles changed units from source when a project needs them.
The release command requires an archive for the complete current set of sources.

The lower-level internal commands (`fpas runtime index`, `fpas runtime std-units`, and `fpas runtime std-archive`) remain available for isolated index and bundle tests.

## Source

- [Unit object format and archive index](../../../../src/fpas/compiler/compiler/ssa/unitobject.fpas)
- [Prebuilt lowering matcher](../../../../src/fpas/compiler/compiler/lowering/deferred/prebuilt.fpas)
- [Relocatable x86-64 object builder](../../../../src/fpas/compiler/compiler/backend/x64/object/builder.fpas)
- [Unit object linker](../../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas)
- [Unit object link manifest materializer](../../../../src/fpas/compiler/compiler/backend/x64/object/manifest.fpas)
- [Unit object manifest tests](../../../../tests/fpas/compiler/unit/unitobjectmanifest.fpas)
- [Unit object cache and lazy loading](../../../../src/fpas/compiler/compiler/output/cache/objects.fpas)
- [Unified `.fpunit` codec](../../../../src/fpas/compiler/compiler/workspace/fpunit.fpas) (see [unit format](unit-format.md))
- [Unified `.fplib` archive codec](../../../../src/fpas/compiler/compiler/workspace/fplib.fpas)
- [Standard-library archive builder](../../../../src/fpas/compiler/compiler/output/stdlib.fpas)
- [Standard-library native archive builder](../../../../src/fpas/compiler/compiler/output/stdarchive.fpas)
