# Std.Diagnostics.Trace

Track execution spans with copyable trace contexts, monotonic elapsed durations, and explicit ownership.
Pass trace context explicitly to child calls and [tasks](../execution/tasks.md).
Format identifiers as hexadecimal text only at the output boundary.

## Identifiers

`TraceId` holds a nonzero 16-byte trace identifier in big-endian network order.
`SpanId` holds a nonzero 8-byte span identifier in big-endian network order.
Both types keep their integer fields private.

| Routine | Purpose |
| --- | --- |
| `IsValidTraceId(Id)` / `IsValidSpanId(Id)` | Return true when `Id` is nonzero. |
| `TraceIdFromBytes(Data)` / `SpanIdFromBytes(Data)` | Decode 16 or 8 big-endian bytes; reject wrong lengths and all-zero values with `TraceError.InvalidId`. |
| `TraceIdToBytes(Id)` / `SpanIdToBytes(Id)` | Encode `Id` as 16 or 8 big-endian bytes via `Std.Bytes.Binary`. |
| `FormatTraceId(Id)` / `FormatSpanId(Id)` | Format `Id` as 32 or 16 lowercase hexadecimal characters via `Std.Encoding.Hex`. |
| `ParseTraceId(Text)` / `ParseSpanId(Text)` | Parse exactly 32 or 16 case-insensitive hexadecimal characters; reject all-zero values. |

`ToTraceRef(Ctx)` converts raw `uint64` identifier fields into a `Log.TraceRef` without formatting text.

## Context and outcomes

`Context` is a copyable record with:

- `Trace`: the `TraceId` shared by a root span and all descendants.
- `Span`: the `SpanId` for the current span.
- `ParentSpan`: `option of [SpanId]` (`None` for a root span, `Some(Parent.Span)` for a child).

`Outcome` records how a span ended:

- `Outcome.Succeeded`: normal completion (named `Succeeded` because `Ok` is a reserved keyword).
- `Outcome.Failed(Reason)`: expected failure with reason text.
- `Outcome.Cancelled`: stopped due to cancellation.
- `Outcome.Unfinished`: the owning scope exited without an explicit `Finish` call.

`SpanEventKind` marks each `SpanRecord` as `Started` or `Ended`.
`SpanRecord` stores `Kind`, `Name`, `Ctx`, `StartUtc`, optional `DurationNs`, and optional `Status`.

## Recorders

`Recorder` is a copyable handle for span start and end records.

- `OpenMemoryRecorder(Capacity)` creates a bounded, serialized in-memory recorder backed by a capacity-1 `Std.Execution.Mailboxes.Mailbox`.
  It rejects `Capacity <= 0` with `TraceError.InvalidConfig`.
- `Records(Rec)` returns a snapshot of recorded `SpanRecord` values for a memory recorder, or an empty array for a log recorder.
- `CloseRecorder(Rec)` marks a memory recorder closed so future emits return `TraceError.RecorderClosed`.
  Log recorders do not own their underlying `Log.Destination`, so `CloseRecorder` leaves them open.
- `LogRecorder(Output, Category)` emits `span.start` and `span.end` events through [`Std.Diagnostics.Log`](log.md).

### Log output mapping

`LogRecorder` attaches `ToTraceRef(Record.Ctx)` via `Log.WithTraceRef` so `traceId` and `spanId` are formatted only when the log destination encodes the event.
It uses `Record.StartUtc` as the event timestamp so deterministic tracer clocks produce deterministic output.

| Span event | Severity | Message | Fields |
| --- | --- | --- | --- |
| `Started` | `Log.Severity.Info` | `span.start` | `span.name`, optional `span.parent` |
| `Ended` (`Succeeded`, `Cancelled`) | `Log.Severity.Info` | `span.end` | `span.name`, optional `span.parent`, `span.durationNs`, `span.status` |
| `Ended` (`Unfinished`) | `Log.Severity.Warn` | `span.end` | Same fields with `span.status = "unfinished"` |
| `Ended` (`Failed(Reason)`) | `Log.Severity.Err` | `span.end` | Same fields with `span.status = "failed"` and `span.reason` |

Use `AttachToLogger(Ctx, Output)` or `LoggerFor(Span, Output)` to attach the same raw `Log.TraceRef` to application log events.

## Tracer and span lifecycle

- `NewTracer(Output)` uses `Time.Now`, `Time.MonotonicNanoseconds`, and `Random.RandomBytes`.
- `NewTracerWith(Output, WallClock, MonoClock, SupplyRandom)` accepts explicit clock and random callbacks for deterministic tests.
- `Start(T, Name, Parent)` rejects empty names with `InvalidConfig`.
  It retains `Parent.Trace` and sets `ParentSpan` for child spans, or generates a fresh nonzero `TraceId` for root spans.
  It retries random byte generation up to four times when the supplier returns all zeros, returning `TraceError.InvalidId` if all attempts are zero.
  It reads the wall clock and monotonic clock, emits `Started`, and returns an owned `ActiveSpan` only after every fallible step succeeds.
  The postcondition checks that the returned span retains `Name` without taking ownership of the span.

Bind `ActiveSpan` with `using const` so one scope owns it:

- `ContextOf(Span)` returns the copyable `Context` to pass to child spans and tasks.
- `Finish(Span, Status)` claims the span atomically, reads the monotonic clock, computes `DurationNs`, emits `Ended`, and returns `Result` so callers observe `AlreadyFinished`, `ClockUnavailable`, `RecorderFull`, `RecorderClosed`, or `OutputFailed`.
- On scope exit without an explicit `Finish`, `ActiveSpan.Release` claims the span atomically, reads the monotonic clock (defaulting to `0` on clock error), and emits `Outcome.Unfinished`.
  Scope-exit cleanup never panics on output failure.

Wall-clock jumps do not affect `DurationNs` because elapsed time comes solely from `MonoClock`.

## Scope limits

Network exporters and remote sampling are outside this unit.

## Source and tests

- [Public unit](../../../../src/fpas/std/diagnostics/trace.fpas)
- [Identifier and generation helper](../../../../src/fpas/std/diagnostics/trace/id.fpas)
- [Unit tests](../../../../tests/fpas/std/diagnostics/trace.fpas)
