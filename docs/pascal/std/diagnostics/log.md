# Std.Diagnostics.Log

Write structured log events as single-line text or [JSON Lines](../text/json/lines.md).
The logger filters by severity before it reads the clock or builds lazy fields.
Each destination encodes one complete event before it writes under a single lock.

## Event model

An `Event` holds a UTC `Time.Instant`, a `Severity`, a `Category`, a `Message`,
an optional `TraceRef`, and ordered `Field` entries.
The `Severity` levels are `Trace`, `Debug`, `Info`, `Warn`, `Err` (emitted as `ERROR`/`error` because `Error` is a reserved keyword), and `Fatal`.

Use the field constructors to attach structured values:

- `TextField(Name, Value)` stores a UTF-8 string.
- `BoolField(Name, Value)` stores a Boolean value.
- `SignedField(Name, Value)` stores an `int64`.
- `UnsignedField(Name, Value)` stores a `uint64`.
- `RealField(Name, Value)` stores a finite `float64`.
- `Sensitive(Item)` marks a field for redaction.

Encoding replaces each sensitive field with `[REDACTED]` before it formats the underlying value.
Duplicate field names fail with `LogError.DuplicateField`.
Non-finite floating-point values fail with `LogError.EncodingFailed` unless marked sensitive.

## Output formats

`EncodeEvent(Item, Style, MaxEventBytes)` returns a complete UTF-8 payload ending with LF.
If the payload exceeds `MaxEventBytes`, it returns `LogError.EventTooLarge` without writing bytes.
`MaxEventBytes` must stay between `1` and `65536`.

### Text format

Text output emits one escaped line per event:

```text
2026-01-02T03:04:05Z WARN app.auth "line1\ntab\tquote\"slash\\" trace=0123456789abcdeffedcba9876543210 span=0011223344556677 | message="user-message" token=[REDACTED]
```

Control characters, quotes, and backslashes are escaped so every event stays on one line.
Sensitive fields appear as `name=[REDACTED]`.

### JSON Lines format

JSON Lines output uses `Std.Text.Json.Writer.Object` with fixed top-level metadata keys:
`time`, `severity` (lowercase), `category`, `message`, optional `traceId` and `spanId`, and `fields`.
All user fields live inside the nested `fields` object so they cannot overwrite metadata keys.
`TraceRef` converts to 32-character lowercase hex (`traceId`) and 16-character lowercase hex (`spanId`)
using big-endian bytes via `Std.Bytes.Binary` and `Std.Encoding.Hex`.

## Destinations and concurrency

`Destination` and `Logger` are copyable and non-owning.
Each destination serializes writes with a capacity-1 `Std.Execution.Mailboxes.Mailbox`.

| Constructor | Format | Notes |
| --- | --- | --- |
| `OpenMemory(Options)` | Configurable | Bounded by `CapacityBytes` and `MaxEntries`; returns `DestinationFull` without modifying prior entries. |
| `OpenStderr(Options)` | `FormatKind.Text` | Opens [stderr](../io/streams.md) transiently per write; leaves stderr open. |
| `OpenFile(Path, Options)` | `FormatKind.JsonLines` | Returns an owned `FileSession` bound with `using const`; rejects final symbolic links. |
| `OpenCustom(...)` | Configurable | Calls caller-supplied write and flush callbacks; supports `AutoFlush`. |

A short write returns `LogError.PartialWrite` and never retries the event.
Write errors return `LogError.Io`. Flush errors return `LogError.FlushFailed`.
Operations after `Close` or after a `FileSession` leaves scope return `LogError.Closed`.

### File sessions

Bind `OpenFile` results with `using const`.
Call `FileDestination(Session)` to obtain a copyable `Destination` for concurrent tasks.
Call `FlushFile(Session)` to synchronize the open file with `File.Sync`.
Calling `Flush` on a file destination returns `LogError.InvalidConfig`.
Join all writer tasks before the `FileSession` scope exits.

`OpenFile` uses `WriteMode.Update` (falling back to `WriteMode.CreateNew`) when `Append` is true,
and `WriteMode.Truncate` when `Append` is false.
Only `NotFound` permits a creation attempt. The first successful open supplies the session's writer.
Before returning, `OpenFile` reads the existing size for append and obtains a positional channel with `File.Share`.
If either step fails, it releases the writer and returns `LogError.Io`.
Replacing the path does not redirect writes. The destination lock protects the write offset and serializes closure with active writers.

## Logging operations

- `NewLogger(Minimum, Output)` creates a logger that reads `Time.Now`.
- `NewLoggerWithClock(Minimum, Output, Clock)` accepts an explicit clock callback.
- `WithMinimum`, `WithTraceRef`, and `WithoutTrace` return updated logger copies.
- `IsEnabled(Log, Level)` returns true when `Level` is at or above `Log.Minimum`.
- `Emit` checks `IsEnabled` before reading the clock.
- `EmitLazy` checks `IsEnabled` before reading the clock or calling `BuildFields`.
- `EmitEvent` checks `IsEnabled` before encoding and writing a prepared `Event`.

## Source and tests

- [Public unit](../../../../src/fpas/std/diagnostics/log.fpas)
- [Event encoder](../../../../src/fpas/std/diagnostics/log/format.fpas)
- [Destination sink](../../../../src/fpas/std/diagnostics/log/sink.fpas)
- [Unit tests](../../../../tests/fpas/std/diagnostics/log.fpas)
- [Open count and path replacement](../../../../tests/native/io/logopen.fpas) and [file opener probe](../../../../tests/native/io/logopenprobe.fpas)
