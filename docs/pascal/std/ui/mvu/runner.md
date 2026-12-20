# `Std.Ui.Mvu.Runner`

Use the runner to execute [MVU commands and subscriptions](../mvu.md#deferred-work)
as tasks. Create one runner per session inside a
[`Tasks.Scope`](../../execution/tasks.md). Bind it to the same session until
shutdown and call its routines from the session owner.

| Routine | Behavior |
| --- | --- |
| `Open(Scope, Capacity, Wake)` | Create the runner with a positive report mailbox capacity and an optional `procedure()` that wakes the owner. |
| `Pump(var Work, var State)` | Cancel and settle invalidated jobs, transfer reports, and start pending work. |
| `Wait(var Work, TimeoutMs)` | Wait for a report for up to the supplied milliseconds. The next `Pump` processes the report. |
| `HasWork(Work)` | Check whether the runner has started jobs it still needs to settle. |
| `Close(var Work, var State)` | Close admission, cancel outstanding jobs, and wait for cleanup. Call it before destroying host resources or leaving the scope. |

Call `Pump` and advance the session until it is idle, then return to the
host's event loop. Reports arrive in mailbox order. When the session mailbox
fills, the runner holds the next report until the owner advances the session
and pumps again. A worker can wait when the report mailbox fills. Cancelled
workers stop at task cancellation points.

Pass `None` if the host uses `Wait`. For an event loop with its own blocking
wait, provide a thread-safe, nonblocking wake callback. The reporting task
calls it after posting each report. A wake signals that work is available.
The owner still drains pending reports after each wake, including when
several wakeups coalesce. Use [`Threads.Run`](../../execution/threads.md) when the owner must run
on the calling thread and the workers on a separate thread.

The [terminal timer](../../../../../examples/std/ui/mvu/terminal.fpas) combines
console input and wake notifications in one host queue. The
[runner tests](../../../../../tests/fpas/std/ui/mvu/runner.fpas) use an independent
scope for the wake and backpressure test and a cooperative scope for
subscription lifecycle tests.

[Source](../../../../../src/fpas/std/ui/mvu/runner.fpas)
