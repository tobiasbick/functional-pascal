# `Std.Execution.Mutex`

Import `Std.Execution.Mutex` to give one [task](tasks.md) exclusive access to shared state.
A mutex uses strict FIFO admission and does not allow re-entry.

| Routine | Behavior |
| --- | --- |
| `Open()` | Return a new unlocked `Mutex`. |
| `TryLock(M)` | Acquire `M` without waiting. Return `Ok(Some(Guard))`, `Ok(None)`, or `Error(MutexError.Closed)`. |
| `Lock(M)` | Wait in FIFO order until `M` is acquired or closed. |
| `LockWithin(M, TimeoutMs)` | Wait at most `TimeoutMs` milliseconds on the monotonic clock. |
| `Close(M)` | Close `M` and wake all queued waiters with `MutexError.Closed`. |

`MutexError` is `Closed` or `TimedOut`.

## Ownership and cancellation

Bind every returned `Guard` with `using const`.
The guard releases ownership exactly once on normal exit, early return, error propagation, or task cancellation.

- `TryLock` returns `Ok(None)` when another task holds `M` or when earlier waiters are queued.
- `Lock` is non-reentrant. Calling `Lock` while holding a `Guard` for the same mutex deadlocks.
  The runtime reports the [deadlock diagnostic](mailboxes.md#waiting-and-deadlocks) when every task waits on a lock or mailbox send.
- `LockWithin` with zero checks once without queueing and returns `Error(MutexError.TimedOut)` if unavailable.
- Cancelling or timing out a queued waiter removes its registration immediately.
  If ownership was already handed off to that waiter before cleanup ran, cleanup forwards ownership to the next waiter.
- `Close` leaves an existing `Guard` valid until that guard releases.
- Copies of a `Mutex` share the same lock state.

## Example

```pascal run
program UseMutex;

uses Std.Console as Console;
uses Std.Execution.Atomics as Atomics;
uses Std.Execution.Mutex as Mutex;
uses Std.Execution.Tasks as Tasks;

type Fault = error
  Failed;
end error;

function Increment(Lock: Mutex.Mutex; Count: Atomics.I64): result of [int64, Fault];
begin
  using const Guard: Mutex.Guard := Mutex.Lock(Lock).Unwrap();
  return Ok(Atomics.FetchAddI64(Count, 1) + 1);
end function;

function Run(Scope: Tasks.Scope): result of [int64, Fault];
begin
  const Lock: Mutex.Mutex := Mutex.Open();
  const Count: Atomics.I64 := Atomics.NewI64(0);
  const First: Tasks.Handle of [int64, Fault] := Tasks.Start(
    Scope, function(): result of [int64, Fault];
    begin
      return Increment(Lock, Count);
    end function
  );
  const Second: Tasks.Handle of [int64, Fault] := Tasks.Start(
    Scope, function(): result of [int64, Fault];
    begin
      return Increment(Lock, Count);
    end function
  );
  discard Tasks.Join(First);
  discard Tasks.Join(Second);
  return Ok(Atomics.LoadI64(Count));
end function;

begin
  Console.WriteLn($'count={Tasks.Run(Run, 2).Unwrap()}');
end program;

```

```text stdout
count=2
```

## Verification

The [mutex tests](../../../../tests/fpas/std/execution/sync/mutex.fpas) check mutual exclusion,
cancellation before acquisition, cancellation after acquisition with exactly one release,
repeated timeouts, and `Close` with one worker and four workers.

Source [Std.Execution.Mutex](../../../../src/fpas/std/execution/mutex.fpas).
