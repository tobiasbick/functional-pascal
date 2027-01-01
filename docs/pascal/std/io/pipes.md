# `Std.Io.Pipes`

Import with `uses Std.Io.Pipes as Pipes;`. Use a pipe to transfer bytes between
two local processes. Bind each handle with
`using const` to close it at scope exit.

Use `Pipes.Pull` and `Pipes.Push` as [byte transfer callbacks](streams/transfer.md#choose-callbacks)
for a connected `Handle`. They pass the remaining wait to the host. A timeout leaves the connection open.
Use `File.Pull` and `File.Push` for anonymous file endpoints.

## Anonymous streams

`OpenStream()` returns `result of (StreamPipe, Fs.IoError)`. Bind the pair with
`using const`. The pair owns two [file handles](fs/file.md), `Read: File.Reader`
and `Write: File.Writer`. Pass either field directly to a routine to
[borrow it](../../language/error-handling/resources.md#ownership-and-borrowing-rules).
The pair closes any remaining open ends at scope exit.

For a pipeline, pass the writer to the producer's stdout and the reader to
the consumer's stdin using [Child.StartWithStream](../process/child.md#stream-redirection).
Close each local copy with `CloseStream(Endpoint)` after the corresponding
launch. Repeating the close succeeds. Only the last writer closing delivers
EOF to the reader. A writer left open in the parent can stall the entire pipeline.
Start both programs before waiting. Drain or redirect each stderr stream,
read the last stdout and collect both exit statuses separately.

Direct reads and writes use blocking file operations. A full pipe needs a
concurrent reader. Anonymous endpoints have no seek position.

For tasks, call `Pipes.ShareStream(Pair.Read)` or `Pipes.ShareStream(Pair.Write)`.
The returned `StreamChannel` borrows that end. Use `Read(MaxBytes, TimeoutMs)` on
the reader and `Write(Data, TimeoutMs)` on the writer. Reads accept 1 to 65536
bytes. Writes accept up to 4096 bytes per call. Advance by the returned count.
A timeout returns `IoError.Timeout`. A successful empty read means EOF.

Call `Close()` on the writer after the last byte, before joining a reader that
waits for EOF. This closes the owner's copy too. A second operation on a busy end
returns `IoError.Busy`. Using the wrong end or a closed channel returns
`IoError.WrongType`. Keep the pair alive until both tasks finish. Give each
end to one consumer. Avoid concurrent access through a redirected child copy.

```pascal fragment=declarations
uses Std.Io.Fs.File as File;
uses Std.Io.Pipes as Pipes;

procedure Transfer();
begin
  using const Pair: Pipes.StreamPipe := Pipes.OpenStream().Unwrap();
  discard File.WriteAll(Pair.Write, 'hello'.ToUtf8Bytes()).Unwrap();
  discard Pipes.CloseStream(Pair.Write).Unwrap();
  discard File.ReadChunk(Pair.Read, 5).Unwrap();
end procedure;
```

[Two-process pipeline test](../../../../tests/native/process/processrobustness.fpas)

## Named connections

Both endpoints support reads and writes.

| Function | Result |
| --- | --- |
| `Listen(Address)` | An owned handle for one incoming connection, or an I/O error |
| `ListenMany(Address)` | An owned listener for multiple connections |
| `Accept(Listener, TimeoutMs)` | An owned connection. The listener stays available |
| `CloseWrite(Pipe, TimeoutMs)` | Send EOF to the peer while keeping reads available |
| `ReadExactly(Pipe, Count, TimeoutMs)` | Exact data, EOF with partial data, or `ReadFailure` with `Partial` and `Cause` |
| `WriteAll(Pipe, Data, TimeoutMs)` | Sent count or `WriteFailure` with `Written` and `Cause` |
| `Connect(Address, TimeoutMs)` | An owned connection to the endpoint, or an I/O error |
| `Read(Pipe, MaxBytes, TimeoutMs)` | Up to `MaxBytes` bytes, EOF, or an I/O error |
| `Write(Pipe, Data, TimeoutMs)` | Number of bytes sent from the beginning of `Data`, or an I/O error |

## Open an endpoint

Start the listener before the peer calls `Connect`. Pass the same address to both processes.
With `Listen`, the first read or nonempty write waits for the connection within the transfer timeout.
An empty write returns zero without waiting. Open a new listener for the next connection.

With `ListenMany`, call `Accept` for each client. Read and write on the returned connection.
Writing directly to the reusable listener returns `WrongType`, even for empty data.

On Windows, use a name of 1 through 64 ASCII letters, digits, dots, underscores,
or hyphens. The runtime derives a local named pipe from the name and restricts access
to the listener's Windows account. Windows endpoints use FPAS framing to
encode a write-side close. Connect clients that use the same protocol.

On Linux, use an unused absolute path in a directory that the application controls.
The runtime uses a Unix-domain stream socket. The path can contain up to 107 UTF-8
bytes. The socket and its parent directories control access. Scope exit
removes the socket entry if it still belongs to the listener.

## Transfer bytes

All timeout arguments are `uint64` in milliseconds. Zero attempts the operation
immediately. A missing endpoint returns `NotFound` from `Connect`. A wait that
expires before any progress returns `Timeout`.

`Read` accepts lengths from 1 through 65536. An out-of-range length returns
`Limit`. The runtime reserves room for the requested count before it reads. If the
reservation fails, `Limit` leaves the stream untouched. A successful empty array means that the peer has closed and no more
bytes are available. Read again to collect any bytes beyond the requested length.

`Write` attempts to send up to 4095 bytes per call on Windows and up to 65536
on Linux. Use the returned count to
advance to the unsent part. An empty input succeeds with a count of zero
while the write side is open.
The stream can split or combine writes in subsequent reads. Use a length or
delimiter in the application protocol if it needs message boundaries.

`WriteAll` and `ReadExactly` use one deadline across their block transfers.
If `Count` exceeds `Std.Bytes.MaxLength`, `ReadExactly` returns `Limit` with an empty prefix before reading.
If the peer closes before `Count`, `ReadExactly` returns `EndOfStream(Partial)`.
On error, `ReadFailure.Partial` contains all bytes consumed by that call.
Use those bytes before reading the remainder. On write failure,
`WriteFailure.Written` is the number of bytes the pipe accepted in that call.
Resume with the unsent suffix.
`CloseWrite` is safe to repeat. After it succeeds, `Write` and `WriteAll` report
`AccessDenied` even for empty data. Reads can continue until the peer finishes sending.

```pascal fragment=declarations
uses Std.Io.Fs as Fs;
uses Std.Io.Pipes as Pipes;

function Receive(Address: string): result of (array of uint8, Fs.IoError);
begin
  using const Connection: Pipes.Handle := try Pipes.Listen(Address);
  return Pipes.Read(Connection, 4096, 5000);
end function;
```

See [IoError](fs.md#errors-and-effects) for error tags and
[Std.Process.Child](../process/child.md) for a child's standard streams.

## Task scheduling

Use `Pipes.Share(Pipe)` to borrow a named connection as a copyable `PipeChannel`.
Capture the channel in [tasks](../execution/tasks.md) and join them before the
owner leaves scope. One `Read(MaxBytes, TimeoutMs)` can overlap one
`Write(Data, TimeoutMs)` or `CloseWrite(TimeoutMs)`. The owner and channel share
these limits. A second reader or writer gets `IoError.Busy`. Use `Accept` on
the listener and share the returned connection.

A pending read parks its task in the event loop. Cancellation completes native
cleanup before the task ends. See [native channels](../../program-structure/runtime/native-execution.md#native-channels).

The [scheduling fixture](../../../../tests/fpas/std/io/pipe-scheduling.fpas) checks
eight waiting clients, a concurrent file operation, and cancellation of accept and read.
It checks that a busy connection and an idle read time out without another task to wake them.
The next transfer must still succeed.

[Source](../../../../src/fpas/std/io/pipes.fpas) ·
[SDK test](../../../../tests/fpas/std/io/pipes.fpas)
