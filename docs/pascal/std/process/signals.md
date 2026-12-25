# `Std.Process.Signals`

Handle the current process's first termination request. Import with
`uses Std.Process.Signals as Signals;`.

| Routine | Result |
| --- | --- |
| `Subscribe()` | A scoped `Subscription`. A second active subscription returns `IoError.Busy`. |
| `Wait(Source, TimeoutMs)` | `Some(Signal)` for the first pending request, or `None` if the deadline expires. Zero checks immediately. |
| `Poll(Source)` | Checks immediately for a pending request. |

These routines return a `result` with the shared
[`IoError`](../io/fs.md) type. `Wait` is cancellable inside a
[task](../execution/tasks.md). When a task is
cancelled before delivery, the request remains available to the active
subscription. The first request is delivered once.

| Platform | `Signal` variants |
| --- | --- |
| Linux | `Interrupt` (SIGINT), `Terminate` (SIGTERM), `Hangup` (SIGHUP) |
| Windows | `Interrupt` (Ctrl+C), `Break` (Ctrl+Break), `ConsoleClose`, `Logoff`, `Shutdown` |
| Either | `Other(Code: uint64)` for an unrecognized native notification |

Bind the subscription with `using const`. While it is live, FPAS leaves
the first request to the application. After receiving it, the application
can finish its work and choose its own exit code. Releasing the
subscription restores [default termination](../../program-structure/runtime/native-process.md#termination-requests)
for any pending request. A second request forces process exit. Windows may
also end the process when the deadline for a console close, logoff or
shutdown expires.

```pascal
program HandleStop;

uses Std.Console as Console;
uses Std.Process as Process;
uses Std.Process.Signals as Signals;

begin
  using const Subscription: Signals.Subscription := Signals.Subscribe().Unwrap();
  if Signals.Wait(Subscription, 30000).Unwrap() <> None then
    Console.WriteLn('Stopping');
    Process.SetExitCode(0);
  end if;
end;

end program;

```

## Verification

The [native process tests](../../../../tests/native/process/processrobustness.fpas)
drive the [subscription fixture](../../../../tests/native/process/signal_subscription.fpas).
They check request delivery, timeouts, exclusive ownership, cancellation and
restored default handling.

Source [Std.Process.Signals](../../../../src/fpas/std/process/signals.fpas).
