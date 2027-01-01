# Std.Io.Streams.Readers

Import with `uses Std.Io.Streams.Readers as Readers;`.
Keep one `Reader of (H, E)` per input handle `H` with adapter error `E`.
The state stores a buffer and a callback. Pass the borrowed handle separately on each operation.
A copy of the state can duplicate unread bytes. It cannot rewind the underlying handle.

`Create(Capacity, MaxBytes, Pull)` accepts 1 through 65,536 bytes of capacity.
Use `None` for an unrestricted reader. Use `Some(N)` to read a section of at most `N` bytes.
Invalid capacity or a negative section size returns `Fs.IoError.Limit`.
A section ends at its boundary even if the underlying input continues.
Finish the section before using the underlying handle for another field.

## Read and inspect bytes

Use the same [deadline](transfer.md) across calls and retries.
The reader checks it before each host operation. You can still consume buffered data without a host call.

| Operation | Behavior |
| --- | --- |
| `Fill(var State, Input, Limit)` | Return the unread count if positive. Otherwise fetch at most one block. |
| `Available(State)` | Count unread bytes. |
| `Peek(State, Index)` | Inspect a byte without consuming it. Index zero selects the next byte. |
| `Advance(var State, Count)` | Consume up to the available count. |
| `Read(var State, Input, var Target, Offset, Count, Limit)` | Copy a nonempty range from at most one block. Retain the suffix for the next read. |
| `ReadExactly` with the same arguments | Fill the range across blocks. An empty request succeeds without reading. |

`Fill` and `Read` return [ReadStep](transfer.md#read-and-write-a-range).
For `ReadExactly`, `Exact.Complete` means the range is full.
`EarlyEnd(Used)` and `WouldBlock(Used)` report the copied prefix. A transfer failure includes this count in `Confirmed`.
On a temporary stop, retry only the unfilled suffix. Use [Delimited](delimited.md) for variable-length fields.

## Copy with a limit

`Copy(var State, Input, Output, MaxBytes, Limit, Push)` sends at most `MaxBytes` bytes.
It waits for each write to succeed before it consumes that prefix. It reads no further while output stalls.
A negative maximum returns `CopyFailure.InvalidLimit`. Zero returns `Stop.Limit` immediately.

`Progress.Transferred` counts bytes accepted by the destination. `Progress.Reason` explains the stop.

- `Limit` means the copy reached the maximum. It makes no extra read to distinguish an exact fit from a longer source.
- `EndOfStream` means the input or the section ended before the maximum.
- `WouldBlock` means the source has no bytes ready. Wait for readiness before retrying.

`ReadFailed` and `WriteFailed` preserve the transferred count and the original transfer failure.
After a short write followed by an error, the unread suffix stays in `State`.
To resume, keep that state and reduce the maximum by the transferred count.
The operation leaves both handles open.

## Copy a section

The [memory source](memory.md) contains four selected bytes. The reader stops after three.

```pascal run
program CopySection;

uses Std.Console as Console;
uses Std.Io.Fs as Fs;
uses Std.Io.Streams.Memory as Memory;
uses Std.Io.Streams.Readers as Readers;
uses Std.Io.Streams.Transfer as Transfer;

function NeverCancelled(): boolean;
begin
  return false;
end function;

begin
  const Input: Memory.Source := Memory.Open([0, 65, 66, 67, 68], 1, 4).Unwrap();
  const Output: Memory.Sink := Memory.Create(3).Unwrap();
  const Limit: Transfer.Deadline := Transfer.Start(5000, NeverCancelled).Unwrap();
  var State: Readers.Reader of (Memory.Source, Fs.IoError) := Readers.Create(
    8, Some(3), Memory.Pull
  ).Unwrap();
  const Done: Readers.Progress := Readers.Copy(
    var State, Input, Output, 10, Limit, Memory.Push
  ).Unwrap();
  Console.WriteLn(Done.Transferred);
  Console.WriteLn(Memory.Snapshot(Output).Unwrap()[2]);
end;

end program;

```

```text stdout
3
67
```

[Source](../../../../../src/fpas/std/io/streams/readers.fpas) ·
[Buffered transfer tests](../../../../../tests/native/io/buffered.fpas) ·
[Copy benchmarks](../../../program-structure/cli/benchmarks.md#bounded-copies)
