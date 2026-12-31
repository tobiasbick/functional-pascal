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
5. The linker resolves each referenced bundle key once. It adds missing type descriptors, globals, C libraries, C imports and routine stubs from the link manifests.
   The linker assigns the final global slots in initializer order. Reachability, object selection and code emission use the same table of program IDs.
   For a routine that still has an SSA graph, the linker can use a cached object only if its keys resolve in the program.
6. The backend traverses prebuilt dependencies during reachability, checks the routine key, signature, flags and relocation targets, and emits any missing or incompatible routine from its SSA graph.

The compiler keeps the selected objects with each target until it writes that executable.
Non-nested generic specializations, generic record members, closures, nested routines and array factory wrappers carry canonical link keys so both those routines and their callers can reuse cached code.
A build can reach only some routines in a unit. An empty object records that the build found no eligible routines.
When another build compiles more routines for the same unit digest, it keeps the earlier code and its local link tables.
A new routine replaces only entries with the same key and an overlapping execution mode.
The loader selects the compatible entries before it builds the routine index.
When the specialization context changes, the compiler checks the individual stamps before it reuses generic code.

## Wire format

A local unit package (`.fpunit`) stores concrete code in `SectionCode` and generic specializations in `SectionSpecs`.
The standard library archive (`std/std.fplib`) stores one combined bundle per unit in `SectionCode`. See [unit format](unit-format.md) for the outer package and archive headers.

The section starts with a length-prefixed `FPAS OBJ 10 <target>` header and a bundle count.
Each bundle contains a fingerprint, local tables, routine entries and a framed link manifest.
The local tables hold names, strings, types, globals, initializer keys, record release keys, C imports and C libraries.
Each routine stores its canonical key, structural signature key, declaring unit name, capture count, callable signature type key, optional generic origin, flags, maximum tail-call argument count, entry offset, x86-64 code and relocation entries.
A counted integer array holds the relocation entries. Each entry contains a code offset, a target kind and an index. The decoder rejects partial entries, invalid kinds, invalid references and offsets that cannot hold a four-byte patch.
The linker resolves these local references against the complete program.
The link manifest starts with a counted list of UTF-8 byte lengths. The first length is zero for the empty string.
All other lengths are positive. The corresponding bytes follow in string ID order.
The linker calculates the end of each string and decodes each referenced string once.

A counted list of byte lengths gives the size of each type body.
Each type entry has a key ID and a body. The length excludes the key.
The linker checks that each body fits in the payload, then skips the bodies of known types.
Each new type must fit its own frame.
The body can contain layout data, a release routine, generic arguments and C aggregate information.
The tables for globals, C libraries and C imports follow the type entries.
The manifest tests use the same decoder and linker as the compiler.
The package or archive checksum covers the entire section. The loader reads its bundles in one bounded stream.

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

The compiler reads the [code section](unit-format.md#sections) directly from a verified archive.
The decoder checks each field against the end of that section.

## Source

- [Bundle and relocation data](../../../../src/fpas/compiler/compiler/backend/x64/object/model.fpas)
- [Structural keys for program objects](../../../../src/fpas/compiler/compiler/backend/x64/object/keys.fpas)
- [Manifest encoding and decoding](../../../../src/fpas/compiler/compiler/backend/x64/object/descriptors.fpas)
- [Prebuilt lowering matcher](../../../../src/fpas/compiler/compiler/lowering/deferred/prebuilt.fpas)
- [Unit selection and bundling](../../../../src/fpas/compiler/compiler/backend/x64/object/builder.fpas)
- [Routine code and relocations](../../../../src/fpas/compiler/compiler/backend/x64/object/capture.fpas)
- [Bundle tables and symbol keys](../../../../src/fpas/compiler/compiler/backend/x64/object/tables.fpas)
- [Unit object linker](../../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas)
- [Unit object link manifest materializer](../../../../src/fpas/compiler/compiler/backend/x64/object/manifest.fpas)
- [Unit object manifest tests](../../../../tests/fpas/compiler/unit/unitobjectmanifest.fpas)
- [Unit object cache and lazy loading](../../../../src/fpas/compiler/compiler/output/cache/objects.fpas)
- [Unified `.fpunit` codec](../../../../src/fpas/compiler/compiler/workspace/fpunit.fpas) (see [unit format](unit-format.md))
- [Unified `.fplib` archive codec](../../../../src/fpas/compiler/compiler/workspace/fplib.fpas)
- [Standard-library archive builder](../../../../src/fpas/compiler/compiler/output/stdlib.fpas)
- [Standard-library native archive builder](../../../../src/fpas/compiler/compiler/output/stdarchive.fpas)
