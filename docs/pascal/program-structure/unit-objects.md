# Unit objects

By default, `build`, `run` and `test` compile in development mode.
FPAS can reuse native code for individual routines when it must rebuild an executable.
Use `--release` for whole-program optimization and inlining.
Release and debugger builds bypass unit objects.

## Build and link flow

1. The compiler checks the sources and records a fingerprint for each unit and its transitive imports.
2. Before lowering, the compiler prepares the unit-object cache and the standard-library archive index.
3. Lowering registers declarations and emits reachable bodies on demand. Each eligible routine records its declaring unit in `ObjectUnit`.
   When a unit already has a valid prebuilt bundle whose signature and outgoing references resolve in the active image, lowering records the prebuilt header and enqueues its callees without constructing SSA.
4. For a live local unit without a valid object, the compiler generates and saves the eligible routines together.
5. The backend traverses prebuilt dependencies during reachability, checks the routine key, signature, flags and relocation targets, and emits any missing or incompatible routine from its SSA graph.

The compiler keeps the selected objects with each target until it writes that executable.
Non-nested generic specializations, generic record members, closures, nested routines and array factory wrappers carry canonical link keys so both those routines and their callers can reuse cached code.
A cached unit can contain a subset of its routines. An empty object records that the build found no eligible routines.

## Wire format

A `.fpobj` file contains a length-prefixed `FPAS OBJ 5 <target>` header, a fingerprint and tables for names, strings, types, globals, C imports and C libraries.
Each routine stores its canonical key, signature, flags, maximum tail-call argument count, entry offset, x86-64 code and relocation entries.
A checksum covers the bundle.

The standard-library archive starts with a length-prefixed `FPAS STD 5 <target>` header.
Its index maps each unit name to a byte range. The index has its own checksum.
The compiler reads the file into memory and decodes only the requested bundles.

## Prebuilt standard-library archive

The SDK build generates these files in `std/`, in order.

| Command | Output | Contents |
| --- | --- | --- |
| `fpas runtime index OUTPUT` | `std.index` | Project manifests, unit paths, exports and the SDK fingerprint |
| `fpas runtime std-units OUTPUT` | `std.units` | Indexed syntax trees, checked bodies and validation summaries |
| `fpas runtime std-archive OUTPUT` | `windows-x86_64.fpstd` or `linux-x86_64.fpstd` | Native objects for eligible standard-library routines |

Each command takes the output file path. The last two commands read `std.index` from the selected standard-library root.
Regenerate the files in this order after changing the SDK.
If the index checksum fails or the manifests differ from the index, FPAS reads the project graph from source.
The compiler checks the archive against the compiler and SDK fingerprints.
It also checks each unit against its source and imports, including private body changes in a copy selected with `--std-root`.

## Source

- [Unit object format and archive index](../../../src/fpas/compiler/compiler/ssa/unitobject.fpas)
- [Prebuilt lowering matcher](../../../src/fpas/compiler/compiler/lowering/deferred/prebuilt.fpas)
- [Relocatable x86-64 object builder](../../../src/fpas/compiler/compiler/backend/x64/object/builder.fpas)
- [Unit object linker](../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas)
- [Unit object cache and lazy loading](../../../src/fpas/compiler/compiler/output/cache/objects.fpas)
- [Standard-library native archive builder](../../../src/fpas/compiler/compiler/output/stdarchive.fpas)
