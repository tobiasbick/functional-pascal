# Standard library gaps

The [standard library handbook](../pascal/std/README.md) defines the supported APIs and format profiles.
The [language and compiler gaps](language-gaps.md) cover the compiler changes that could help these units.

## Resource ownership and recovery

- [File logging](../pascal/std/diagnostics/log.md) checks write access before it opens the session handle.
  The path can change between the two opens.
  With [owned error conversion](language-gaps.md#owned-resource-error-mapping), open the file once and transfer the handle to the session.
- [Shared memory](../pascal/std/memory/shared.md#memory-ordering-and-turn-ownership) leaves a turn occupied if a reader or writer exits during a transfer.
  The surviving peer times out. Decide how to recover without publishing partial data or taking a turn from a slow peer.
  Test both exits with separate processes.

## Performance and maintenance

| Area | Open work | How to check it |
| --- | --- | --- |
| [Binary reads](../pascal/std/bytes/binary.md) and [logging](../pascal/std/diagnostics/log.md) | Avoid the managed wrapper for each successful [scalar result](language-gaps.md#managed-allocations-on-scalar-result-returns). | Compare allocation counts for `binary-reader` and `diagnostics-log-disabled`. |
| [Large integers](../pascal/std/math/biginteger.md) | Evaluate a faster algorithm for large products. The current implementation uses schoolbook multiplication. | Compare different operand sizes and scratch limits. Keep the existing overflow and budget checks. |
| [Mapped files](../pascal/std/io/fs/mapping.md) | Replace the per-byte callback with a checked bulk copy when the runtime supports it. | Compare `map-read-4m` with `pos-read-4m` on Windows and Linux. Check short and out-of-range reads. |
| [SQLite row streaming](../pascal/std/db/sqlite.md) | Reduce allocations for owned rows and typed getters. Evaluate a cursor that limits the lifetime of borrowed values. | Compare `sqlite-stream-read` allocations. Check retained rows, early return and cancellation. |
| Math units | The `src/fpas/std/math` directory exceeds the [directory size warning threshold](../pascal/program-structure/cli/lint.md). | Review the grouping of public units and private helpers against the [namespace policy](../specs/std-namespaces.md). |

Use the [benchmark runner](../pascal/program-structure/cli/benchmarks.md) to compare the same inputs and Release settings.
Record elapsed time and allocation counts separately.

## Deferred decisions

- [Property shrinking](../pascal/std/test/property.md#shrinking) can stop at a local minimum when two choices must change together.
  Evaluate paired changes within the shrink budget. Preserve the failure label, the original recording and deterministic replay.
- The [test runner](../pascal/program-structure/cli/testing.md) runs saved cases through `@Test.Theory` and `Property.ReplayCases`.
  Decide whether direct replay from a recording file would help users reproduce a failure.
- [JSON codecs](../pascal/std/text/json/codec.md) convert records. Automatic schema generation remains a separate decision.
  Keep [schema validation](../pascal/std/text/json/schema.md) independent of conversion.

## Verification scope

The focused checks passed on Windows x86-64 and Linux x86-64 under WSL2, with 175 tests on each target.
These checks include the [compiler publication test](../../tests/native/toolchain/publication.fpas).
The [full workspace suite](../pascal/program-structure/build/sdk-driver.md#test-selection) remains unverified on both targets.

[Future work](README.md)
