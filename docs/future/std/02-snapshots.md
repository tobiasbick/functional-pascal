# Retained collection versions

Use [PersistentMap](../../pascal/std/collections/persistentmap.md) when a caller needs to branch from an earlier
version and the time for repeated edits matters. Its updates ran faster than edits to snapshots of
[TreeMap](../../pascal/std/collections/treemap.md) in this workload. TreeMap used less memory.
[PersistentSet](../../pascal/std/collections/persistentset.md) uses the same AVL tree with a boolean value for each key.
The measurements below apply to the map.

For indexed edits, keep [ArrayList](../../pascal/std/collections/arraylist.md).
Its pages already let versions share unchanged elements. A separate persistent vector would need a workload
that shows an advantage over this representation.

## Check branching histories

The [map tests](../../../tests/fpas/std/collections/persistentmap.fpas) compare mixed edits with TreeMap.
An additional Release check compared maps and sets with an array on both hosts, with and without ARC stress.
It checked all 25,728 saved versions in each run. To repeat the input, use
[Std.Test.Property](../../pascal/std/test/property.md) generator version 1 and live seeds 2,300 through 2,427.

1. Start each seed with an empty map, an empty set and 33 zero values at version zero.
2. For each edit `i` from 1 through 200, draw three integers in order. Use the inclusive ranges
   `0..i-1` for a parent, `-16..16` for a key and `0..3` for the operation.
3. Use the drawn parent every twentieth edit. Otherwise use the preceding version.
   Operation zero removes the key and clears the array slot at `key + 16`. Other operations store `i`
   at that key and slot and add the key to the set.
4. After the last edit, check every version against its array. Check both lengths, membership and every value.

## Input and timing

Run the [snapshot benchmark](../../pascal/program-structure/cli/benchmarks.md#retained-snapshots) with
`--only collections-snapshots --warmup 1 --iterations 5 --report json`.
The input revision was `06cb39437` with phase 2 applied. Both x86-64 hosts used Release builds.
The [workload](../../../benchmarks/std/collections/snapshots.fpas) starts with 4,095 keys in ascending order.
Edit `i` replaces the value for `(173 * i) mod 4095` with `4095 + i`, starting at zero.
After 1,024 edits it verifies the old and new values in adjacent versions. All four checksums were 4,717,056.

The table gives whole-process medians in milliseconds with median absolute deviations in parentheses.
Separate profile runs gave the same managed allocation counts and peak heap on both hosts.

| Case | Windows ms (MAD) | Linux on WSL2 ms (MAD) | Allocations | Allocated bytes | Peak heap bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| TreeMap | 69.91 (0.36) | 59.72 (0.05) | 61,858 | 6,669,086 | 4,194,310 |
| PersistentMap | 54.30 (0.44) | 42.69 (0.64) | 141,561 | 14,096,966 | 5,130,021 |
| Array | 27.00 (0.03) | 28.08 (2.04) | 1,339 | 33,698,798 | 33,698,318 |
| ArrayList | 15.34 (0.49) | 3.20 (0.13) | 4,540 | 915,462 | 915,366 |

The runner recorded one build per host, 921.10 ms on Windows and 1,047.49 ms on Linux.
Separately profiled uncached builds reached 137,297,920 and 149,065,728 resident bytes respectively.

## Cost after construction

Run each case with `--summary` to time edits, verification and release of the history after construction.
Each round uses one warm-up and five samples. Three rounds in forward, reverse and forward order gave these
ranges of median times in milliseconds.

| Case | Windows | Linux on WSL2 |
| --- | ---: | ---: |
| TreeMap | 7.75 to 8.45 | 8.61 to 9.72 |
| PersistentMap | 5.68 to 6.06 | 5.81 to 7.26 |
| Array | 11.18 to 11.63 | 2.08 to 2.97 |
| ArrayList | 0.95 to 1.03 | 1.17 to 1.81 |

Subtract the `--seed` profile from the ordinary profile to isolate replacement visits.
Both maps visited 11,257 nodes (60,397 recursive insert calls minus 49,140).
PersistentMap rebuilt one node per visit, about 11 per edit, and shared the other subtrees.
TreeMap wrote 1,024 node slots (21,428 calls to `ArrayList.Set` minus 20,404).
Its backing store also copies shared pages. A slot write and a heap allocation measure different work.

## Live memory

The `--held` run retains 1,025 versions. The `--dropped` run retains the initial and final versions.
Each sample uses a fresh process with `FPAS_NATIVE_ARC_STRESS=1` to settle deferred reference counts.
The numbers include the live runtime and profiler data. They are separate from the ordinary peak heap above.

| Case | Windows held bytes | Linux held bytes | Both hosts after release, bytes |
| --- | ---: | ---: | ---: |
| TreeMap | 2,541,224 | 2,541,712 | 1,634,156 |
| PersistentMap | 4,023,976 | 4,023,976 | 2,021,988 |
| Array | 33,697,076 | 33,697,076 | 93,576 |
| ArrayList | 910,712 | 911,200 | 118,220 |

[Phase 2](02-functional.md#23-composition-persistence-and-memoization) · [Verification](verification.md)
