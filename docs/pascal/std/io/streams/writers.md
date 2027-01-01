# Std.Io.Streams.Writers

Import with `uses Std.Io.Streams.Writers as Writers;`.
Use `Create(Capacity, Push)` to prepare a `Writer of (H, E)` for handle type `H` and adapter error `E`.
Capacity is 1 through 65,536 bytes. Other values return `Fs.IoError.Limit`.
Use one state per destination. Copying a writer with pending data can cause duplicate writes.

`Write(var State, Output, Data, Offset, Count, Limit)` queues as much of the range as fits.
If the buffer is full, it sends pending bytes before accepting more.
Advance the input by the returned count. A successful call can leave data in the buffer.
An empty write returns zero. Invalid ranges fail before any host call.

`Pending(State)` counts unsent bytes. `Flush(var State, Output, Limit)` sends them under one
[deadline](transfer.md#start-a-transfer). It returns the number sent. A second flush on an empty buffer returns zero.
On error, `Confirmed` counts bytes sent from the buffer during the flush.
The writer keeps the unsent suffix. If `Write` triggered the failed flush, it queued no new bytes.

Flush the buffer before releasing the handle. Call [File.Sync](../fs/file.md) separately when a file needs host synchronization.
The writer never closes the handle.

## Write through a two-byte buffer

```pascal run
program BufferedOutput;

uses Std.Io.Fs as Fs;
uses Std.Io.Fs.File as File;
uses Std.Io.Streams as Streams;
uses Std.Io.Streams.Transfer as Transfer;
uses Std.Io.Streams.Writers as Writers;

function NeverCancelled(): boolean;
begin
  return false;
end function;

begin
  using const Output: File.Writer := Streams.OpenStdout().Unwrap();
  const Limit: Transfer.Deadline := Transfer.Start(5000, NeverCancelled).Unwrap();
  var State: Writers.Writer of (File.Writer, Fs.IoError) := Writers.Create(2, File.Push).Unwrap();
  const Data: array of uint8 := 'OK'#10.ToUtf8Bytes();
  var Sent: int64 := 0;
  while Sent < Data.Length() do
    const Used: int64 := Writers.Write(
      var State, Output, Data, Sent, Data.Length() - Sent, Limit
    ).Unwrap();
    Sent := Sent + Used;
  end while;

  discard Writers.Flush(var State, Output, Limit).Unwrap();
end;

end program;

```

```text stdout
OK
```

[Source](../../../../../src/fpas/std/io/streams/writers.fpas) ·
[Short write and retry tests](../../../../../tests/native/io/buffered.fpas)
