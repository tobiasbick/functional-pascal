# Compiler memory model

This plan is Track B of [Build performance](README.md).
It reduces managed allocations and ARC work in the compiler.
These costs set the time of cold builds (C0) and of each compiler phase in warm builds.

## Starting point

- A record that holds an owning field is a managed object. Each copy and each read from an array retains and releases it.
- [Caller storage](../../pascal/program-structure/compiler/native-layout.md#caller-storage) applies only to returned records with at most eight fields with value semantics.
- Hot compiler records exceed this limit. `Nodes.Node` in [nodes.fpas](../../../src/fpas/compiler/compiler/syntax/nodes.fpas) has 13 fields with two strings. `Ssa.Instruction` in [model.fpas](../../../src/fpas/compiler/compiler/ssa/model.fpas) has 10 fields with an `Inputs` array.
- A field of a `var` record passed to a call shares its sibling containers (`Op.ShareChild`). Later inserts then copy the whole table. Keep mutable hot tables in separate module variables or separate `var` parameters.
- A flat `array of int64` for unit-object relocations removed about 200,000 managed records per warm build and made `Finish` 36 percent faster in `gui-gallery`.

## Step B0: Allocation profile

Status: **done on Windows x86-64**.

```sh
bin/fpas profile self --sample --format json --limit 50 --output .temp-data/memory/cold.json src/fpas/compiler/fpas.fpasproj
bin/fpas profile self --sample --format json --limit 50 --output .temp-data/memory/gui-cold.json apps/gui-gallery/gui-gallery.fpasproj
```

Exact mode (without `--sample`) also records per-routine allocation counts. It takes about 3 to 4 minutes per target.

| Metric | `fpas.fpasproj` | `gui-gallery` |
| --- | ---: | ---: |
| `wallMs` | `31,484 ms` | `21,388 ms` |
| `arcMs` (share of `activeMs`) | `4,878 ms` (18.1 percent) | `4,422 ms` (25.5 percent) |
| `allocations` | `33.25 M` | `30.64 M` |
| `allocatedBytes` | `4.45 GB` | `3.93 GB` |
| `peakHeapBytes` | `564 MB` | `366 MB` |
| `semantics` | `12,290 ms` | `8,642 ms` |
| `loweringSsa` | `10,918 ms` | `6,976 ms` |
| `codegen` | `3,792 ms` | `3,506 ms` |

Hot allocation sources from the exact profiles:

| Hot source | Owner file | Main routines |
| --- | --- | --- |
| `LinkedHashMap` bucket tables (top allocator in both targets, about 1.4 M allocations) | [linkedhashmap.fpas](../../../src/fpas/std/collections/linkedhashmap.fpas) | `array.createfilled` from `Syntax.Pool.Selectors`, `HashInt64` |
| `Nodes.Node` | [nodes.fpas](../../../src/fpas/compiler/compiler/syntax/nodes.fpas) | `Sites.Walk`, `Rules.Walk`, `Expressions.Visit`, `Links.BuildNode` |
| `Types.TypeInfo` and `Types.Key` strings | [types.fpas](../../../src/fpas/compiler/compiler/semantic/types.fpas) | `Generics.Substitute`, `Types.Key`, `Format.Integers.Unsigned64`, `Utf8.DecodeSlice` |
| `Ssa.Instruction` | [model.fpas](../../../src/fpas/compiler/compiler/ssa/model.fpas) | `Ssa.Build.Construct`, `Ownership.Planner.Instruction`, `SsaLowerOps.Operation`, `Machine.Select.Instruction` |
| Dead-code and ownership work arrays | [deadcodeelimination.fpas](../../../src/fpas/compiler/compiler/ssa/passes/deadcodeelimination.fpas) | `array.createfilled` per block and per routine |
| `Model.Expression` | [model.fpas](../../../src/fpas/compiler/compiler/semantic/model.fpas) | `Expressions.Visit`, `Expressions.Dispatch`, `Model.SetExpression` |

Completed follow-ups:

- Fixed the exact-mode profiler timeout with a `CanInsert` guard in [stacks.fpas](../../../src/fpas/runtime/native/runtime/profile/stacks.fpas) and [metrics.fpas](../../../src/fpas/runtime/native/runtime/profile/metrics.fpas).
- Added type interning flags and a non-generic early exit to `Generics.Substitute` in [generics.fpas](../../../src/fpas/compiler/compiler/semantic/types/generics.fpas). `gui-gallery` allocations fell 5.9 percent.

## Step B1: Flat tables for hot records

Status: **planned** (after Steps A4 and A6).

For each hot record type:

1. Store the scalar fields in parallel arrays (structure of arrays) inside the owning table type.
2. Store string fields as indices into a string table.
3. Add field accessor routines, for example `Pool.Tag(Tree, Id)` and `Pool.FirstChild(Tree, Id)`.
4. Convert hot loops to the accessors. Keep the record type for code that builds or reports single items.

Start with the `LinkedHashMap` bucket tables and the dead-code work arrays, because they need no change to the callers.
Then convert the syntax pool, SSA instructions, and semantic expression pages.
Change one table per step and measure C0 after each step.

Done when: managed allocations and ARC time in the B0 profile fall by at least 30 percent.

## Step B2: Wider caller storage

1. Measure how many returned records in hot routines exceed the caller storage limits.
2. Test larger field limits and immutable string fields in the [return analysis](../../../src/fpas/compiler/compiler/backend/x64/frames/returns.fpas).
3. Keep the change only if C0 and the native test suites improve or stay equal.

This step changes code generation only. It does not change FPAS syntax or semantics.

## Step B3: Language-level value records or arenas

If C0 stays above `16 s` after B1 and B2, write a separate proposal for value records or arena allocation.
This change affects FPAS semantics and needs explicit approval from the project author before implementation.

## Expected result

B1 and B2 can make all compiler phases faster without a language change.
C0 under `8.0 s` probably needs a compiler 3 to 4 times faster than it is. This probably needs Step B3.
