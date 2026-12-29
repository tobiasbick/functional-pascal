# Language and compiler gaps

This page records language and compiler gaps found while implementing the [standard library plan](std/README.md).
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
Phase 1 and Phase 2 release benchmarks measured this cost directly:

- `binary-reader` performs `4,194,878` managed allocations for `4,194,304` `ReadU32` reads ([binary.fpas](../../src/fpas/std/bytes/binary.fpas)).
- `diagnostics-log-disabled` performs `65,904` managed allocations for `65,536` filtered `EmitLazy` calls ([log.fpas](../../src/fpas/std/diagnostics/log.fpas)).

Open work:

- Unbox non-escaping scalar `result` returns in registers or caller stack slots, keeping the error payload cold.

[Future work](README.md)
