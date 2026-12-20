# `Std.Execution.Timers`

Import `Std.Execution.Timers` to wait for a [Time.Duration](../time.md).
The timer measures elapsed time on the monotonic clock.

| Routine | Behavior |
| --- | --- |
| `Sleep(Delay)` | Wait now and return `Ok(true)` when the delay expires. |

A zero delay returns immediately. A positive fractional millisecond rounds up.
Precision depends on the system clock and scheduler. During a task wait, the
scheduler can run other tasks. Cancelling the waiting task ends the wait.
Outside a task scope, `Sleep` waits on the calling thread.

On Linux and Windows, task timers share the scheduler and need no I/O worker.
A pending [terminal read](../console.md#render-while-waiting-for-input), file job or
[DNS lookup](../net/dns.md) allows other tasks to resume.
A timer sets the earliest wake time. Blocking output and long computation can delay the next task.

A negative delay returns `TimerError.NegativeDelay`. A value beyond the
runtime's unsigned milliseconds range returns `TimerError.OutOfRange`.

## Tests

Run `bin/fpas test --filter Timers tests/fpas/std/time-tests.fpasproj`.
[Timer and cancellation tests](../../../../tests/fpas/std/time/timers.fpas)

## Source

[Timer implementation](../../../../src/fpas/std/execution/timers.fpas)
