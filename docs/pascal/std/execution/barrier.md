# `Std.Execution.Barrier`

Import `Std.Execution.Barrier` to coordinate tasks with a one-shot `Latch` or a cyclic `Barrier`.
Both primitives use scheduler wakeups without idle polling.

## Latch

A `Latch` starts with a nonnegative count and opens permanently once that count reaches zero.

| Routine | Behavior |
| --- | --- |
| `OpenLatch(Count)` | Return a latch with `Count` remaining signals. Zero opens immediately. |
| `CountDown(L)` | Decrement the count if positive. Return `true` only for the call that opens `L`. |
| `IsOpen(L)` | Return `true` when `L` has reached zero. |
| `Remaining(L)` | Return the remaining signal count. |
| `Wait(L)` | Wait until `L` opens or closes before opening. |
| `WaitWithin(L, TimeoutMs)` | Wait at most `TimeoutMs` milliseconds on the monotonic clock. |
| `CloseLatch(L)` | Close `L` and wake waiters that are blocked before `L` opened. |

Cancelling or timing out a latch waiter removes only that waiter. It does not affect other waiters.

## Barrier

A `Barrier` synchronizes a fixed number of participants in repeating generations.
When the last participant arrives, all participants proceed and the generation advances by one.

| Routine | Behavior |
| --- | --- |
| `OpenBarrier(Parties)` | Return a barrier for `Parties` participants. |
| `ArriveAndWait(B)` | Arrive and wait for the current generation to complete. |
| `ArriveAndWaitWithin(B, TimeoutMs)` | Arrive and wait at most `TimeoutMs` milliseconds. |
| `BreakBarrier(B)` | Break `B` and wake waiting peers with `BarrierError.Broken`. |
| `CloseBarrier(B)` | Close `B` and wake waiting peers with `BarrierError.Closed`. |

`Arrival` contains `Generation` (zero-based) and `IsLeader`.
Exactly one participant per completed generation receives `IsLeader = true`.
`BarrierError` is `Closed`, `TimedOut`, or `Broken`.

If any waiting participant cancels or times out during a generation, the barrier breaks permanently.
All waiting peers wake immediately with `BarrierError.Broken`.
Later calls also return `BarrierError.Broken`.

## Example

```pascal run
program UseLatch;

uses Std.Console as Console;
uses Std.Execution.Barrier as Barrier;

begin
  const Gate: Barrier.Latch := Barrier.OpenLatch(2);
  discard Barrier.CountDown(Gate);
  const Opened: boolean := Barrier.CountDown(Gate);
  Console.WriteLn($"opened={Opened}");
end;

end program;

```

```text stdout
opened=true
```

## Verification

The [barrier tests](../../../../tests/fpas/std/execution/sync/barrier.fpas) check zero-count latches,
countdown wakeups, multi-generation cycles with a single leader per generation,
generation breakage on participant cancellation, and generation breakage on timeout.

Source [Std.Execution.Barrier](../../../../src/fpas/std/execution/barrier.fpas).
