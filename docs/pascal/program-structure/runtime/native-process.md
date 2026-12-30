# Native process startup and shutdown

For managed subprocesses, see [native child processes](native-child-processes.md).

The generated entry binds the runtime hooks and gives FPAS the startup
arguments. Linux borrows the operating system vector and configures
`SIGPIPE` so a closed pipe reports a write error. Windows reads the command
line as UTF-16 and stores owned UTF-8 argument bytes. FPAS sets the Windows
standard streams to binary mode.

FPAS initializes the heap threshold and consumes recognized test diagnostic
settings. It starts the profiler if an output path is configured.
FPAS allocates the immutable value cache when ARC stress is off and storage
is available.
`Std.Process.Arguments()` builds a rooted array of UTF-8 strings. The array
excludes the executable name and includes empty arguments.

FPAS saves the first failure on the active execution and captures its frames.
The root execution writes the diagnostic and selects the failure status.
At shutdown, FPAS releases the active frames and their owners. A task returns
control to the scheduler after frame cleanup. The root execution closes the
debugger and clears the failure and global roots. It then clears the interned
roots, releases foreign pins and frees the cache storage. It applies the last ARC drops. It closes the host
session and loaded libraries.

FPAS releases the Windows argument bytes after application cleanup. If the
process has no failure status, FPAS uses the status from `Std.Process.SetExitCode`.
The profiler records the final status. FPAS calls the CRT termination service
with that status.

## Termination requests

FPAS catches `SIGINT`, `SIGTERM`, and `SIGHUP` on Linux. A signal that the
parent process set to `SIG_IGN` stays ignored. On Windows, FPAS receives
console control events such as Ctrl+C, Ctrl+Break, and console close.
A process that inherits disabled Ctrl+C processing keeps it disabled. A
child in a new process group is such a process.

By default, the handler records the first request and the runtime cancels the root
execution at the next safe point. Safe points are host requests, task polls
in `parallel` code, and the task scheduler. The cancellation releases the active
frames, so `using const` resources run their release procedures. After
shutdown, Linux restores the default action and sends the first signal
again. Windows exits with `STATUS_CONTROL_C_EXIT` (`0xC000013A`).

A request also interrupts a blocking call on the main thread. On Linux, the
handler does not restart system calls, and FPAS stops retrying a call that
reports `EINTR`. I/O worker threads block these signals. On Windows, the
handler cancels synchronous I/O on the main thread for up to 500 ms or until
cleanup starts. Ctrl+C can end a console read before the handler runs. A
console read without data therefore waits up to 100 ms for the request.
The program does not observe the error from an interrupted call.

A computation without host calls observes the request only at its next safe
point. A second request ends the process without cleanup. It first restores
the modes and the screen of an open [terminal session](native-execution.md#native-terminal-sessions).
Cleanup that already runs ignores further requests until the second one.

## Signal subscriptions

[Std.Process.Signals](../../std/process/signals.md) reserves one host resource
for the first termination request. With an active subscription, the
handler records the request and leaves it for the application. A worker
checks for a pending request in bounded waits. The dispatcher consumes
it when it publishes a successful reply, so a cancelled wait leaves it
available. Releasing a subscription with an unconsumed request restores
default cancellation. A second request still forces process exit.

## Stack overflow

On Windows the [PE writer](../compiler/native-backend.md#executable-headers) reserves 8 MiB for the main stack.
The initial commit is 4 KiB. Inline objects use the full [object header](../compiler/native-layout.md#frames-objects-and-owners) at each recursion level.

FPAS reports a stack overflow with `FP5108: Stack overflow` and the FPAS
stack trace of the current execution on stderr. The process exits with status 1
and does not release resources. The report uses reserved stack space and direct OS
writes, so it can run after the overflow.

- On Linux, FPAS installs a `SIGSEGV` handler and a 64 KiB alternate signal
  stack on the main thread and each CPU worker. A fault at most 64 KiB below
  or 1 MiB above the stack pointer counts as an overflow.
  Other faults keep the default action.
- On Windows, a vectored exception handler receives `EXCEPTION_STACK_OVERFLOW`.
  `SetThreadStackGuarantee` keeps 64 KiB for the report on the main thread
  and on each task fiber.

## Source

- [Process operations](../../../../src/fpas/runtime/native/runtime/process.fpas)
- [Platform arguments and path](../../../../src/fpas/runtime/native/runtime/process/platform.fpas)
- [Termination request state](../../../../src/fpas/runtime/native/runtime/termination.fpas) and [termination handlers](../../../../src/fpas/runtime/native/runtime/termination/platform.fpas)
- [Stack overflow report](../../../../src/fpas/runtime/native/runtime/overflow.fpas) and [overflow handlers](../../../../src/fpas/runtime/native/runtime/overflow/platform.fpas)
- [UTF-8 validation](../../../../src/fpas/runtime/native/runtime/utf8.fpas)
- [Environment settings](../../../../src/fpas/runtime/native/runtime/environment.fpas)
- [Process entry points](runtime-abi.md) and [shared process cells](../../../../src/fpas/runtime/native/runtime/state.fpas)
- [Generated program entry](../../../../src/fpas/compiler/compiler/backend/x64/generate.fpas)
- [Lifecycle fixture](../../../../tests/fpas/runtime/process-lifecycle.fpas)
- [Native process tests](../../../../tests/native/process/streams.fpas)
- [Host signal subscription](../../../../src/fpas/runtime/native/runtime/host/children/signals.fpas)
- [Termination fixture](../../../../tests/native/process/termination.fpas) and [termination tests](../../../../tests/native/process/terminationrequests.fpas)
- [Stack overflow fixture](../../../../tests/native/runtime/stack_overflow.fpas) and [stack overflow tests](../../../../tests/native/runtime/stackoverflow.fpas)
