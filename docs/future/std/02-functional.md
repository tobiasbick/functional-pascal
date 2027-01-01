# Phase 2. Functional operations and collections

Use [phase 1](01-resources.md) for owned results. Start with copyable values so cursor work can proceed independently.
Keep [array algorithms](../../pascal/std/collections/arrays.md) eager and preserve [cursor snapshots](../../pascal/std/collections/iterators.md).

## 2.1. Complete lazy sequence operations

[Sequences](../../pascal/std/collections/sequences.md) provides seven lazy operations for filtering, flattening,
prefixes, batches, windows and running states. It also provides `Fold` and `Partition`.
[Iterators](../../pascal/std/collections/iterators.md) owns mapping and the cursor state model.

The [sequence tests](../../../tests/fpas/std/collections/sequences.fpas) cover callback counts, snapshot independence,
invalid sizes and comparison with eager arrays. The first three matches in the counted chain require 12 reads.
Taking zero items requires no reads or calls.

On revision `06cb39437` with step 2.1 applied, `fpas check fpas.workspace` and `fpas sdk test` passed on
Windows x86-64 and Linux x86-64 under WSL2. Each host ran 142 selected tests, including 11 sequence tests.
The [step 2.2 SDK runs](#sdk-verification) also cover these tests.

A Release probe used `Iterators.Indexed` to generate consecutive integers starting at zero.
It checked every element of each width-33 window and retained no previous windows.
Increasing input from 10,000 to 100,000 items increased peak managed heap from 4,220,876 to 4,220,996 bytes on both hosts.
The larger case also passed on `wasi-wasm32` with 99,968 windows.

## 2.2. Compose absence and expected errors

[Options](../../pascal/std/functional/options.md) and [Results](../../pascal/std/functional/results.md)
provide `Map`, `AndThen`, `OrElse`, `Zip`, `Collect` and `Traverse`.
`Results.MapError` changes the error family. These routines use the existing
[option and result rules](../../pascal/language/error-handling/option-result.md).

The [compiler tests](../../../tests/fpas/compiler/conformance/language/composition.fpas) compare clean and cached checks with builds.
They verify both error constraints, reject collection of owned values and transfer a fresh success once
through the [phase 1 rule](../../pascal/language/error-handling/resources.md#transfer-a-successful-result).

### Allocation comparison

Run the [Release benchmark runner](../../pascal/program-structure/cli/benchmarks.md) with
`--only functional --warmup 1 --iterations 5 --report json`.
The [workload](../../../benchmarks/std/functional/functional.fpas) doubles 16,384 integers and checks each output.
The error cases replace the third input with a negative value.
The loop uses an explicit `case`. The eager case builds an array of results before calling `Collect`.

The input revision was `06cb39437` with steps 2.1 and 2.2 applied.
Times include process startup and input generation. Each cell gives the median in milliseconds and the median absolute deviation.
A separate profile gave the same managed allocation counts and peak heap on both x86-64 hosts.

| Case | Windows ms (MAD) | Linux on WSL2 ms (MAD) | Allocations | Peak heap bytes |
| --- | ---: | ---: | ---: | ---: |
| Loop | 15.55 (0.03) | 4.99 (0.09) | 17,303 | 479,598 |
| Traverse | 20.54 (0.26) | 9.80 (0.14) | 17,310 | 1,922,046 |
| Eager | 22.99 (0.28) | 11.75 (0.12) | 33,695 | 3,494,990 |
| Loop, error | 12.98 (0.59) | 1.28 (0.10) | 307 | 158,802 |
| Traverse, error | 12.42 (0.14) | 1.28 (0.04) | 314 | 159,726 |
| Eager, error | 14.67 (0.32) | 3.29 (0.15) | 16,699 | 1,732,667 |

All three paths return checksum 268419072 on success and 1 on failure.
`Traverse` uses seven more allocations than the loop in both cases. The loop has the lowest peak heap on success.
The runner recorded one build per host, 544.15 ms on Windows and 633.15 ms on Linux.
Separately profiled builds reached 142,467,072 and 146,116,608 resident bytes respectively.

### SDK verification

With steps 2.1 and 2.2 applied, `fpas sdk test --all` checked the workspace and ran all SDK tests.

| Target | Passed | Failed |
| --- | ---: | ---: |
| Windows x86-64 | 4,307 | 0 |
| Linux x86-64 on WSL2 | 4,324 | 0 |

Each run included nine functional library tests, eight composition compiler cases and eleven sequence tests.
On each host a consumer outside the checkout read both units with `fpas doc` and ran both handbook examples.
The examples also ran as Release builds on `wasi-wasm32`.

## 2.3. Composition, persistence and memoization

[Functions.Compose](../../pascal/std/functional/functions.md) returns a unary function that calls each input
once in order. The intermediate type connects the two signatures. Both callbacks escape.
The [compiler cases](../../../tests/fpas/compiler/conformance/language/functioncomposition.fpas) cover clean and
cached checks and builds. Direct pure callbacks work across units. An ordinary returned function value carries
no [proof of purity](../pure-functions-gaps.md).

[PersistentMap](../../pascal/std/collections/persistentmap.md) shares unchanged AVL subtrees across
insertions, replacements and deletions. [PersistentSet](../../pascal/std/collections/persistentset.md) reuses the map.
For 1,024 replacements, the map copied 11,257 nodes. It reduced edit and verification time on both hosts
but used more live memory than `TreeMap`. Keep `ArrayList` for indexed snapshots.
See the [time, allocation and live memory measurements](02-snapshots.md).

[Memo.GetOrCompute](../../pascal/std/functional/memo.md) stores only successful results in a caller-owned
dictionary. The caller chooses the key, computation and invalidation policy. A failed computation can retry.
Bounded eviction and concurrent work remain in [phase 10](10-algorithms.md#102-caches-memoization-and-versions).
The portable implementation uses membership and indexing until [WebAssembly supports dictionary lookup](../wasm-gaps.md#dictionary-lookup).

## Phase 2 verification

On revision `06cb39437` with phase 2 applied, `fpas sdk test --all` checked the workspace and ran the full suite.

| Target | Passed | Failed |
| --- | ---: | ---: |
| Windows x86-64 | 4,320 | 0 |
| Linux x86-64 on WSL2 | 4,337 | 0 |

Both runs included all 13 new cases. Four check functions and memoization, four check the map and set,
and five check composition across units. The 11 sequence tests and 17 cases from step 2.2 also passed.
On each host a consumer outside the checkout looked up all four units with `fpas doc`
and ran all four handbook examples. All four examples also ran as Release builds on `wasi-wasm32`.

[Roadmap](README.md) · [Verification](verification.md)
