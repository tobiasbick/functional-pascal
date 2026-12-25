# Compiler memory model

This plan is Track B of [Build performance](README.md).
It reduces managed allocations and ARC work in the compiler.
These costs set the time of cold builds (C0) and of each compiler phase in warm builds.

## Starting point

- The last cold self-profile of `fpas.fpasproj` showed 32.3 M managed allocations, 741.8 K native allocations, and a 16.5 percent ARC share.
- A record that holds an owning field is a managed object. Each copy and each read from an array retains and releases it.
- [Caller storage](../../pascal/program-structure/compiler/native-layout.md#caller-storage) applies only to returned records with at most eight fields with value semantics.
- Hot compiler records exceed this limit. `Nodes.Node` in [nodes.fpas](../../../src/fpas/compiler/compiler/syntax/nodes.fpas) has 13 fields with two strings. `Ssa.Instruction` in [model.fpas](../../../src/fpas/compiler/compiler/ssa/model.fpas) has 10 fields with an `Inputs` array.
- Replacing the relocation records of unit objects with a flat `array of int64` removed about 200,000 managed records per warm build and made `Finish` 36 percent faster in `gui-gallery`.

## Step B0: Allocation profile

Status: **done** (Windows x86-64 baselines collected with `--sample`).

Exact-mode `fpas profile self` timed out (`FP0002`, 600 s on `src/fpas/compiler/fpas.fpasproj` and 45 s on `tools/edit-loop-bench/edit-loop-bench.fpasproj`).
The commands below use `--sample`, which records exact global allocation, native allocation, and ARC counters together with `phasesNs` and sampled per-routine timings (per-routine allocation counts are null in sample mode).

```sh
bin/fpas profile self --sample --format json --limit 50 --output .temp-data/memory/cold.json src/fpas/compiler/fpas.fpasproj
bin/fpas profile self --sample --format json --limit 50 --output .temp-data/memory/gui-cold.json apps/gui-gallery/gui-gallery.fpasproj
```

### Summary and phase totals

| Metric | `fpas.fpasproj` | `apps/gui-gallery` |
| --- | ---: | ---: |
| `wallMs` | `31,483.8 ms` | `21,388.0 ms` |
| `activeMs` | `27,017.0 ms` | `17,348.6 ms` |
| `arcMs` (share of `activeMs`) | **`4,878.1 ms` (`18.1%`)** | **`4,421.6 ms` (`25.5%`)** |
| `arcSettleNs` | `788.3 ms` | `1,009.0 ms` |
| `calls` | `71,816,266` | `58,624,714` |
| `allocations` | `33,250,216` | `30,642,488` |
| `allocatedBytes` | `4,446,715,413` (`4.45 GB`) | `3,928,200,141` (`3.93 GB`) |
| `nativeAllocations` (`nativeAllocatedBytes`) | `800,698` (`617.2 MB`) | `660,115` (`575.6 MB`) |
| `peakHeapBytes` | `564.4 MB` | `365.7 MB` |
| `peakResidentBytes` | `634.3 MB` | `422.5 MB` |
| `samples` | `123,018` | `101,051` |
| `parsing` | `2,454.6 ms` | `866.5 ms` |
| `semantics` | `12,289.9 ms` | `8,642.3 ms` |
| `loweringSsa` | `10,917.8 ms` | `6,976.4 ms` |
| `optimization` | `1,121.8 ms` | `822.7 ms` |
| `codegen` | `3,791.8 ms` | `3,505.6 ms` |
| `linking` | `35.7 ms` | `26.6 ms` |

### Top 20 sampled routines (`fpas.fpasproj`)

| # | Routine | Source | `selfMs` | `inclusiveMs` | Share | Samples |
| ---: | --- | --- | ---: | ---: | ---: | ---: |
| 1 | `Compiler.Semantic.Flow.Effects.Sites.Walk` | `src/fpas/compiler/compiler/semantic/flow/effects/sites.fpas:219` | `625.7` | `934.4` | `2.3%` | `681` |
| 2 | `Compiler.Semantic.Rules.Walk` | `src/fpas/compiler/compiler/semantic/rules.fpas:265` | `542.6` | `1,989.2` | `2.0%` | `1,704` |
| 3 | `array.createfilled` | `bin/std/collections/linkedhashmap.fpas:17` | `390.6` | `390.6` | `1.4%` | `1,208` |
| 4 | `Compiler.Ssa.Build.Construct` | `src/fpas/compiler/compiler/ssa/build.fpas:337` | `389.5` | `1,604.5` | `1.4%` | `1,771` |
| 5 | `Compiler.Semantic.Expressions.Visit` | `src/fpas/compiler/compiler/semantic/expressions.fpas:344` | `379.1` | `3,089.7` | `1.4%` | `1,548` |
| 6 | `Compiler.Semantic.Rules.CheckExpression` | `src/fpas/compiler/compiler/semantic/rules.fpas:159` | `344.2` | `842.2` | `1.3%` | `1,060` |
| 7 | `Compiler.Image.SsaLower.Emit` | `src/fpas/compiler/compiler/image/ssalower.fpas:95` | `342.6` | `1,299.2` | `1.3%` | `1,062` |
| 8 | `Compiler.Image.Routines.Archive.closure` | `src/fpas/compiler/compiler/image/routines/archive.fpas:84` | `338.7` | `367.8` | `1.3%` | `120` |
| 9 | `Compiler.Source.Scanner.Tokens.Read` | `src/fpas/compiler/compiler/source/scanner/tokens.fpas:122` | `318.2` | `511.8` | `1.2%` | `2,134` |
| 10 | `Compiler.Image.Routines.EmitAt` | `src/fpas/compiler/compiler/image/routines.fpas:338` | `308.2` | `1,939.6` | `1.1%` | `1,026` |
| 11 | `array.createfilled` | `src/fpas/compiler/compiler/ssa/passes/deadcodeelimination.fpas:139` | `287.9` | `287.9` | `1.1%` | `777` |
| 12 | `Std.Collections.ArrayList.Append<1412,>` | `bin/std/collections/arraylist.fpas:113` | `274.4` | `560.3` | `1.0%` | `852` |
| 13 | `Compiler.Ssa.Ownership.Planner.Instruction` | `src/fpas/compiler/compiler/ssa/ownership/planner.fpas:116` | `274.2` | `637.3` | `1.0%` | `1,998` |
| 14 | `Compiler.Image.SsaLowerOps.Operation` | `src/fpas/compiler/compiler/image/ssalowerops.fpas:139` | `265.3` | `362.4` | `1.0%` | `811` |
| 15 | `Compiler.Semantic.Expressions.Dispatch` | `src/fpas/compiler/compiler/semantic/expressions.fpas:240` | `264.7` | `2,999.9` | `1.0%` | `1,063` |
| 16 | `Std.Collections.LinkedHashMap.HashInt64` | `bin/std/collections/linkedhashmap.fpas:86` | `259.9` | `390.3` | `1.0%` | `1,003` |
| 17 | `Compiler.Lowering.Expressions.EmitPrimary` | `src/fpas/compiler/compiler/lowering/expressions.fpas:120` | `227.5` | `4,804.9` | `0.8%` | `737` |
| 18 | `Compiler.Semantic.Types.Generics.Substitute` | `src/fpas/compiler/compiler/semantic/types/generics.fpas:116` | `220.8` | `926.0` | `0.8%` | `505` |
| 19 | `Compiler.Ssa.Build.GetRow` | `src/fpas/compiler/compiler/ssa/build.fpas:192` | `195.5` | `295.6` | `0.7%` | `1,736` |
| 20 | `Compiler.Image.Routines.Emit` | `src/fpas/compiler/compiler/image/routines.fpas:382` | `181.1` | `1,973.6` | `0.7%` | `616` |

### Top 20 sampled routines (`apps/gui-gallery`)

| # | Routine | Source | `selfMs` | `inclusiveMs` | Share | Samples |
| ---: | --- | --- | ---: | ---: | ---: | ---: |
| 1 | `Compiler.Semantic.Types.Generics.Substitute` | `src/fpas/compiler/compiler/semantic/types/generics.fpas:116` | `752.0` | `3,183.0` | `4.3%` | `3,412` |
| 2 | `Std.Text.Format.Integers.Unsigned64` | `bin/std/text/format/integers.fpas:44` | `470.5` | `803.8` | `2.7%` | `2,288` |
| 3 | `Compiler.Semantic.Rules.Instances.Descend` | `src/fpas/compiler/compiler/semantic/rules/instances.fpas:293` | `461.6` | `3,394.7` | `2.7%` | `2,002` |
| 4 | `Compiler.Semantic.Types.Key` | `src/fpas/compiler/compiler/semantic/types.fpas:165` | `413.9` | `2,047.1` | `2.4%` | `2,084` |
| 5 | `Std.Text.Utf8.DecodeSlice` | `bin/std/text/utf8.fpas:117` | `360.5` | `360.5` | `2.1%` | `1,815` |
| 6 | `Compiler.Ssa.Ownership.Planner.Instruction` | `src/fpas/compiler/compiler/ssa/ownership/planner.fpas:116` | `296.7` | `677.9` | `1.7%` | `1,896` |
| 7 | `array.createfilled` | `bin/std/collections/linkedhashmap.fpas:17` | `257.1` | `257.1` | `1.5%` | `1,269` |
| 8 | `Std.Text.Format.Integers.Signed64` | `bin/std/text/format/integers.fpas:76` | `216.0` | `1,019.8` | `1.2%` | `1,109` |
| 9 | `Compiler.Ssa.Build.Construct` | `src/fpas/compiler/compiler/ssa/build.fpas:337` | `206.8` | `838.5` | `1.2%` | `1,412` |
| 10 | `Std.Collections.LinkedHashMap.HashInt64` | `bin/std/collections/linkedhashmap.fpas:86` | `203.5` | `306.3` | `1.2%` | `1,187` |
| 11 | `Std.Text.Format.Int64` | `bin/std/text/format.fpas:73` | `198.8` | `1,218.6` | `1.1%` | `1,050` |
| 12 | `Compiler.Source.Diagnostics.FormatDecimal` | `src/fpas/compiler/compiler/source/diagnostics.fpas:235` | `196.7` | `1,352.1` | `1.1%` | `1,013` |
| 13 | `array.createfilled` | `src/fpas/compiler/compiler/source/units/builtins.fpas:227` | `191.4` | `191.4` | `1.1%` | `994` |
| 14 | `array.createfilled` | `src/fpas/compiler/compiler/ssa/passes/deadcodeelimination.fpas:139` | `180.5` | `180.5` | `1.0%` | `658` |
| 15 | `Std.Collections.ArrayList.Append<1412,>` | `bin/std/collections/arraylist.fpas:113` | `170.8` | `351.1` | `1.0%` | `690` |
| 16 | `Compiler.Image.Routines.EmitAt` | `src/fpas/compiler/compiler/image/routines.fpas:338` | `165.3` | `960.3` | `1.0%` | `931` |
| 17 | `Compiler.Image.SsaLower.Emit` | `src/fpas/compiler/compiler/image/ssalower.fpas:95` | `165.0` | `675.9` | `1.0%` | `927` |
| 18 | `Std.Collections.ArrayList.Append<591,>` | `bin/std/collections/arraylist.fpas:113` | `159.1` | `159.5` | `0.9%` | `104` |
| 19 | `Compiler.Image.SsaLowerOps.Operation` | `src/fpas/compiler/compiler/image/ssalowerops.fpas:139` | `157.3` | `216.3` | `0.9%` | `734` |
| 20 | `Compiler.Backend.X64.Machine.Select.Instruction` | `src/fpas/compiler/compiler/backend/x64/machine/select.fpas:210` | `139.0` | `271.5` | `0.8%` | `925` |

### Hot record and allocation sources

| Hot source | Owner file | Implicated routines |
| --- | --- | --- |
| `Nodes.Node` (13 fields, 2 strings) | [nodes.fpas](../../../src/fpas/compiler/compiler/syntax/nodes.fpas) | `Sites.Walk`, `Rules.Walk`, `Expressions.Visit`, `EmitPrimary` |
| `Types.TypeInfo` (10 fields, arrays, string) and `Types.Key` string formatting | [types.fpas](../../../src/fpas/compiler/compiler/semantic/types.fpas) | `Generics.Substitute` (also appends `Children := Children + [Resolved]`), `Types.Key`, `FormatDecimal`, `Unsigned64` |
| `Ssa.Instruction` (10 fields, `Inputs` array) | [model.fpas](../../../src/fpas/compiler/compiler/ssa/model.fpas) | `Ssa.Build.Construct`, `Ssa.Build.GetRow`, `Ownership.Planner.Instruction`, `Machine.Select.Instruction`, `SsaLower.Emit` |
| `Tokens.Token` (5 fields, `Word` string, `Failure` option) | [tokens.fpas](../../../src/fpas/compiler/compiler/source/scanner/tokens.fpas) | `Tokens.Read` |
| `Model.Expression` and `Model.Symbol` lookups | [model.fpas](../../../src/fpas/compiler/compiler/semantic/model.fpas) | `Sites.Walk`, `Rules.CheckExpression`, `Expressions.Dispatch`, `Instances.Descend` |
| `LinkedHashMap` bucket tables | [linkedhashmap.fpas](../../../src/fpas/std/collections/linkedhashmap.fpas) | `array.createfilled` in `linkedhashmap.fpas`, `HashInt64` |

### Pre-B1 actions from Step B0

Status: **done on Windows x86-64** (Linux x86-64 verification pending).

1. **Exact-mode `fpas profile self` timeout (`FP0002`) fixed:**
   When `Stacks.RecordChain` in [stacks.fpas](../../../src/fpas/runtime/native/runtime/profile/stacks.fpas) reached its 65,536-row cap, or `Metrics.TrackNativeAlloc` in [metrics.fpas](../../../src/fpas/runtime/native/runtime/profile/metrics.fpas) reached 1,048,576 rows, both kept inserting past the 70 percent load factor until every probe scanned the entire table.
   A `CanInsert` guard stops new insertions once `Grow` fails while keeping existing-entry updates intact.
   Exact-mode `fpas profile self` now completes with zero dropped routines and lines: `edit-loop-bench` in `38 s`, `gui-gallery` in `~3m50s` (`gui-exact.json`), and `fpas.fpasproj` in `184.8 s` wall (`fpas-exact.json`).
2. **Step 3 type interning and `Generics.Substitute` pass applied:**
   - Added 2-bit `FlagPages` (`Generic` and `Open`) and integer-keyed `InstanceUnary` / `InstanceBinary` fast paths to [types.fpas](../../../src/fpas/compiler/compiler/semantic/types.fpas), making `Types.Generic` and `Types.Open` O(1) without record reads.
   - Added an O(1) non-generic early exit and lazy copy-on-change `Parts` update in `Generics.Substitute` ([generics.fpas](../../../src/fpas/compiler/compiler/semantic/types/generics.fpas)).
   - Sampled before/after comparison:
     - `gui-gallery`: `allocations` dropped `-5.9%` (`30,642,488 -> 28,833,172`) and `allocatedBytes` dropped `-3.0%` (`3.93 GB -> 3.81 GB`). That run experienced transient host load across every phase (`wallMs 21.4 s -> 37.4 s`, `loweringSsa +72.7%`).
     - `fpas.fpasproj`: `activeMs` dropped `-4.6%` (`27,017.0 ms -> 25,763.7 ms`) and `loweringSsa` dropped `-27.3%` (`10,917.8 ms -> 7,932.8 ms`); `wallMs` stayed near baseline (`31,483.8 ms -> 31,941.3 ms`).

### Exact top 15 allocators (`gui-exact.json`, `28.83 M` allocs, `0` dropped routines/lines)

| # | Routine | Source | `allocations` | `allocatedBytes` | `selfMs` | Top caller |
| ---: | --- | --- | ---: | ---: | ---: | --- |
| 1 | `array.createfilled` | `linkedhashmap.fpas:17` | `1,505,804` | `214.0 MB` | `2,692.6` | `Compiler.Syntax.Pool.Selectors` |
| 2 | `Compiler.Semantic.Types.Generics.Substitute` | `generics.fpas:116` | `1,411,871` | `167.9 MB` | `4,690.4` | `Compiler.Semantic.Rules.Instances.Descend` |
| 3 | `Std.Text.Utf8.DecodeSlice` | `utf8.fpas:117` | `1,357,719` | `120.5 MB` | `2,914.7` | `Std.Text.Format.Integers.Unsigned64` |
| 4 | `array.createfilled` | `builtins.fpas:227` | `1,332,438` | `153.6 MB` | `1,845.1` | `Std.Collections.ArrayList.Append<17,>` |
| 5 | `Std.Text.Format.Integers.Unsigned64` | `integers.fpas:44` | `1,143,186` | `106.7 MB` | `2,430.4` | `Std.Text.Format.Integers.Signed64` |
| 6 | `array.createfilled` | `deadcodeelimination.fpas:139` | `798,730` | `98.3 MB` | `994.3` | `Std.Collections.ArrayList.Append<1457,>` |
| 7 | `Std.Text.Builder.Finish` | `builder.fpas:36` | `778,784` | `76.0 MB` | `1,291.2` | `Compiler.Semantic.Types.Key` |
| 8 | `Compiler.Semantic.Types.Key` | `types.fpas:169` | `733,770` | `63.3 MB` | `2,878.1` | `Compiler.Semantic.Types.Intern` |
| 9 | `Compiler.Image.SsaLowerOps.Operation` | `ssalowerops.fpas:139` | `581,355` | `71.9 MB` | `1,814.0` | `Compiler.Image.SsaLower.Emit` |
| 10 | `array.createfilled` | `deadcodeelimination.fpas:306` | `542,829` | `97.2 MB` | `1,103.3` | `Std.Collections.ArrayList.Append<10,>` |
| 11 | `array.createfilled` | `planner.fpas:290` | `373,244` | `39.0 MB` | `525.8` | `Compiler.Ssa.Ownership.Planner.Blocks` |
| 12 | `Compiler.Backend.X64.Machine.Select.Instruction` | `select.fpas:210` | `356,065` | `62.7 MB` | `1,869.6` | `Compiler.Backend.X64.Machine.Select.Block` |
| 13 | `Compiler.Semantic.Expressions.Visit` | `expressions.fpas:344` | `350,220` | `39.2 MB` | `1,170.8` | `Compiler.Semantic.Expressions.Visitor.Visit` |
| 14 | `array.createfilled` | `planner.fpas:349` | `349,481` | `31.9 MB` | `403.8` | `Compiler.Ssa.Ownership.Planner.Instruction` |
| 15 | `Compiler.Ssa.Build.closure` | `build.fpas:485` | `333,755` | `50.7 MB` | `2,368.6` | `Compiler.Ssa.Build.Construct` |

### Exact top 15 allocators (`fpas-exact.json`, `34.21 M` allocs, `0` dropped routines/lines)

| # | Routine | Source | `allocations` | `allocatedBytes` | `selfMs` | Top caller |
| ---: | --- | --- | ---: | ---: | ---: | --- |
| 1 | `array.createfilled` | `linkedhashmap.fpas:17` | `1,381,218` | `188.4 MB` | `1,880.9` | `Compiler.Syntax.Pool.Selectors` |
| 2 | `Compiler.Semantic.Expressions.Visit` | `expressions.fpas:344` | `1,219,101` | `136.5 MB` | `2,424.7` | `Compiler.Semantic.Expressions.Visitor.Visit` |
| 3 | `array.createfilled` | `deadcodeelimination.fpas:139` | `977,018` | `118.0 MB` | `2,075.8` | `Std.Collections.ArrayList.Append<1457,>` |
| 4 | `Compiler.Semantic.Expressions.Dispatch` | `expressions.fpas:240` | `833,765` | `95.0 MB` | `1,664.1` | `Compiler.Semantic.Expressions.Visit` |
| 5 | `Compiler.Syntax.Links.BuildNode` | `links.fpas:319` | `801,510` | `117.8 MB` | `543.7` | `Compiler.Syntax.Links.Freeze` |
| 6 | `Compiler.Image.SsaLowerOps.Operation` | `ssalowerops.fpas:139` | `640,376` | `79.8 MB` | `1,292.3` | `Compiler.Image.SsaLower.Emit` |
| 7 | `array.createfilled` | `deadcodeelimination.fpas:306` | `595,445` | `105.5 MB` | `655.5` | `Std.Collections.ArrayList.Append<10,>` |
| 8 | `Compiler.Semantic.Model.SetExpression` | `model.fpas:491` | `516,485` | `126.3 MB` | `1,055.6` | `Compiler.Semantic.Expressions.Visit` |
| 9 | `Compiler.Semantic.Expressions.Calls.ReadArguments` | `calls.fpas:33` | `498,481` | `59.9 MB` | `734.3` | `Compiler.Semantic.Expressions.Calls.ReadCall` |
| 10 | `Compiler.Source.Scanner.Tokens.Read` | `tokens.fpas:122` | `496,904` | `43.0 MB` | `1,692.2` | `Compiler.Syntax.Cursor.Advance` |
| 11 | `array.createfilled` | `planner.fpas:290` | `485,182` | `49.7 MB` | `684.0` | `Compiler.Ssa.Ownership.Planner.Blocks` |
| 12 | `Compiler.Syntax.Expressions.Postfix` | `expressions.fpas:335` | `439,452` | `49.2 MB` | `677.2` | `Compiler.Syntax.Expressions.Prefix` |
| 13 | `Std.Text.Utf8.DecodeSlice` | `utf8.fpas:117` | `418,303` | `37.8 MB` | `379.1` | `Std.Text.Format.Integers.Unsigned64` |
| 14 | `Compiler.Backend.X64.Machine.Select.Instruction` | `select.fpas:210` | `409,405` | `72.1 MB` | `2,270.2` | `Compiler.Backend.X64.Machine.Select.Block` |
| 15 | `Compiler.Semantic.Scopes.Reference` | `scopes.fpas:420` | `405,024` | `47.0 MB` | `707.9` | `Compiler.Semantic.Expressions.Members.Name` |

## Step B1: Flat tables for hot records

For each record type that B0 shows as hot:

1. Store the scalar fields in parallel arrays (structure of arrays) inside the owning table type.
2. Store string fields as indices into a string table.
3. Add field accessor routines, for example `Pool.Tag(Tree, Id)` and `Pool.FirstChild(Tree, Id)`.
4. Convert hot loops to the accessors. Keep the record type for code that builds or reports single items.

Candidates: the syntax pool, SSA blocks and instructions, and semantic expression pages.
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
