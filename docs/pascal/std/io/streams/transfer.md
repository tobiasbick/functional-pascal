# Std.Io.Streams.Transfer

Import with `uses Std.Io.Streams.Transfer as Transfer;`.
Use this unit to transfer bytes through a [borrowed handle](../../../language/error-handling/resources.md).
A callback supplies one synchronous operation for a handle of type `H` and an error type `E`.
The caller keeps ownership of the handle and the byte array.

## Start a transfer

Call `Start(TimeoutMs, Cancelled)` once. Pass the same `Deadline` to each operation and retry.
The deadline retains the cancellation function. It uses the [monotonic clock](../../time.md).
Zero milliseconds gives an expired deadline.

Before each attempt, `Remaining(Limit)` checks cancellation and then reads the clock.
It returns a positive wait in milliseconds or `Stop.Cancelled`, `Stop.Timeout` or `Stop.Clock(Cause)`.
Call it again before a separate wait. Supply a function that returns `false` if cancellation is unnecessary.

Each callback receives the remaining milliseconds as `WaitMs`.
Use it for one host call. A [file](../fs/file.md) read, write or sync can finish after cancellation or expiry.
A [pipe](../pipes.md) read or write can wait up to its supplied timeout before it observes a stop.
The contract preserves the outcome of an operation already in progress. It checks again before the next attempt.

## Read and write a range

Offsets and counts are signed 64-bit byte counts. The first byte has offset zero.
The offset must be between zero and the buffer length. The count must fit in the remaining space.
The operations check the range before a clock read or callback.

- `Read(Input, var Buffer, Offset, Count, Limit, Pull)` requires a positive count.
  `Pull(Input, var Buffer, Offset, Count, WaitMs)` returns a result with `ReadStep` or `E`.
  Write only the returned prefix at `Offset`. Keep the buffer length and all other bytes unchanged.
- `Write(Output, Buffer, Offset, Count, Limit, Push)` calls `Push` at most once.
  `Push(Output, Buffer, Offset, Count, WaitMs)` returns the accepted byte count or `E`.
  Report a short success before any later error. A failed call confirms no additional bytes.
- `WriteAll` takes the same arguments. It advances the offset and reduces the count after each short write.
  Both write operations accept an empty range and return zero without calling `Push`.
- `Flush(Output, Limit, Drain)` calls `Drain(Output, WaitMs)` once if time remains.
  Return `Ok(true)` after flushing, `Ok(false)` if nothing was pending or `Error(Cause)` on failure.

| Read outcome | Meaning |
| --- | --- |
| `Data(Used)` | The callback filled 1 through `Count` bytes. A short read can precede more data. |
| `WouldBlock` | No bytes are available yet. Wait for readiness before retrying. |
| `EndOfStream` | No further input can arrive. |

Never retain or close a borrowed handle in a callback. The owner releases it.
Flush is explicit. Use `File.Seek` and `File.Size` only on handles that support them.

## Handle failures

`Failure of E` keeps the original error type. `Confirmed` counts bytes accepted before the failing attempt.
It is zero for a read or a flush. For a failed write, resume at `Offset + Confirmed` only if recovery is safe.

| Failure | Meaning |
| --- | --- |
| `InvalidRange` | The range was invalid. No transfer started. |
| `InvalidCount(Confirmed)` | The callback returned an impossible count, including `Data(0)`. |
| `NoProgress(Confirmed)` | A nonempty write accepted zero bytes. The retry loop stopped. |
| `Stopped(Confirmed, Reason)` | The deadline check failed before the next attempt. |
| `Failed(Confirmed, Cause)` | The callback returned `Cause`. For example, `TlsError.Truncated` stays distinct from a normal end. |

## Example

The writer accepts one byte per call. `WriteAll` sends the selected three bytes to standard output.

```pascal run
program WriteRange;

uses Std.Io.Fs as Fs;
uses Std.Io.Fs.File as File;
uses Std.Io.Streams as Streams;
uses Std.Io.Streams.Transfer as Transfer;

function NeverCancelled(): boolean;
begin
  return false;
end function;

function WriteOne(
  Output: File.Writer;
  Data: array of uint8;
  Offset: int64;
  Count: int64;
  WaitMs: uint64
): result of (int64, Fs.IoError);
begin
  const Written: uint64 := try File.WriteChunk(Output, [Data[Offset]]);
  return Ok(cast Written as int64);
end function;

begin
  using const Output: File.Writer := Streams.OpenStdout().Unwrap();
  const Limit: Transfer.Deadline := Transfer.Start(5000, NeverCancelled).Unwrap();
  const Data: array of uint8 := [0, 79, 75, 10, 0];
  discard Transfer.WriteAll(Output, Data, 1, 3, Limit, WriteOne).Unwrap();
end;

end program;

```

```text stdout
OK
```

## Choose callbacks

| Handle | Read | Write |
| --- | --- | --- |
| [Memory](memory.md) | `Memory.Pull` | `Memory.Push` |
| [File](../fs/file.md) or [standard handle](../streams.md) | `File.Pull` | `File.Push` |
| [Local pipe](../pipes.md) | `Pipes.Pull` | `Pipes.Push` |
| [TCP](../../net/sockets.md) | `Sockets.PullTcp` | `Sockets.PushTcp` |
| [TLS](../../net/tls.md) | `Tls.Pull` | `Tls.Push` |

Use the same callbacks with [Readers](readers.md), [Writers](writers.md) and [Http.ExchangeStreams](../../net/http.md#stream-adapters).
The host adapters transfer at most 65,536 bytes per call. The native read returns an array that the adapter copies into the selected range.

[Source](../../../../../src/fpas/std/io/streams/transfer.fpas) ·
[Range helpers](../../../../../src/fpas/std/io/streams/ranges.fpas) ·
[Contract tests](../../../../../tests/native/io/transfer.fpas) ·
[Benchmark](../../../program-structure/cli/benchmarks.md#transfer-callbacks)
