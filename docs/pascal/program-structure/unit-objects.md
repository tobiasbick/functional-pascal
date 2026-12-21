# Unit objects

By default, `build`, `run` and `test` compile in development mode.
FPAS can reuse native code for individual routines when it must rebuild an executable.
Use `--release` for whole-program optimization and inlining.
Release and debugger builds bypass unit objects.

## Build and link flow

1. The compiler checks the sources and records a fingerprint for each unit and its transitive imports.
2. Lowering registers declarations and emits reachable bodies on demand. Each eligible routine records its declaring unit in `ObjectUnit`.
3. The compiler reads objects for live units. It checks each bundle before linking it.
4. For a local unit without a valid object, the compiler generates and saves the eligible routines together.
5. The backend checks the routine name, declaring unit, signature and relocation targets. It emits any missing or incompatible routine from its SSA graph.

The compiler keeps the selected objects with each target until it writes that executable.
Generated closures and generic instances use the normal code generator.
A cached unit can contain a subset of its routines. An empty object records that the build found no eligible routines.

## Wire format

A `.fpobj` file contains a length-prefixed `FPAS OBJ 3 <target>` header, a fingerprint and tables for names, strings and types.
Each routine stores its name, signature, entry offset, x86-64 code and relocation entries.
A checksum covers the bundle.

The standard-library archive starts with a length-prefixed `FPAS STD 3 <target>` header.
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
- [Relocatable x86-64 object builder](../../../src/fpas/compiler/compiler/backend/x64/object/builder.fpas)
- [Unit object linker](../../../src/fpas/compiler/compiler/backend/x64/object/link.fpas)
- [Unit object cache and lazy loading](../../../src/fpas/compiler/compiler/output/cache/objects.fpas)
- [Standard-library native archive builder](../../../src/fpas/compiler/compiler/output/stdarchive.fpas)
