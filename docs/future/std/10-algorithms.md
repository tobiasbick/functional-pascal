# Phase 10. Algorithms, caches and testing

Use [phase 2](02-functional.md) collection contracts and [phase 9](09-system.md) measurements.
Keep general algorithms independent of application coordinates, user interfaces and wall-clock time.

## 10.1. Graphs and ranges

1. Define a directed or undirected graph with stable vertex identifiers, optional edge weights and deterministic neighbor order.
   Specify duplicate edges, self-loops, removal and invalid identifiers. Start with an adjacency list.
2. Add breadth-first and depth-first traversal over a snapshot. Allow early stop.
   Return predecessor information so a caller can reconstruct a path without copying paths at each step.
3. Add shortest paths for unweighted graphs and nonnegative weighted graphs.
   Reuse the [priority queue](../../pascal/std/collections/priorityqueue.md). Reject negative weights and report distance overflow.
4. Add topological ordering with a cycle witness and a disjoint-set structure with union and membership queries.
   Compare connected components with a traversal reference after each insertion.
5. Define half-open intervals, empty intervals, merging of touching ranges and overlap queries.
   Compare a sorted array with an indexed structure under measured update and lookup ratios.
   Keep grid-specific rules in [game navigation](../../pascal/std/game/navigation.md).

## 10.2. Caches, memoization and versions

- Implement a bounded least-recently-used cache with optional expiry and entry weights.
  Use an injected monotonic clock. Define whether reads refresh recency and whether replacement resets expiry.
- Reject entries heavier than the budget before evicting valid entries. Check weight arithmetic.
  Remove expired entries on access and bound maintenance per operation. Avoid an idle polling thread.
- Layer [memoization](02-functional.md) on the cache. Use [SingleFlight](../../pascal/std/execution/singleflight.md) for overlapping work with the same supported key.
  Keep failures and cancelled work out of the cache. Test eviction during computation and explicit invalidation.
- Define `Std.SemVer` parsing, canonical output and precedence before version ranges.
  Test leading zeros, numeric prerelease identifiers, build metadata, empty intersections and prerelease inclusion.
  Keep dependency resolution and package installation outside the unit.

## 10.3. Improve large arithmetic

Start with [BigInteger](../../pascal/std/math/biginteger.md) multiplication.
Compare the existing algorithm with a divide-and-conquer candidate across balanced and unequal operand sizes.
Measure scratch memory, allocation count and elapsed time. Include zero, signs, carry chains and budget boundaries.
Retain a faster path only for repeatable gains and test both sides of any size threshold.
Review the math directory warning from [phase 1](01-resources.md). Group private helpers by algorithm without introducing duplicate public names.

## 10.4. Extend property testing and fuzzing

1. Add paired choice reductions to [property shrinking](../../pascal/std/test/property.md) after individual reductions stop.
   Bound pair selection by the remaining shrink budget. Preserve the failure label, seed, original recording and deterministic order.
2. Compare direct file replay with the existing theory and `ReplayCases` workflow.
   Specify generator identity checks, file limits, fresh-process confirmation and diagnostics for incompatible recordings.
3. Build `Std.Test.Fuzz` around seeded byte and structured inputs, a bounded corpus and reproducible mutations.
   Let the runner isolate crashes and timeouts in child processes. Save the minimal input and reproduction settings.
4. Start with library-owned codecs, configuration parsing and graph transformations.
   Reuse [simulation](../../pascal/std/test/simulation.md) for clocks and schedules. Promote confirmed failures to permanent regressions.

## Acceptance

- Exhaust small graphs and compare reachability, path cost, cycles and components with simple reference algorithms.
  Compare interval results with a linear scan.
- Compare cache behavior with a deterministic model after each operation. Verify item and weight bounds during concurrent requests.
- Reproduce a case that needs two choices to change together. Replay both the original and smaller failure in fresh processes.
- Run a fixed corpus on both native hosts. Record elapsed time, case counts, reproducible failures and the arithmetic decision.

[Roadmap](README.md) · [Verification](verification.md)
