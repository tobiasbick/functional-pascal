# Standard library gaps

The [standard library handbook](../pascal/std/README.md) defines the supported APIs and format profiles.
The [language and compiler gaps](language-gaps.md) cover the compiler changes that could help these units.

## Performance and maintenance

| Area | Open work | How to check it |
| --- | --- | --- |
| [Large integers](../pascal/std/math/biginteger.md) | Evaluate a faster algorithm for large products. The current implementation uses schoolbook multiplication. | Compare different operand sizes and scratch limits. Keep the existing overflow and budget checks. |
| [SQLite row streaming](../pascal/std/db/sqlite.md) | Reduce allocations for owned rows and typed getters. Evaluate a cursor that limits the lifetime of borrowed values. | Compare `sqlite-stream-read` allocations. Check retained rows, early return and cancellation. |
| Math units | The `src/fpas/std/math` directory exceeds the [directory size warning threshold](../pascal/program-structure/cli/lint.md). | Review the grouping of public units and private helpers against the [namespace policy](../specs/std-namespaces.md). |
| Namespace dependencies | Syntax and semantic lint report a group of nine namespaces that includes `Std.Bytes` and `Std.Math`, and a cycle between `Std.Graphics` and `Std.Ui`. | Review the uses of `WordBits.ReverseBytes` and `Window.Handle`. Run [semantic lint](../pascal/program-structure/cli/lint.md) on `src/fpas/std/core.fpasproj` after changing dependencies. |

Use the [benchmark runner](../pascal/program-structure/cli/benchmarks.md) to compare the same inputs and Release settings.
Compare elapsed time and allocation counts with the [phase 1 measurements](std/01-baselines.md).

## Deferred decisions

- [Property shrinking](../pascal/std/test/property.md#shrinking) can stop at a local minimum when two choices must change together.
  Evaluate paired changes within the shrink budget. Preserve the failure label, the original recording and deterministic replay.
- The [test runner](../pascal/program-structure/cli/testing.md) runs saved cases through `@Test.Theory` and `Property.ReplayCases`.
  Decide whether direct replay from a recording file would help users reproduce a failure.
- [JSON codecs](../pascal/std/text/json/codec.md) convert records. Automatic schema generation remains a separate decision.
  Keep [schema validation](../pascal/std/text/json/schema.md) independent of conversion.

## Verification scope

The [phase 1 SDK runs](std/01-resources.md#sdk-verification) passed on Windows x86-64 and Linux x86-64 under WSL2.
The [full workspace suite](../pascal/program-structure/build/sdk-driver.md#test-selection) includes
the [compiler publication test](../../tests/native/toolchain/publication.fpas).

[Future work](README.md)
