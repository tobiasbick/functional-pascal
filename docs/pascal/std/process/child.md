# `Std.Process.Child`

Start a program, receive its events or collect a bounded result. Import with
`uses Std.Process.Child as Child;`. The SDK includes its FPAS source.
Arguments and the exit status of the current process come from
[`Std.Process`](../process.md).

| Routine | Result |
| --- | --- |
| `Start(ProgramPath, Arguments)` | A scoped `Handle`. The host passes each argument directly to the program. |
| `StartWithOptions(ProgramPath, Arguments, Options)` | Starts a child with the requested working directory, environment and stdin mode. |
| `StartDetached(ProgramPath, Arguments, Options)` | Returns a PID for a [detached program](#detached-launch). |
| `StartTerminal(ProgramPath, Arguments, Options, Columns, Rows)` | Starts a child attached to a pseudoterminal. |
| `ResizeTerminal(Child, Columns, Rows)` | Resizes the pseudoterminal. Returns `WrongType` for a regular child. |
| `StartWithStream(ProgramPath, Arguments, Options, Which, Endpoint)` | Redirects one stream to a borrowed file handle. |
| `StartWithOutputs(ProgramPath, Arguments, Options, Output, ErrorOutput)` | Redirects stdout and stderr. |
| `StartWithStreams(ProgramPath, Arguments, Options, Input, Output, ErrorOutput)` | Redirects stdin, stdout and stderr. |
| `WriteStdin(Child, Bytes, TimeoutMs)` | Writes up to 4 KiB from the start of `Bytes` and returns the number accepted. Zero timeout tries immediately. A full pipe after the timeout returns zero. |
| `CloseStdin(Child)` | Closes the input pipe to deliver EOF after queued bytes. Returns true if the pipe was open. |
| `Poll(Child)` | The next available event or `None`. |
| `WaitNext(Child, TimeoutMs)` | The next event, or `None` after the timeout or after all events have been delivered. Zero checks for an available event immediately. |
| `Stop(Child)` | Terminates the process tree. Returns whether the launched process was still running when the call began. |
| `RequestStop(Child)` | Sends a cooperative stop request and returns whether a request was delivered. Observe exit with `WaitNext`. |
| `Run(ProgramPath, Arguments, Limits)` | The exit status and both byte streams. `RunLimits()` allows 30 seconds and 1 MiB of combined output. An exceeded limit returns `Timeout` or `Limit`. |
| `RunWithOptions(ProgramPath, Arguments, Options, Limits)` | Runs a batch command with the requested working directory and environment. Standard input defaults to EOF and can be inherited. |

These routines return `result` with the shared `IoError` type. An exit code
other than zero is a normal process result. `ExitStatus` distinguishes
`Exited(Code)` from `Signaled(Number)`. An empty `WorkingDirectory` inherits
the parent process's working directory. Relative paths in `WorkingDirectory`
resolve from that directory.

When you set `WorkingDirectory`, prefer an absolute executable path.
Windows resolves a relative executable path in the parent directory before it sets the child's directory.
Linux applies the working directory change before it executes the child.
For a failed process launch, `Unwrap` on `Error(NotFound)` shows the requested executable and working directory.
An explicit path also shows its resolved location when available. For a bare name, check the executable search path.
See [test directories](../../program-structure/cli/terminal-testing.md#a-separate-test-directory).

`InheritEnvironment` defaults to true. `UnsetEnvironment` removes names.
`Environment` then sets or overrides values, including empty values. Names
must be nonempty and contain neither `=` nor NUL. Values cannot contain NUL.
Windows compares names case-insensitively. Use an absolute program path to
select the executable without searching the host's path.

Set `InteractiveStdin := true` in `StartOptions` to open a writable pipe.
Advance by the returned byte count. When a write returns zero under
backpressure, consume available output before retrying. After
`CloseStdin`, writes return `IoError.Other`.

Set `InheritStdin := true` to pass the program's stdin to the child. This works
with redirected input and terminals. With `StartWithOptions`, setting
both stdin options returns `IoError.WrongType`. `RunWithOptions` supports
inherited input and disables the interactive pipe.

On POSIX, `RequestStop` sends SIGTERM to the process group. On Windows, it tries
Ctrl+Break if the child shares the parent's console. If that request fails or
the consoles differ, it tries to close the child's stdin pipe. If neither
request succeeds, Windows returns `IoError.Other`.
For a Windows pseudoterminal, it instead writes Ctrl+C to the terminal.
The child's console mode determines whether that input becomes a control event.
An already exited child returns false. `Stop` remains available to terminate
the tree if the child does not cooperate.

On Windows, `Stop` waits for the launched process to exit and for the job to have no active members.
Windows can take several seconds to release a large address space. `Stop` has no fixed timeout.
See [native child processes](../../program-structure/runtime/native-child-processes.md#streams-and-release).

Bind a handle with `using const`. Exiting its scope releases it and stops any
remaining processes in its tree. `Stop` leaves the handle usable for reading
remaining output and the exit status.
On Linux, each managed process group stops when its owner exits.
This also stops groups launched by a child that terminates abruptly.

`Poll` and `WaitNext` consume the same event sequence. `Stdout(Bytes)` and
`Stderr(Bytes)` preserve byte order within each stream. `Exited(Status)` and
`OutputClosed` each arrive once. Either can arrive first. Collecting a complete
result requires both, since buffered output can remain after the child exits.
A timeout from `WaitNext` leaves the process running. `Run` owns its child
and cleans it up on timeout, an output limit or an I/O error.

The native host performs process operations on workers. Process operations
are effects and cannot run in a `parallel` initializer or a contract.

Use [bounded batches](../execution/tasks.md#bounded-batches) to run independent commands with a separate process limit and collect their outputs in input order.

## Independent streams

Use `Child.Share(Owner)` to borrow a `ChildChannel` for [tasks](../execution/tasks.md).
Start the process with `Child.StartOptions(InteractiveStdin := true)` for piped input.
Keep the owner open until all tasks have joined.

1. Start one reader for `Channel.ReadStdout(TimeoutMs)` and one for
   `Channel.ReadStderr(TimeoutMs)` before sending input. Each returns up to
   65536 bytes. An empty array means EOF on that stream. A timed-out read
   returns `IoError.Timeout`. Redirected streams are already at EOF.
2. Call `Channel.WriteStdin(Bytes, TimeoutMs)` until the input is sent.
   Advance by the accepted count. A zero count for nonempty input indicates
   a timeout. Call `Channel.CloseStdin()` immediately after the final byte.
   Waiting for the readers first can deadlock a child that waits for EOF.
3. Join both readers. Call `Child.WaitNext(Owner, TimeoutMs)` until both
   `Exited` and `OutputClosed` arrive. Bytes already read are never replayed.

Each stream has one active operation. Closing stdin uses the writer slot.
`Poll` and `WaitNext` reserve both output streams and can overlap stdin.
Conflicts return `IoError.Busy`. Cancelling a task leaves the owner open.
Stop the child or leave its scope if a pump fails. Stream chunks directly
or enforce a byte budget when accumulating them. `RunLimits` applies to
`Run` and `RunWithOptions` only.

```pascal fragment=declarations
uses Std.Io.Fs as Fs;
uses Std.Process.Child as Child;

function CountOutput(Channel: Child.ChildChannel; Errors: boolean): result of (int64, Fs.IoError);
begin
  var Total: int64 := 0;
  while true do
    const Chunk: array of uint8 := if Errors then
      try Channel.ReadStderr(5000)
    else
      try Channel.ReadStdout(5000)
    end if;
    if Chunk.Length() = 0 then
      break;
    end if;

    Total := Total + Chunk.Length();
  end while;

  return Ok(Total);
end function;
```

The [duplex test](../../../../tests/fpas/std/io/duplex.fpas) runs both readers
while the parent sends input and checks cancellation, cleanup and early exit.
The cancellation test starts a reader and checks for a pending read with `WaitNext`.
If the check reserves the stream first, the reader retries on `IoError.Busy`.

## Detached launch

Use `Child.StartDetached(ProgramPath, Arguments, Options)` when the program
must be able to outlive its caller. The result is `result of (int64, IoError)`.
Success reports the operating system PID at launch. It says nothing about
application readiness or eventual exit. There is no handle for `WaitNext` or
`Stop`. The program can keep files, ports and locks after the caller exits.

Working directory and environment options apply as usual. Leave both stdin
options false or the call returns `WrongType`. Stdin reads EOF and both outputs
go to the null device. On Windows, an enclosing job can forbid breakaway,
in which case the launch fails. Use a managed child when you need output
or an exit status.

## Pseudoterminals

`StartTerminal` attaches stdin, stdout and stderr to one terminal. The
child can query the terminal size and receive terminal input. The parent
writes input with `WriteStdin` and receives the merged terminal byte stream
as `Stdout`, including escape sequences and any echo produced by the
terminal. `CloseStdin` returns `WrongType` because both directions share
one session. End the session by letting the child exit or by releasing the
handle. `Stop` can end a child that does not respond.

Dimensions must be from 1 through 32767 cells. Invalid dimensions return
`Limit`. Leave `InteractiveStdin` and `InheritStdin` false. The operating
system provides the terminal, through a Linux PTY or Windows ConPTY
(Windows 10 version 1809 or later).

## Stream redirection

For pipelines, use [anonymous streams](../io/pipes.md#anonymous-streams). Start all stages before waiting.

Use `Stream.Stdin`, `Stream.Stdout` or `Stream.Stderr` with
`StartWithStream`. To redirect both outputs or all three streams, use
`StartWithOutputs` or `StartWithStreams`. The unselected streams follow
`StartWithOptions`. Redirected output is written to the selected handle
and does not emit a corresponding output event. `OutputClosed` only covers
captured streams.

Open the input with read access and the outputs with write access using
[`Std.Io.Fs.File`](../io/fs/file.md). `Std.Io.Streams` standard output
writers can also be used. The runtime duplicates each selected handle
during launch. The caller retains its handle and can release it as soon
as launch returns. The child shares the underlying file position with the
caller. When redirecting stdin, leave `InteractiveStdin` and `InheritStdin`
false. `CloseStdin` then returns false because there is no parent input pipe.

## Example

```pascal
program RunChild;

uses Std.Console as Console;
uses Std.Process as Process;
uses Std.Process.Child as Child;

begin
  const Args: array of string := Process.Arguments();
  if Args.Length() <> 1 then
    Console.WriteErrorLn('Usage: RunChild PROGRAM');
    Process.SetExitCode(2);
    return;
  end if;

  const Completed: Child.RunOutput := Child.Run(Args[0], [], Child.RunLimits()).Unwrap();
  if Completed.Status <> Child.ExitStatus.Exited(0) then
    Process.SetExitCode(1);
  end if;
end;

end program;

```

Source [Std.Process.Child](../../../../src/fpas/std/process/child.fpas).
See the [native child process tests](../../../../tests/native/process/processrobustness.fpas).
