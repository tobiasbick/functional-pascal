# Std.Net.Http.Sse

Decode server-sent events from UTF-8 bytes after HTTP framing and content decoding.
The [HTTP client](../http.md) removes transfer framing. The caller must handle content encodings.

## Receive events

Create one `Reader` per stream. For each input chunk, start an int64 cursor at zero.
Call `Feed(var S, Input, var Cursor)` while unread bytes remain.
Each call returns one optional event or a `StreamError`.
Stop at an event boundary or resume with the same chunk and cursor.
At EOF, call `Finish(var S)`. It checks trailing UTF-8 and discards an unfinished event.

| State or event field | Meaning |
| --- | --- |
| `MaxLine` | Maximum raw bytes per line excluding CR, LF or CRLF. Default 65536 |
| `MaxData` | Maximum joined data bytes including separators. Default 1048576 |
| `LastId` | Persistent identifier. An empty id resets it. An id with a null character has no effect |
| `RetryMs` | Last decimal retry interval that fits in uint64 |
| `Event.Name` | Event type. The default is `message` |
| `Event.Data` | Data values joined with LF |
| `Event.Id` | Identifier at dispatch |

The reader keeps partial lines, event buffers and byte positions private.
It uses [byte search](../../bytes/scan.md) for CR and LF when the chunk fits the line budget.
For larger chunks, the reader stops at the first delimiter or the first excess byte.
If you reduce `MaxLine` below the pending byte count, the next nonempty input returns `LineLimit`.
The reader ignores one initial byte order mark, comment lines and unknown fields.
A blank line dispatches only if at least one data field occurred. An empty data field is valid.
The reader removes one optional space after the colon.
The caller controls JSON parsing, reconnection and application-specific terminal events.

An error identifies a zero-based stream byte position.
A data limit error points to the start of the field that exceeded the budget.
Discard the reader after failure. Stopping the parser does not interrupt a socket wait.

## Source and tests

- [Event reader](../../../../../src/fpas/std/net/http/sse.fpas)
- [Fragmentation and limit tests](../../../../../tests/fpas/std/net/http/sse.fpas)
