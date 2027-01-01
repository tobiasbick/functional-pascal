# Std.Io.Streams.Memory

Import with `uses Std.Io.Streams.Memory as Memory;`.
Use these native adapters with [Transfer](transfer.md), [Readers](readers.md#copy-a-section)
and [Writers](writers.md). They use atomic positions and mailbox storage.
The WASI target lacks these operations.

- `Open(Data, Offset, Count)` selects a range in a byte array. A zero count selects an empty source.
  Invalid ranges return `Fs.IoError.Limit`. `Pull` advances the shared position through this range.
- `Create(MaxBytes)` returns an empty sink. The budget must be between zero and [Bytes.MaxLength](../../bytes.md).
  `Push` checks the entire offered range against the remaining budget before growing the output.
  If it does not fit, the call returns `Fs.IoError.Limit` and appends nothing.
- `Snapshot(Output)` returns the accumulated bytes in write order. Later writes leave earlier snapshots unchanged.

Copies of a source share its position. Copies of a sink share its contents.
Use one reader and one writer at a time. Conflicting access can return `Fs.IoError.Busy`.
The adapters do not wait. The output budget covers payload bytes. Taking a snapshot can allocate another array.

[Source](../../../../../src/fpas/std/io/streams/memory.fpas) ·
[Range and budget tests](../../../../../tests/native/io/buffered.fpas)
