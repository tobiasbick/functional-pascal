# `Std.Execution.Threads`

Import `Std.Execution.Threads` to run work on explicit OS threads inside a bounded thread group.
Use it when the calling thread waits in a blocking C call (such as a GUI window loop) or when child operations must run on their own OS threads.

| Routine | Behavior |
| --- | --- |
| `Run(Body, Limit)` | Run `Body` on the calling thread and admit each started child on its own OS thread. At most `Limit` child threads run at once. |
| `Start(Within, Work, Settings)` | Start `Work` on an OS thread in `Within` with `Options` (`Name`). Return its `Handle of (A, E)`. |
| `Name(Thread)` | Return the configured label of `Thread`. |
| `Poll(Thread)` | Return `Pending`, `Running`, `Finished(Outcome)`, or `Cancelled` without waiting. |
| `Join(Thread)` | Wait until `Thread` stops. Return `Some(Outcome)` or `None` after cancellation. |
| `Cancel(Thread)` | Request cancellation of `Thread` without waiting for cleanup. |
| `TaskScope(Within)` | Return the underlying [`Tasks.Scope`](tasks.md) for libraries such as [`Std.Execution.Actors`](actors.md) or [`Std.Ui.Mvu.Runner`](../ui/mvu/runner.md). |

## Rules

- Pass a positive `Limit` to `Run`. Run `Threads.Run` outside other task scopes.
- Returning from `Body` cancels unfinished child threads and waits for their cleanup.
- The default runtime supports `Threads.Run` in `fpas debug` and `fpas profile`. A custom runtime build rejects it.
- Results and errors must be non-owning values. Acquire file, socket, or process handles inside the thread routine.

## Example

```pascal
program RunThreads;

uses Std.Console as Console;
uses Std.Execution.Threads as Threads;
uses Std.Text.Format as Format;

type Fault = error
  Failed;
end error;

function Compute(Within: Threads.Scope): result of (int64, Fault);
begin
  const Worker: Threads.Handle of (int64, Fault) := Threads.Start(
    Within,
    function(): result of (int64, Fault) begin
      return Ok(42);
    end function,
    Threads.Options(Name := 'worker')
  );
  case Threads.Join(Worker) of
    when Some(Ok(const Value: int64)):
      return Ok(Value);
    when Some(Error(const Problem: Fault)):
      return Error(Problem);
    when None:
      return Error(Fault.Failed);
  end case;
end function;

procedure Main();
begin
  case Threads.Run(Compute, 2) of
    when Ok(const Value: int64):
      Console.WriteLn(Format.Int64(Value, Format.Radix.Decimal));
    when Error(_):
      Console.WriteLn('failed');
  end case;
end procedure;

begin
  Main();
end;

end program;

```

The program starts a named OS thread, joins its result, and prints `42`.

## Verification

The [threads contract fixture](../../../../tests/fpas/std/execution/threads.fpas) verifies `Run`, `Start`, `Name`, `Join`, `Cancel`, and `Poll`.
It also checks array snapshots and FIFO delivery when a worker fills, wraps, and closes a mailbox.
It checks how a blocked sender responds when the receiver frees a slot, closes the mailbox or cancels the sender.
The [independent task fixture](../../../../tests/native/ffi/independent_tasks.fpas) and [independent scaling fixture](../../../../tests/native/ffi/independent_scaling.fpas) verify C-call concurrency, debugging, and profiling.

Source [Std.Execution.Threads](../../../../src/fpas/std/execution/threads.fpas).
