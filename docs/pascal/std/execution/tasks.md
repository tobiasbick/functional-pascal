# `Std.Execution.Tasks`

Import `Std.Execution.Tasks` to start functions while other code runs, cancel
tasks, and observe their outcomes. A task scope owns each task it starts
and waits for cleanup before it returns.

| Routine | Behavior |
| --- | --- |
| `Run(Body, Limit)` | Call `Body(Scope)` in a new scope and return its result. |
| `Start(Scope, Work)` | Start a function of type `function(): result of (A, E)` in the scope and return its handle. |
| `Cancel(Task)` | Request cancellation and return before the task finishes its cleanup. |
| `Poll(Task)` | Return the `Status` of the task without waiting. |
| `Join(Task)` | Wait until the task stops. Return `Some` with its outcome, or `None` after cancellation. |
| `WaitAny(Sources, TimeoutMs)` | Wait for the first ready `WaitSource` under one shared deadline. |
| `Race(Scope, Work)` | Start all functions in `Work`, return the first finished outcome, and cancel and join siblings. |

`Status` is `Pending`, `Running`, `Finished(Outcome)`, or `Cancelled`.
`WaitOutcome` is `Ready(Index)`, `TimedOut`, or `Empty`.
`RaceOutcome` is `Finished(Index, Outcome)`, `AllCancelled`, or `Empty`.

## Combinators

### `WaitAny`

Pass an array of `WaitSource` records and a timeout in milliseconds on the monotonic clock.
Each `WaitSource` provides `PollReady`, `Register(Notify, Token)`, and an idempotent `Unregister(Token)`.

- `WaitAny` checks all sources in ascending index order before registering.
- If multiple sources are ready together, the lowest index wins.
- `WaitAny` removes every registration before returning, including on timeout or task cancellation.
- An empty array returns `WaitOutcome.Empty`.

### `Race`

Pass a live `Tasks.Scope` and an array of zero-argument functions returning `result of (A, E)`.

- `Race` starts every task in `Tasks` and waits for the first `Status.Finished` outcome (`Ok` or `Error`).
- If multiple tasks finish together, the lowest index wins.
- Before returning, `Race` requests cancellation of all siblings and joins every started task.
- If every task cancels before returning an outcome, `Race` returns `RaceOutcome.AllCancelled`.
- An empty array returns `RaceOutcome.Empty`.

## Independent scopes

Use [`Std.Execution.Threads.Run`](threads.md) when the body must keep its OS
thread, such as a native GUI event loop or blocking C calls. Pass
`Threads.TaskScope(Within)` to libraries that expect a `Tasks.Scope`.

## Bounded batches

`Tasks.RunBatch(Work, Limit)` runs a fixed array of zero-argument functions
that return `result of (A, E)`. Pass a positive `int64` limit.

`Tasks.MapBounded(Inputs, Limit, Operation)` runs one operation per input and returns `result of (array of A, E)`.
The operation takes one input and returns `result of (A, E)`. Pass a positive `int64` limit.
A successful batch returns values in input order. Empty input returns an empty array without calling the operation.

Use a separate limit for files and for child processes. Each limit bounds active operations in that call, independently of the CPU budget. Inputs, successes, and errors must be non-owning values. Acquire file or process handles inside the operation.
An expected error stops admission and requests cancellation of active siblings. The group waits for cleanup. Completed file writes stay visible.
A runtime fault cancels the group and reports a runtime diagnostic.

- Read a list of paths with `Tasks.MapBounded(Paths, FileLimit, File.ReadBytes)`.
- For writes, assign one distinct destination to each input. Use [`OpenWrite` with `CreateNew`](../io/fs/file.md) to create a file exclusively. The OS rejects a second creation through an alias. To publish only a completed file, write to a [temporary file](../io/fs/temp.md) and call `Temp.Publish`.
- For child commands, let the operation call [`Child.Run`](../process/child.md) with its argument list, timeout, and output limit. Inspect the returned exit status for each command.
- Write shared output and update a terminal from one task after collecting the results.

The [batch fixture](../../../../tests/fpas/std/execution/bounded-io.fpas) reads and writes files and runs two children that wait for each other.

## Scope rules

- Pass a positive `Limit` to `Run`. At most `Limit` started tasks run at
  once. The body does not count against the limit. A task above the limit
  stays `Pending` in start order.
- A top-level `Run` scope can run tasks on multiple CPUs within the
  [default CPU budget](../../program-structure/runtime/native-execution.md#native-scheduling).
- `Running` means that the scope admitted the task. An admitted task that
  is cancelled before its first step runs no code.
- An expected error of a started task stays in its handle. It does not stop
  the scope.
- When the body returns, the scope cancels unfinished tasks and waits for
  their cleanup. Then the scope returns the result of the body. An expected
  error of the body ends the scope with that error.
- A runtime fault in any task cancels the scope and produces a diagnostic.
- `Start` in a scope that is ending records the task as cancelled.
- `Cancel` leaves a stopped task unchanged. A pending task never starts. A
  running task stops at its next cancellation check.
- `Join` blocks the waiting task. Cancelling that task unwinds it and runs
  its cleanup. A task cannot join itself. If no task can progress, the
  runtime reports a [deadlock](mailboxes.md#waiting-and-deadlocks).

Scopes and handles are valid only while their scope runs and only in tasks
that the scope encloses. Use after that produces a runtime diagnostic.

## Resources

Success and error types must not own resources. Pass an address or path to the task.
Acquire the resource inside the task with `using const`.

The body of `Run` is [nonescaping](../../language/functions/closures.md#callback-lifetimes).
An anonymous function passed directly to `Run` can borrow a live resource from the caller.
The callbacks of `Start` and `MapBounded` are `escaping`. Capturing that resource fails with `FP3064`.
If the resource supports sharing, capture a channel and keep the owner alive until the tasks finish.

## Cancellation during I/O

Call `Cancel` to request cancellation. Use `Join` or leave the scope to wait for cleanup.
If the task already finished, `Join` returns its result. If cancellation stops it, `Join` returns `None`.
A timeout is an operation result. It does not cancel the task.

- Socket and pipe waits stop on cancellation. The runtime drains pending native operations before releasing their buffers.
- A blocking file call can delay cleanup until the OS returns. A system DNS lookup can finish after the task stops.
- Bytes already read can be lost to the caller. Writes can remain visible even if the task returns no result.
  Check application state before retrying. When a transfer reports partial progress, resume at the reported offset.

See [I/O lifetime](../../program-structure/runtime/native-execution.md#io-lifetime) for the platform rules.

## Example

```pascal run
program SumTasks;

uses Std.Console as Console;
uses Std.Execution.Tasks as Tasks;

type Fault = error
  Refused;
end error;

function Square(Value: int64): function(): result of (int64, Fault);
  function Execute(): result of (int64, Fault);
  begin
    return Ok(Value * Value);
  end function;

begin
  return Execute;
end function;

function Sum(Within: Tasks.Scope): result of (int64, Fault);
begin
  const First: Tasks.Handle of (int64, Fault) := Tasks.Start(Within, Square(3));
  const Second: Tasks.Handle of (int64, Fault) := Tasks.Start(Within, Square(4));
  var Total: int64 := 0;
  for Task: Tasks.Handle of (int64, Fault) in [First, Second] do
    case Tasks.Join(Task) of
      when Some(const Outcome: result of (int64, Fault)):
        Total := Total + try Outcome;
      when None:
        null;
    end case;
  end for;

  return Ok(Total);
end function;

begin
  if Tasks.Run(Sum, 2) = Ok(25) then
    Console.WriteLn('25');
  end if;
end;

end program;

```

The two tasks return 9 and 16. The program prints their sum.

```text stdout
25
```

## Verification

The [task contract fixture](../../../../tests/fpas/std/execution/tasks.fpas)
covers joins, an expected error in a handle, a table that grows, a pending
task above the limit, cancellation with cleanup, and scope exit with a
running task. It runs all scopes before the caller releases its temporary
directory. The [ended scope fixture](../../../../tests/fpas/std/execution/tasks-ended.fpas)
checks the diagnostic for a handle used after its scope ends. The
[native runtime tests](../../../../tests/native/runtime/runtime.fpas) run
both fixtures.

The [independent task fixture](../../../../tests/native/ffi/independent_tasks.fpas)
uses a [C test routine](../../../../tests/bootstrap/foreign/fixture.c) that waits
for a file while an FPAS task writes it. The call checks the managed string
argument after the wait and returns a floating-point value. The
[foreign fixture tests](../../../../tests/native/ffi/foreign.fpas) run the
program with ARC stress enabled, under the debugger, and under
the profiler. The fixture also checks that scope exit waits for a cancelled
task's resource cleanup.

The [independent scaling fixture](../../../../tests/native/ffi/independent_scaling.fpas)
checks that a child blocked in C leaves other children runnable. It checks
thread identities for nested task scopes and batches when the CPU budget
permits parallel execution.

The [combinator tests](../../../../tests/fpas/std/execution/sync/combinators.fpas)
cover `WaitAny` tie rules, shared deadlines, registration cleanup, and `Race`
success, expected error, pending sibling cancellation, and simultaneous completion.

Source [Std.Execution.Tasks](../../../../src/fpas/std/execution/tasks.fpas) and
[Std.Execution.Tasks.Combinators](../../../../src/fpas/std/execution/tasks/combinators.fpas).
[Native task scopes](../../program-structure/runtime/native-execution.md#native-task-scopes)
describe the runtime.
