# Native child processes

FPAS starts child processes and manages their standard streams. The host
session reserves a managed process slot before launch. The slot holds the private
process state and serializes access to each stream. I/O workers check
cancellation between bounded waits.

## Launch

FPAS validates the working directory and environment updates before launch.
Linux builds an argument vector and calls `posix_spawnp`. The host lends the
parent environment vector to FPAS during the launch. FPAS applies environment
updates and passes the result to the operating system.

On Windows, FPAS quotes all arguments and converts the complete command line to UTF-16 once.
The `CreateProcessW` limit of 32,767 code units includes quotes, escapes, spaces and the terminator.
FPAS returns `IoError.Limit` if the command line exceeds this limit.
Environment names are case-insensitive.

For managed launches, FPAS starts the child suspended with an explicit list of inherited handles.
It assigns the child to a job before resuming it.
Closing the job terminates its surviving processes.

When a launch returns `IoError.NotFound`, the [launch diagnostic](../../../../src/fpas/runtime/native/runtime/host/children/launchdetail.fpas)
records the requested executable, effective working directory, and an absolute path for explicit paths when available.
A bare name can use the system search path. The diagnostic omits arguments and environment entries.
The variant has zero logical fields. Its optional UTF-8 bytes follow the header and contain no managed references.
The [value formatter](../../../../src/fpas/runtime/native/runtime/assertions/values.fpas) includes them in an error preview.
The [runtime tests](../../../../tests/fpas/compiler/conformance/build/runtime.fpas) check both forms of lookup.

## Detached processes

[StartDetached](../../std/process/child.md#detached-launch) skips the process slot.
On Linux a short-lived launcher calls `posix_spawnp` with `POSIX_SPAWN_SETSID`
and redirects all three standard streams to `/dev/null`. It reports the PID
or launch error through a close-on-exec pipe. FPAS reaps the launcher.
The session leader is adopted by init or a subreaper. No keeper is created.
On Windows `CreateProcessW` receives `DETACHED_PROCESS`, `CREATE_BREAKAWAY_FROM_JOB`
and an explicit list of three `NUL` handles. FPAS skips job assignment and closes
the process and thread handles immediately.

## Linux process groups

Each managed launch owns a process group. A keeper monitors a
close-on-exec pipe whose writer belongs to the owner. If the owner exits,
the pipe closes and the keeper terminates the group. This applies to
groups launched by descendants as well. After `fork`, the keeper calls
only async-signal-safe operations and uses caller-owned scratch memory.

If a child inherits terminal input from the foreground group, FPAS hands
the terminal to the child's group before starting the executable. On release
or launch failure, FPAS restores the original group if the child's group
still owns the terminal.

## Pseudoterminals

On Linux the spawned process starts a new session and opens the PTY slave
as its controlling terminal. It inherits the slave as all three standard
streams. The owner uses nonblocking master descriptors for input and
output. A separate keeper monitors the same lifetime pipe and terminates
the session leader's group on owner exit. Closing the slave ends the output
stream. Resizing uses `TIOCSWINSZ`.

On Windows a ConPTY connects the child to input and output pipes.
`CreateProcessW` receives the pseudoconsole through its startup attributes.
The startup flags include `STARTF_USESTDHANDLES` with zero handles so ConPTY supplies all three streams.
The child still belongs to the job. After the launched process exits, a
thread closes the pseudoconsole so the owner can drain any final terminal
output while the close is in progress. Resize uses `ResizePseudoConsole`.

## Stream redirection

[Anonymous streams](../../std/io/pipes.md#anonymous-streams) use `pipe2(O_CLOEXEC)` on
Linux and noninheritable `CreatePipe` handles on Windows. The pair transfers
each end to a separate file slot. Early close invalidates the slot for I/O
and leaves scope cleanup responsible for freeing its storage.
Borrowed endpoints wait for Linux readiness with `epoll`. Writes stay within
`PIPE_BUF`. Windows probes readers with `PeekNamedPipe`, selects `PIPE_NOWAIT` for writes and restores
blocking mode before returning. Both paths keep the endpoint alive until the wait ends.

The dispatcher resolves selected file tokens and duplicates their native
handles while it holds the resource gate. It closes the launch copies when
process creation returns, including on failure. Linux assigns the copies
to stream descriptors with spawn actions. Windows includes the copies in
the explicit inherited-handle list. Redirected streams have no captured
endpoints.

## Streams and release

The resource gate reserves stdin, stdout and stderr independently.
[Channel readers](../../std/process/child.md#independent-streams) wait on shared
workers and update separate EOF bytes. A Linux reader polls only its descriptor.
`WaitNext` reserves both outputs and favors the stream that did not produce the previous chunk. The dispatcher reports exit and output
closure as separate events. Linux observes an exit before reaping the
process and retains its status after reaping.
If both streams close before the process exits, Linux polls a temporary process descriptor.
The worker closes the descriptor after each wait.
If the kernel cannot open a process descriptor, the worker checks the exit status at the next timed retry.

A stdin write returns the accepted byte count. If the pipe stays full until
the deadline, it returns zero. Linux blocks `SIGPIPE` during the write and
consumes only the signal that the write produced.

On Windows, `Stop` records whether the initial process is running and terminates the job if it has active members.
The job can report zero active processes while Windows still releases the initial process's address space.
The worker waits for Windows to signal the initial process handle, then checks for active descendants.
Neither wait has a fixed deadline. The worker preserves the Windows error code if a system call fails.

Releasing a managed child stops the process tree and closes its handles and pipes.
The host also releases any remaining managed child when the session closes.
See [Std.Process.Child](../../std/process/child.md) for the public contract.

## Verification

The [process robustness tests](../../../../tests/native/process/processrobustness.fpas)
launch real child processes with terminal and redirected streams. They check
interactive input, resize, binary pipelines and handle ownership.
One child closes both output streams and waits for the parent to close stdin.
The test checks that a timeout leaves the exit event available with the correct status.
The [detached fixture](../../../../tests/native/process/detached.fpas) waits for a
marker sent after its launcher exits.

The [Windows argument fixture](../../../../tests/native/process/windows_arguments.fpas) checks long arguments, empty strings, quotes and trailing backslashes.
It also checks that escaping can put a command line over the limit.

The [Windows exit fixture](../../../../tests/native/process/windows_slow_exit.fpas) delays the exit event of its own child for 2.4 seconds.
It checks that `Stop` waits for release, returns `true` once and returns `false` on the next call.

## Source

| Source | Responsibility |
| --- | --- |
| [host/children.fpas](../../../../src/fpas/runtime/native/runtime/host/children.fpas) | Child process request dispatch |
| [children/state.fpas](../../../../src/fpas/runtime/native/runtime/host/children/state.fpas) | Stream ownership and event flags |
| [children/text.fpas](../../../../src/fpas/runtime/native/runtime/host/children/text.fpas) | Validate and copy launch text |
| [children/events.fpas](../../../../src/fpas/runtime/native/runtime/host/children/events.fpas) | Output, exit, deadlines, and stdin retries |
| [posix/launch.fpas](../../../../src/fpas/runtime/native/runtime/host/children/posix/launch.fpas) | Pipe setup and foreground handoff |
| [posix/spawn.fpas](../../../../src/fpas/runtime/native/runtime/host/children/posix/spawn.fpas) | Spawn file actions, signal masks and group selection |
| [posix/terminal.fpas](../../../../src/fpas/runtime/native/runtime/host/children/posix/terminal.fpas) | Linux pseudoterminal setup and resize |
| [handles/anonymous.fpas](../../../../src/fpas/runtime/native/runtime/host/filesystem/handles/anonymous.fpas) | Create and transfer anonymous pipe ends |
| [children/streams.fpas](../../../../src/fpas/runtime/native/runtime/host/children/streams.fpas) | Duplication of borrowed descriptors |
| [posix/environment.fpas](../../../../src/fpas/runtime/native/runtime/host/children/posix/environment.fpas) | Build the Linux environment vector |
| [posix/group.fpas](../../../../src/fpas/runtime/native/runtime/host/children/posix/group.fpas) | Process group keeper and pipe lifetime |
| [posix/signals.fpas](../../../../src/fpas/runtime/native/runtime/host/children/posix/signals.fpas) | Signal masks for terminal handoff and stdin |
| [posix/io.fpas](../../../../src/fpas/runtime/native/runtime/host/children/posix/io.fpas) | Linux stream I/O, exit status, and reaping |
| [windows/launch.fpas](../../../../src/fpas/runtime/native/runtime/host/children/windows/launch.fpas) | Windows handles, jobs, and process creation |
| [windows/pipes.fpas](../../../../src/fpas/runtime/native/runtime/host/children/windows/pipes.fpas) | Pipe preparation and handle inheritance |
| [windows/terminal.fpas](../../../../src/fpas/runtime/native/runtime/host/children/windows/terminal.fpas) | ConPTY setup, resize and shutdown |
| [windows/text.fpas](../../../../src/fpas/runtime/native/runtime/host/children/windows/text.fpas) | Quote the Windows command line |
| [windows/environment.fpas](../../../../src/fpas/runtime/native/runtime/host/children/windows/environment.fpas) | Build the Windows environment block |
| [windows/io.fpas](../../../../src/fpas/runtime/native/runtime/host/children/windows/io.fpas) | Windows stream I/O, exit status, and job termination |
| [host/resources.fpas](../../../../src/fpas/runtime/native/runtime/host/resources.fpas) | Shared resource slots and synchronization |
| [streams.fpas](../../../../tests/native/process/streams.fpas) | Native stream, exit, and process tree tests |
| [terminal.fpas](../../../../tests/native/process/terminal.fpas) | Linux foreground process group, interactive console, and stdout failure tests |
