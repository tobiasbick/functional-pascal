# `Std.Test.Simulation`

`Std.Test.Simulation` provides deterministic in-memory models for time, randomness, files,
paired streams, and cooperative scheduling. Use it to reproduce timing, crash-recovery,
backpressure, and interleaving bugs without sleeping or mutating host state.

## Modeled services

| Service | Core types | Key routines | Live adapter |
| --- | --- | --- | --- |
| Clock | `SimClock`, `TimerEntry`, `ClockCell`, `ClockOps`, `ClockError` | `NewClock`, `NowWallNs`, `NowMonotonicNs`, `SetWallNs`, `ScheduleTimer`, `CancelTimer`, `NextDeadlineNs`, `PendingTimerCount`, `AdvanceBy`, `AdvanceToNextTimer`, `NewClockCell`, `CellClockOps` | `LiveClockOps` (`Std.Time`, `Std.Execution.Timers`) |
| Random | `SimRandom`, `RandomOps`, `RandomError` | `NewRandom`, `SetUnavailable`, `NextUInt64`, `NextBytes`, `RemainingChoices`, `RemainingBytes` | `LiveRandomOps` (`Std.Crypto.Random`) |
| Files | `SimFiles`, `FileFaults`, `SimFileError`, `FileOps` | `NewFiles`, `SetFaults`, `CreateDir`, `OpenWrite`, `OpenRead`, `Write`, `Read`, `Sync`, `SyncAll`, `Close`, `Rename`, `Delete`, `Exists`, `ReadVisible`, `ReadDurable`, `Restart`, `GetTrace`, `RejectHostCall` | `LiveFileOps` (`Std.Io.Fs.File`, `Std.Io.Fs.Directory`) |
| Network | `SimNetwork`, `LinkPolicy`, `NetError` | `NewPair`, `Send`, `DeliverDue`, `NextDeliveryNs`, `ScheduleReset`, `Receive`, `ShutdownWrite`, `ResetConnection` | None |
| Scheduler | `SimScheduler`, `SimConfig`, `SimOutcome`, `ActionResult`, `ScheduleDecision`, `SimResult` | `NewScheduler`, `AddAction`, `CancelAction`, `WakeEvent`, `AdvanceWallNs`, `Run` | None |

`SimClock` keeps the wall clock and monotonic clock independent. `SetWallNs` can roll the wall
clock backward without changing the monotonic clock. Timer additions and clock advances saturate
at the maximum `uint64` value and `int64` wall-clock bound. `AdvanceBy` and `AdvanceToNextTimer`
fire timers in `(DeadlineNs, Id)` order without sleeping.

`SimFiles` keeps visible state separate from durable state. Writes, renames, and deletes change
only the visible state until `Sync` or `SyncAll` copies them into the durable state. `Restart`
closes all open handles and replaces the visible state with the durable state. Both `SimFiles`
and `LiveFileOps` normalize slash separators and reject empty paths, NUL bytes, leading slashes,
drive prefixes, and `..` segments with `SimFileError.PathEscape`.

`SimNetwork` connects endpoint `0` and endpoint `1`. `Send` fragments payloads into
`MaxChunkBytes` packets when positive and enforces `QueueCapacity` across queued and in-flight
bytes. `Receive` delivers packets due at or before `NowNs` in `(DeliverAtNs, SeqId)` order. After
`ShutdownWrite`, the peer reads pending data and then observes `Ok([])` as EOF.

`SimScheduler` executes one ready action per step and records every choice in `SimResult.Trace`.
When no action is ready and a pending timer fits inside `MaxVirtualTimeNs`, `Run` jumps directly
to the earliest deadline without sleeping.

## Fault injection

| Service | Fault control | Behavior |
| --- | --- | --- |
| Clock | `SetWallNs` | Sets wall time directly, including backward jumps, without moving monotonic time. |
| Random | `SetUnavailable` | Returns `RandomError.Unavailable` from `NextUInt64` and `NextBytes`. |
| Random | Exhausted inputs or negative count | Returns `RandomError.Exhausted`. |
| Files | `FileFaults.PartialWriteLimit` | Caps each `Write` call when greater than zero and returns the written count. |
| Files | `FileFaults.DiskFull` | Fails `Write` with `SimFileError.DiskFull`. |
| Files | `FileFaults.FailNextRename` | Fails the next `Rename` with `SimFileError.RenameFailed`, then clears the flag. |
| Files | `FileFaults.FailNextSync` | Fails the next `Sync` or `SyncAll` with `SimFileError.SyncFailed`, then clears the flag. |
| Files | `Restart` | Closes open handles and discards unsynced visible changes. |
| Files | `RejectHostCall` | Returns `SimFileError.UnsupportedHostCall`. |
| Network | `LinkPolicy.QueueCapacity` | Returns `NetError.WouldBlock` when pending bytes exceed capacity. |
| Network | `LinkPolicy.MaxChunkBytes` | Splits each `Send` into chunks of at most this size. |
| Network | `LinkPolicy.BaseDelayNs` | Delays delivery by the configured virtual nanoseconds. |
| Network | `ScheduleReset` / `ResetConnection` | Drops queued and in-flight data and fails reads and writes with `NetError.Reset`. |
| Network | Receive deadline | Returns `NetError.TimedOut` when `NowNs >= DeadlineNs` and no data is ready. |
| Scheduler | `MaxSteps` | Stops with `SimOutcome.StepBudgetExhausted` when ready work exceeds the budget. |
| Scheduler | `MaxVirtualTimeNs` | Stops with `SimOutcome.TimeBudgetExhausted` when the next timer exceeds the budget. |
| Scheduler | `ActionResult.Fail` / `Unsupported` | Stops immediately with `AssertionFailed` or `UnsupportedHostCall`. |

## Model limits

The simulation models do not replace host integration tests. You must test these real behaviors
separately:

- Native OS thread and task scheduling, preemption, and memory ordering across CPU cores.
- OS filesystem locking, permissions, symbolic links, page-cache behavior, and hardware durability.
- Real TCP framing, kernel socket buffers, packet loss, fragmentation, and OS timeout timing.

`SimFiles` models a flat relative path namespace inside a single root and does not emulate hard
links, symbolic links, or concurrent process locks. `SimNetwork` models one ordered bidirectional
pair without packet reordering or silent corruption.

## Example

The example rolls the wall clock backward, fires two equal-deadline timers in FIFO order, and
discards an unsynced rename during a simulated restart.

```pascal run
program SimExample;

uses Std.Console as Console;
uses Std.Test.Simulation as Sim;

begin
  var Clock: Sim.SimClock := Sim.NewClock(1000, 0);
  discard Sim.ScheduleTimer(var Clock, 50);
  discard Sim.ScheduleTimer(var Clock, 50);
  Sim.SetWallNs(var Clock, 500);
  const Fired: array of int64 := Sim.AdvanceToNextTimer(var Clock);
  Console.WriteLn(
    $"mono={Sim.NowMonotonicNs(Clock)} wall={Sim.NowWallNs(Clock)} fired={Fired[0]},{Fired[1]}"
  );

  var Files: Sim.SimFiles := Sim.NewFiles();
  discard Sim.CreateDir(var Files, 'store');
  const Handle: int64 := Sim.OpenWrite(var Files, 'store/state.bin', true).Unwrap();
  discard Sim.Write(var Files, Handle, [1, 2, 3]);
  discard Sim.Sync(var Files, Handle);
  discard Sim.Close(var Files, Handle);
  discard Sim.Rename(var Files, 'store/state.bin', 'store/next.bin');
  Sim.Restart(var Files);
  Console.WriteLn(
    $"state={Sim.Exists(Files, 'store/state.bin')} next={Sim.Exists(Files, 'store/next.bin')}"
  );
end;

end program;

```

```text stdout
mono=50 wall=550 fired=0,1
state=true next=false
```

## Sources and tests

- [Std.Test.Simulation](../../../../src/fpas/std/test/simulation.fpas)
- [Std.Test.Simulation.Clock](../../../../src/fpas/std/test/simulation/clock.fpas)
- [Std.Test.Simulation.Random](../../../../src/fpas/std/test/simulation/random.fpas)
- [Std.Test.Simulation.Files](../../../../src/fpas/std/test/simulation/files.fpas)
- [Std.Test.Simulation.Network](../../../../src/fpas/std/test/simulation/network.fpas)
- [Std.Test.Simulation.Scheduler](../../../../src/fpas/std/test/simulation/scheduler.fpas)
- [Simulation tests](../../../../tests/fpas/std/testing/simulation.fpas)
- [Property and simulation tests for standard library units](../../../../tests/fpas/std/testing/earlierphases.fpas)
