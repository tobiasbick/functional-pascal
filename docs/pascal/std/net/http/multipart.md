# Std.Net.Http.Multipart

Use this unit with [HTTP](../http.md) to transfer multipart form data.
Parts keep their order and can have the same name.

## Send a form

1. Call `Boundary()` for a token with 192 random bits. Use a fixed token for reproducible tests.
2. Build each `Part` from `Metadata` and `Content`. Encode text fields as UTF-8 bytes.
3. Call `Prepare(Token, Parts)` with at least one part.
4. Set the request Content-Type to the returned `ContentType`. Pass `Frame` to `Http.Exchange`.
5. Select the producer and source from the table. Keep the sources stable until the exchange ends.

| Content | Source and producer |
| --- | --- |
| `Buffer(Value)` | Pass the prepared form to `Produce` |
| `Disk(Index, Size)` | Bind a `FileForm` with `using const`. Set `Source` to the prepared form and `Inputs` to an array of open readers. Pass it to `ProduceFiles` |
| `Stream(Read)` | Pass the form to `Produce` or combine it with file parts in `ProduceFiles` |

Use zero-based indices into `Inputs`. Parts can select readers in any order and reuse an index.
For example, indices 1, 0, 1 send the second file twice with the first file between them.
`Prepare` rejects a negative index with `InvalidFile`.
`ProduceFiles` checks the highest index before returning body bytes, even for empty files.
It returns `UploadLength` if a reader is missing. `Produce` rejects forms with disk parts.

Each disk part starts at byte zero. `ProduceFiles` uses [positional reads](../../io/fs/file.md)
and leaves every reader's cursor unchanged, even if the server rejects the upload early.
Use the producer offset to track supplied bytes. The file position does not report upload progress.
The `FileForm` binding closes the readers when it leaves scope.
The form keeps the ordered parts and encoded delimiters private.
A positive short read advances the HTTP offset. Premature EOF returns `UploadLength`.
For a custom source, call `Pull(Source, ReadDisk, Offset, Limit)`.
The synchronous callback receives the file index, byte offset and maximum byte count.
It must return one to the requested number of bytes or an HTTP error.
An [immediate callback](../../../language/functions/closures.md#callback-lifetimes) can borrow readers from the enclosing scope.
The stored `Stream` callback cannot capture those resources.

For known sizes, preparation checks the total uint64 length including all framing.
An unknown size selects chunked transfer. Check that the peer supports it.
The stream callback takes a part-relative offset and a byte limit.
Return a nonempty `Block.Data` within that limit.
At or beyond EOF, return `Block.EndAt` with the exact source length.
Later calls can ask for offsets beyond EOF while the producer locates subsequent parts.

## Receive a form

1. Call `Start(Token, Budget)`. Keep the budget unchanged. Supply the boundary without the leading delimiter dashes.
2. For each chunk, start an int64 cursor at zero.
3. Call `Feed(var S, Input, var Cursor)` until all bytes are consumed.
4. On `Piece.Header`, select a destination. Treat the filename as untrusted metadata.
5. Send each `Piece.Data` to the current destination. A part can have no data.
6. On `None`, supply more bytes. At EOF, call `Finish(var S)` before accepting the transfer.

A new header ends the previous part. Stop after any piece or resume with the same cursor.
The reader never opens a destination. Discard partial output on failure.
Errors identify the zero-based start of the invalid construct or the byte that exceeds a limit.

| Limit | Default |
| --- | ---: |
| Parts | 1024 |
| Headers per part including the blank line, in bytes | 65536 |
| Part content in bytes | 67108864 |
| Total bytes including framing | 268435456 |

## Wire format

Use one to 70 ASCII letters, digits, apostrophes, plus signs, hyphens, periods or underscores for the token.
Choose a token that cannot form a delimiter in the payload.
The encoder quotes UTF-8 names and filenames. It escapes double quotes and backslashes with a backslash.
It rejects empty field names, control characters and invalid media type names.
The receiver accepts token and quoted parameters. It requires a single form-data disposition with a name.
Use CRLF delimiters. The final delimiter can omit its trailing CRLF.
The reader rejects preambles, epilogues and folded headers.

## Source and tests

- [Public API and producer](../../../../../src/fpas/std/net/http/multipart.fpas)
- [Header codec](../../../../../src/fpas/std/net/http/multipart/fields.fpas)
- [Streaming receiver](../../../../../src/fpas/std/net/http/multipart/reader.fpas)
- [Wire, HTTP and file tests](../../../../../tests/fpas/std/net/http/multipart.fpas)
