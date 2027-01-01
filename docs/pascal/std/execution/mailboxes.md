# `Std.Execution.Mailboxes`

Import `Std.Execution.Mailboxes` to pass values between the tasks of a
[task scope](tasks.md). A mailbox is a bounded FIFO. Several tasks can send,
and several tasks can receive.

| Routine | Behavior |
| --- | --- |
| `Open(Capacity)` | Return an empty mailbox for at most `Capacity` values. |
| `Send(Box, Value)` | Wait for space and add `Value`. Return `Accepted`, or `Closed` after `Close`. |
| `Offer(Box, Value)` | Add `Value` if space is available. Return `Accepted`, `Full`, or `Closed`. |
| `Receive(Box, TimeoutMs)` | Wait at most `TimeoutMs` for the next value. Return `Received(Value)`, `TimedOut`, or `Closed`. |
| `Close(Box)` | Stop admission. Queued values stay available to receivers. |

`Admission` is `Accepted`, `Full`, or `Closed`. `Delivery` is
`Received(Value)`, `TimedOut`, or `Closed`.

## Rules

- Pass a positive `Capacity` to `Open`.
- Values must not own resources. Copies of a `Mailbox` share one queue.
- `Receive` with zero checks once and does not wait. `Closed` arrives only
  after the receivers drain the queued values.
- `Close` ends waiting sends with `Closed`. It also ends waiting receives
  once the mailbox is empty.
- Cancellation of a waiting task stops `Send` and `Receive`. The task unwinds
  and runs its cleanup.
- To coordinate changes to a collection, keep it in one [actor](actors.md).
  Send requests to the actor so that it applies one change at a time.
- There is no `Select`. An owner loop with several sources starts one task
  for each source. Each task sends to the owner mailbox.
- `Send` has no timeout. Use `Offer` and retry.
- Mailbox operations are host operations.
  [Parallel initializers](../../language/concurrency/parallel.md) reject them.

## Waiting and deadlocks

A waiting task parks and lets other tasks run. `Receive` waits for a value, a
close, or its timeout. Outside a task, `Receive` sleeps until its timeout.
Timeouts have a resolution of about 10 ms.

`Send` and [`Join`](tasks.md) block until another task acts. If every task of
the outermost scope blocks and no task can change that, the program stops with
the runtime diagnostic `Deadlock: every task waits in Send or Join`. A task
that waits in `Receive` or for I/O can still make progress, so it prevents
this diagnostic. `Send` on a full mailbox outside a task also stops the
program with a deadlock diagnostic.

## Example

```pascal
program SumMailbox;

uses Std.Console as Console;
uses Std.Execution.Mailboxes as Mailboxes;
uses Std.Execution.Tasks as Tasks;

type Fault = error
  Refused;
end error;

function Produce(Box: Mailboxes.Mailbox of [int64]): result of [int64, Fault];
begin
  for Value: int64 := 1 to 4 do
    discard Mailboxes.Send(Box, Value);
  end for;

  Mailboxes.Close(Box);
  return Ok(0);
end function;

function Sum(Within: Tasks.Scope; Box: Mailboxes.Mailbox of [int64]): result of [int64, Fault];
begin
  discard Tasks.Start(
    Within, function(): result of [int64, Fault];
    begin
      return Produce(Box);
    end function
  );
  var Total: int64 := 0;
  var Open: boolean := true;
  while Open do
    case Mailboxes.Receive(Box, 1000) of
      when Mailboxes.Delivery.Received(const Value: int64):
        Total := Total + Value;
      when Mailboxes.Delivery.TimedOut:
        null;
      when Mailboxes.Delivery.Closed:
        Open := false;
    end case;
  end while;

  return Ok(Total);
end function;

procedure Run();
begin
  const Box: Mailboxes.Mailbox of [int64] := Mailboxes.Open(2);
  if Tasks.Run(
    function(WithinScope: Tasks.Scope): result of [int64, Fault];
    begin
      return Sum(WithinScope, Box);
    end function, 1
  ) = Ok(10)
  then
    Console.WriteLn('10');
  end if;
end procedure;

begin
  Run();
end program;

```

The producer waits whenever two values are queued. The program prints `10`.

## Verification

The [mailbox contract fixture](../../../../tests/fpas/std/execution/mailboxes.fpas)
covers FIFO order, `Full`, timeouts inside and outside a task, a bounded
stream, close while a task waits in `Receive` or `Send`, and cancellation of a
task that waits in `Send`. The
[deadlock fixture](../../../../tests/fpas/std/execution/mailboxes-deadlock.fpas)
checks the deadlock diagnostic for tasks and independent threads.
The sender can block before or after the thread that waits for it. The
[native runtime tests](../../../../tests/native/runtime/runtime.fpas) run
both fixtures.

Source [Std.Execution.Mailboxes](../../../../src/fpas/std/execution/mailboxes.fpas).
[Native mailboxes](../../program-structure/runtime/native-execution.md#native-mailboxes)
describe the runtime.
