# Std.Text.Json.Lines

Read UTF-8 [JSON](../json.md) values separated by LF or CRLF.
Write one compact value and one LF with `Write(Doc)`.
The returned byte array can go directly to a file writer.

## Read chunks

1. Create a `Reader`. Set `Limit` to the maximum bytes per record. The default is 1048576.
2. For each chunk, set an int64 cursor to zero.
3. Call `Feed(var S, Input, var Cursor)` until the cursor reaches the chunk length.
4. Process each document in `Some`. On `None`, supply another chunk.
5. Call `Finish(var S)` once at EOF. Process the optional final document.

A call stops after one document. Keep the same chunk and cursor to resume.
The reader keeps its byte positions, record number and pending input private.
The limit excludes the line delimiter. A lone CR counts as record data.
If you reduce `Limit`, the next nonempty `Feed` or `Finish` checks the pending record against the new limit.
The reader merges fragments in pairs and scans for LF within the remaining record budget.
The reader accepts an empty stream and a complete last value without LF.
It rejects blank records, leading byte order marks and malformed JSON.
The JSON parser also checks nesting and duplicate object keys.

`LineError.Invalid` and `TooLong` give the one-based record number and absolute zero-based byte position.
Discard the state after failure. The caller owns the stream and each returned document.

## Source and tests

- [Record reader and writer](../../../../../src/fpas/std/text/json/lines.fpas)
- [Record and file tests](../../../../../tests/fpas/std/text/lines.fpas)
