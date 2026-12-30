# Language and compiler gaps

This page records language and compiler constraints that affect the [standard library](std-gap.md).
The [handbook](../pascal/README.md) describes current behavior.

## Owned-resource error mapping

FPAS rejects destructuring an owned payload in `case` (`FP3065`).
It also rejects binding or returning an owned resource through `const` or `using const` (`FP3066`).
A routine therefore cannot map `result of (OwnedResource, E1)` to `result of (OwnedResource, E2)` without losing the `Ok` handle.

In [sink.fpas](../../src/fpas/std/diagnostics/log/sink.fpas), `OpenFile` probes writable access before opening the `FileSession` handle.
This leaves a small TOCTOU window if the path changes between both opens.
Similarly, `ensures` contracts cannot inspect an owned `result` payload with `.Unwrap()` (`FP3064` in [trace.fpas](../../src/fpas/std/diagnostics/trace.fpas) `Start`).

Open work:

- Add resource-preserving error conversion (for example, `MapError` or checked ownership transfer across `case` arms).
- Allow non-consuming contract inspection of owned `result` payloads.

## Reserved `Ok` and `Error` keywords in enum variants

`Ok` and `Error` are reserved keywords in [grammar.ebnf](../specs/grammar.ebnf).
The parser rejects qualified enum variants that use those names (`FP3000`).

- [format.fpas](../../src/fpas/std/diagnostics/log/format.fpas) uses `Severity.Err` and formats it as `error` or `ERROR`.
- [trace.fpas](../../src/fpas/std/diagnostics/trace.fpas) uses `Outcome.Succeeded` and formats it as `ok`.

Open decision:

- Decide whether qualified member and enum-variant positions should accept `Ok` and `Error`, or keep distinct spellings as language policy.

## Managed allocations on scalar `result` returns

Returning a `result` with a payload-bearing error type currently allocates one managed `Ok` wrapper per call on the success path.
The Release benchmarks show the cost for two workloads.

- `binary-reader` performs `4,194,878` managed allocations for `4,194,304` `ReadU32` reads ([binary.fpas](../../src/fpas/std/bytes/binary.fpas)).
- `diagnostics-log-disabled` performs `65,904` managed allocations for `65,536` filtered `EmitLazy` calls ([log.fpas](../../src/fpas/std/diagnostics/log.fpas)).

Open work:

- Unbox non-escaping scalar `result` returns in registers or caller stack slots, keeping the error payload cold.

## Uniqueness loss on nested `var` record fields

Reading a nested buffer field by value before passing the same field by `var` drops uniqueness and triggers copy-on-write cloning on every append.
In [writer.fpas](../../src/fpas/std/encoding/toml/writer.fpas), reading `ByteBuf.Length(State.Output)` before `ByteBuf.AppendBytes(var State.Output, Raw)` turned `formats-toml-write` into an O(n²) loop (`2,232.41 MiB` managed, `2,127.98 MiB` native, `53,828` native allocations for 200 services).
Moving `Output` out of `WriterState` and tracking `OutputBytes` separately dropped full allocations to `89.34 MiB` managed, `0.86 MiB` native, and `31` native allocations.
The same pattern hit [decode.fpas](../../src/fpas/std/compress/zstd/decode.fpas) (`PushHistoryByte` allocated `144.9 MiB` across `27,924` clones on the quick Zstd fixture).
Hoisting `HistData` out of `State` during block decoding reduced `archives-zstd-decode` from `150.32 MiB` to `3.16 MiB` managed (`47.6×` less).

Open work:

- Preserve uniqueness across non-escaping read-only calls on a nested `var` field, or report an optimization diagnostic when a `var` buffer loses exclusivity in a loop.

## Finite-only floating-point types

FPAS `float32`, `float64`, `float128`, and `decimal` trap on non-finite values (`FP5101`).
Formats that define `inf`, `-inf`, or `nan` tokens must model them with a tagged enum such as `TomlFloat` in [toml.fpas](../../src/fpas/std/encoding/toml.fpas).
This keeps arithmetic finite by default, but callers must match explicitly on `Finite`, `PosInf`, `NegInf`, and `NaN`.

Open decision:

- Keep finite-only floats as the language default with library enums for interchange formats, or add a dedicated IEEE-754 non-finite wrapper type in `Std`.

## Declarative code generation

Run [the JSON codec generator](../pascal/std/text/json/codec.md) explicitly.
Evaluate a declarative code generation step in `.fpasproj` manifests once more generators exist.

## Local mutation in pure functions

`FP3077` rejects `var` parameters on pure functions.
Decide whether a pure helper could accept an exclusive borrow of a caller's local copy.
The [integer formatter](../../src/fpas/std/math/biginteger/magnitude.fpas) keeps the work buffer local to the pure function.

## Concurrency and system API constraints

Five constraints affect the concurrency and system units.

- **`escaping` callable placement**: FPAS rejects `escaping` inside `array of escaping function(...)` and on function return types.
  This constrains `Tasks.Race` ([tasks.fpas](../../src/fpas/std/execution/tasks.fpas)) and prevents a leader timeout overload for `SingleFlight.CallWithin` ([singleflight.fpas](../../src/fpas/std/execution/singleflight.fpas)).
- **Generic type aliases**: FPAS rejects parameterized type aliases (`FP3000`), such as `type RaceOutcome of (A, E) ... = Combinators.RaceOutcome of (A, E);`.
  `Std.Execution.Tasks` redeclares `RaceOutcome` publicly and maps from `Combinators.RaceWinner`.
- **Parameter shadowing of top-level routines**: FPAS rejects top-level parameter names that shadow same-unit top-level routine names (`FP3001`).
  `Shared.Region` ([shared.fpas](../../src/fpas/std/memory/shared.fpas)) exposes `Capacity` and `Name` as instance methods instead of top-level functions.
- **Generic `error` types**: FPAS does not support generic `error` declarations.
  `Std.Execution.SingleFlight` returns the generic `Outcome of (T, E)` enum instead of a generic `error` type.
- **Intrinsic `Std.Process.Environment` routine name collision**: `Std.Process` is a compiler intrinsic unit whose `Environment(Name)` routine occupies `fpas doc Std.Process.Environment`.
  The read-only snapshot unit uses the distinct name [`Std.Process.EnvironmentVariables`](../pascal/std/process/environmentvariables.md).

Open work:

- Allow `escaping` inside callable array element types and function return types.
- Support generic type aliases, or document redeclaration as the canonical pattern.
- Decide whether parameter names should be scoped separately from same-unit top-level routine names.
- Decide whether `error` types should support type parameters.
- Keep child unit names disjoint from intrinsic routine names inside `Std.Process`, or qualify doc lookup separately for units and routines.

## Property tests and simulation

These restrictions affect [property tests](../pascal/std/test/property.md) and [simulation](../pascal/std/test/simulation.md).

- **No mutable closure capture of `var` records (`FP3061`)**: Closures cannot mutate an enclosing `var` record directly, so `SimFiles` cannot be wrapped straight into a closure-based `FileOps` record without an atomic/reference cell (unlike `SimClock`'s `ClockCell`).
  Tests comparing `LiveFileOps` against `SimFiles` drive `SimFiles` directly via `var` calls ([testing.fpas](../../tests/native/testing/testing.fpas)).
- **Explicit error handling inside shrunk properties**: Because `Shrink.Reduce` tests deleting choices from the recorded stream, calling `.Unwrap()` on `Property.Next*` raises `FP5103` (`Error(Truncated(Index))`).
  Properties must handle `Error(_)` explicitly and return `Verdict.Reject(...)`.

Open work:

- Consider a safe mutable reference box or cell wrapper for stateful test-double adapters without requiring atomic primitives.
- Keep `Verdict.Reject(...)` documented as the contract for `Next*` errors inside shrunk properties.

## Interrupting blocking C calls

The [SQLite client](../pascal/std/db/sqlite.md) needs an independent thread to interrupt a blocking query.

- **Cooperative starvation during blocking C calls**: Inside `Tasks.Run`, a blocking C call such as `sqlite3_step` occupies its worker and can delay sibling `Timers.Sleep` tasks until the C call finishes.
  Interrupting a running SQLite query requires `Std.Execution.Threads.Run` so the interrupter runs on an independent OS thread.
  Because `FP3064` forbids capturing scoped `Connection` resources in closures, the query thread opens the connection and sends `InterruptHandle` over a mailbox ([sqlite.fpas](../../tests/native/db/sqlite.fpas)).

Open work:

- Consider a blocking-call annotation or automatic handoff helper for C calls that must run off cooperative task workers.

[Future work](README.md)
