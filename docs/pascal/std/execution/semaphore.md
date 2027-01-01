# `Std.Execution.Semaphore`

Import `Std.Execution.Semaphore` to bound concurrent access with counted permits.
Admission uses strict head-of-line FIFO order so large requests do not starve behind smaller requests.

| Routine | Behavior |
| --- | --- |
| `Open(InitialCapacity)` | Return a new semaphore with `InitialCapacity` available permits. |
| `Capacity(S)` | Return the total permit capacity of `S`. |
| `Available(S)` | Return a snapshot of currently available permits. |
| `TryAcquire(S, Permits)` | Acquire `Permits` without waiting. Return `Ok(Some(Permit))` or `Ok(None)`. |
| `Acquire(S, Permits)` | Wait in FIFO order until `Permits` can be granted or `S` closes. |
| `AcquireWithin(S, Permits, TimeoutMs)` | Wait at most `TimeoutMs` milliseconds on the monotonic clock. |
| `Close(S)` | Close `S` and wake all queued waiters with `SemaphoreError.Closed`. |

`SemaphoreError` is `InvalidCount`, `ExceedsCapacity`, `Closed`, or `TimedOut`.

## Rules

- Pass a positive `InitialCapacity` to `Open`.
- Pass a positive `Permits` count that does not exceed capacity.
  Otherwise the call returns `InvalidCount` or `ExceedsCapacity`.
- Bind every returned `Permit` with `using const`.
  It returns all `Count` permits exactly once on normal exit, errors, or task cancellation.
- A smaller request cannot bypass an earlier queued request, even if enough permits are free.
- Cancelling or timing out the first queued request removes it and immediately advances eligible waiters behind it.
- `Acquire` uses scheduler wakeups without idle polling and preserves task cancellation and [deadlock diagnostics](mailboxes.md#waiting-and-deadlocks).
- `Close` leaves existing `Permit` handles valid so their release returns their counts cleanly.
- Copies of a `Semaphore` share the same permit pool.

## Example

```pascal run
program UseSemaphore;

uses Std.Console as Console;
uses Std.Execution.Semaphore as Semaphore;

begin
  const Pool: Semaphore.Semaphore := Semaphore.Open(3);
  using const Permits: Semaphore.Permit := Semaphore.Acquire(Pool, 2).Unwrap();
  Console.WriteLn($'left={Semaphore.Available(Pool)}');
end;

end program;

```

```text stdout
left=1
```

## Verification

The [semaphore tests](../../../../tests/fpas/std/execution/sync/semaphore.fpas) check bounds validation,
FIFO head-of-line fairness, cancellation of the first queued request advancing the next eligible waiter,
repeated timeouts, and `Close` with one worker and four workers.

Source [Std.Execution.Semaphore](../../../../src/fpas/std/execution/semaphore.fpas).
