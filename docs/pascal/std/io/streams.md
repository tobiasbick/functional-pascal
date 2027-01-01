# `Std.Io.Streams`

Import with `uses Std.Io.Streams as Streams;`. Open the program's standard
streams for byte I/O. Use a line state to read UTF-8 from an open file,
a local pipe, or standard input.
Use [Std.Io.Streams.Transfer](streams/transfer.md) for byte ranges, short writes and cancellation checks.
Use [Readers](streams/readers.md) for exact reads, sections and copies. Use [Writers](streams/writers.md)
to buffer small writes. [Delimited](streams/delimited.md) splits fields and byte lines across input blocks.
[Memory](streams/memory.md) selects input ranges and limits output growth.

Pass `File.Pull` for standard input or `File.Push` for standard output and standard error.
Keep the owner open until the last read or buffered flush completes.

| Routine | Result |
| --- | --- |
| `OpenStdin()` | An owned handle for the current program's byte input |
| `OpenStdout()` | An owned byte writer for standard output |
| `OpenStderr()` | An owned byte writer for standard error |
| `NewLines(BlockBytes)` | A line state with a block size from 1 through 65536 |
| `ReadLine(Input, var State, MaxBytes)` | One line from a file or stdin, `None` at EOF, or an I/O error |
| `ReadPipeLine(Input, var State, MaxBytes, TimeoutMs)` | The same line result from a pipe within one deadline |

Bind the stdin handle with `using const`. The handle supports byte reads.
Redirected input preserves the original bytes. A Windows terminal supplies
bytes in its current input code page. Use UTF-8 input for the line decoder.

Bind each writer with `using const` and pass it to
[`File.WriteChunk` or `File.WriteAll`](fs/file.md). Writes preserve the byte
sequence and share their stream with `Std.Console`. Releasing a writer
leaves the standard stream open. Reads and file controls on these writers
return `IoError.WrongType`.

Create one state for each input and reuse it. The state retains unread bytes
from the last block. Start with a new state after seeking or changing inputs.
If a pipe read times out, retry with the same state to continue the line.
The reader uses [Std.Bytes.Scan](../bytes/scan.md) to find LF within each input block.
A line ends at LF, with a preceding CR removed. An empty line returns
`Some('')`. The final line can end at EOF without a terminator. The reader
decodes UTF-8 sequences that cross block boundaries.

`MaxBytes` counts the bytes before LF, including a preceding CR. An oversized
line returns `Limit`. Invalid UTF-8 returns `InvalidText`. Both cases consume
the line so that the next call can read the following line.

[Source](../../../../src/fpas/std/io/streams.fpas) ·
[File line test](../../../../tests/fpas/std/io/fs/complete.fpas) ·
[CRLF and byte limits](../../../../tests/native/io/lines.fpas) ·
[stdin test](../../../../tests/fpas/std/io/streams.fpas) ·
[Native stream tests](../../../../tests/native/process/streams.fpas) ·
[Pipe line test](../../../../tests/fpas/std/io/pipes.fpas)
