# Game host

Use `Std.Game.Host` to drive a [game session](../game.md) from one owner thread.
The host accepts commands, collects deferred actions and returns a batch of committed effects.
It can run without a window or sound device. For a native event loop, use [`Std.Game.Desktop`](desktop.md).

## Open a host

1. Start a game with `Game.Start`. Choose the model, action, effect and frame types.
2. Enter [`Threads.Run`](../execution/threads.md) once. Include one slot per simultaneous game job in the thread limit.
   If you open an [audio session](../audio/session.md), reserve one more slot for output and one per file decoder.
3. On the owner thread, call `Host.Open(Within, Initial, Limit, Wake)`.
   Pass the thread scope, game session, game job limit from 1 through 256 and an optional wake procedure.
4. Send commands and call `Host.Pump(var State, SampleNs)` on the owner thread.
   Read the committed session with `State.Snapshot()`. A snapshot excludes workers and devices.
5. Call `Host.Close(var State)` on every exit path before you release the devices or leave the scope.
   It stops admission, cancels remaining jobs and joins the workers. You can call it again.

The host uses an [MVU session](../ui/mvu.md) and a [runner](../ui/mvu/runner.md) in the same scope.
Treat the host as a single owner. Copy a simulation snapshot for comparison or replay.

## Capture a checkpoint

Use `State.Capture()` to obtain a [checkpoint](../game.md#save-a-step) with the explicit application pause.
Window suspension does not change this flag.
The host returns `None` while a required worker or its report is outstanding.
Keep servicing the host until it accepts the report or settles a cancellation.

The checkpoint holds simulation actions. It excludes host commands, pending animation frames, jobs and device handles.
When you reopen a turn-based game, schedule the explicit steps for the pending actions.
The [island missions](missions-save.md) create a new host and effect cursor for each run.

## Send commands

Call `Host.Send(var State, Request)` with a `Host.Command` of the action type.
A successful call returns `Ok(true)`. An accepted step runs on a subsequent pump.

| Command | Result |
| --- | --- |
| `Input(Item)` | Queue a [game action](../game.md#queue-input) at its target step and sequence number. |
| `Step` | Request one explicit update with live effects. |
| `Animate(DurationNs, IntervalNs)` | Commit one turn and display the move at scheduled intervals. |
| `Skip` | Finish the current move immediately. If the first order is still pending, omit its animation. |
| `Replay` | Request one historical update with the same model and effect rules. |
| `Pause(Active)` | Set the application pause. Keep pending commands, inputs and partial time. |
| `Suspend(Active)` | Suspend or restore the drawable surface independently of the application pause. |
| `Redraw` | Request a frame on the next visible pass. Repeated requests share one frame. |
| `FrameAt(AtNs)` | Request a frame at an absolute monotonic time in nanoseconds. The earliest pending request wins. |
| `Defer(Id, Sequence, Compute)` | Run `Compute()` on a worker. Queue the result for the next step at `Sequence`. A new job with the same ID replaces the previous one. |
| `Cancel(Id)` | Invalidate the job and any report the owner has yet to accept. |
| `Close` | Stop admission. `State.IsOpen()` becomes false. The owner still calls `Host.Close`. |

Send `Suspend(true)` when the window loses its drawable surface and `Suspend(false)` when it returns.
Suspension prevents drawing and preserves the application pause. Restoration requests a frame.
Both pause and suspension preserve the time credit and reset the clock baseline when the effective pause changes.

## Animate a turn

Use `Host.Command.Animate(240000000, 16000000)` for a 240 ms move with a display sample every 16 ms.
Both values must be positive. The session must use `Game.Mode.TurnBased`.
The first pump that can process the order commits one step and delivers its effects.
The model already contains the destination and the remaining movement points.

Call `State.Describe()` to read the interpolated view. Its initial weight is zero.
Between deadlines, an extra redraw reuses the last scheduled fraction.
If several deadlines pass, the host goes directly to the latest sample.
At the end, the view shows the committed destination with weight one.
The last interval can be shorter than the others.

`State.Animating()` stays true during the move. Pause and suspension retain elapsed display time.
The next step waits until the move ends. Send `Host.Command.Skip` to finish early.
Neither sampling nor skipping runs another update or emits the effects again.
After the final frame, an idle turn waits for an event.

## Read a pass

Supply a [monotonic nanosecond reading](../time.md) to `Host.Pump`.
For a turn with no timed frame requests, you can pass zero.
A successful call returns a `Host.Pass` with these fields.

| Field | Meaning |
| --- | --- |
| `Steps` | Number of committed updates. A pass handles at most one explicit step or the configured number of timed ticks. |
| `Queued` | Actions waiting after the owner collects worker reports and before it runs the update. |
| `UpdateNs` | Owner time in nanoseconds for the simulation pass. Idle passes and unavailable readings give zero. |
| `Effects`, `Historical` | Ordered values from these commits and the replay flag for this batch. |
| `Draw` | A frame is due. Call `State.Describe()` to include the current turn animation. |
| `DeadlineNs` | Earliest absolute time to pump again. `None` lets the owner wait for an event. |
| `Waiting` | At least one required action is outstanding. The owner can still process input and draw. |
| `Debt`, `Overloaded` | Whole ticks left and the persistent overload flag from a timed update. |

Explicit steps run in request order. They take priority over the clock.
A real-time host requests another pass after a manual step to establish the next clock baseline.
An overdue tick or another queued step gives an immediate deadline.
An idle turn has no deadline. A frame request can wake a paused game without advancing it.

## Receive worker results

Give each required job a nonempty ID and a nonnegative sequence number.
Reserve a different sequence number for each local or deferred action on the same step.
The owner waits at the step boundary until all required jobs finish or the application cancels them.
The simulation orders their actions by sequence number, independently of completion order.

A worker runs the optional `Wake` procedure after it queues a report.
Use it only to signal the owner. For example, send a [window wake](../ui/window.md) with a borrowed wake token.
Do not pass the session, renderer or device owner to the worker.
Without a window, call `Host.Wait(var State, TimeoutMs)` after a pass reports `Waiting`.
It returns true when a report is ready. Pump again to accept it.

## Consume effects once

Keep one `Host.Cursor` per live destination and session.
Call `Host.TakeLive(var Cursor, Pass)` after each successful pump, including historical passes.
It advances the cursor before you attempt I/O. It returns only new live effects in step and sequence order.
A repeated batch, redraw or failed sound cannot replay a consumed effect.
For a headless comparison, read all values directly from `Pass.Effects`.

This example replays the first step, delivers the second step and redraws.
Only the second step reaches the console.

```pascal run
program Echo;

uses Std.Console as Console;
uses Std.Execution.Threads as Threads;
uses Std.Game as Game;
uses Std.Game.Host as Host;

type Turn = Host.Command of [string];

type Batch = Host.Pass of [string];

function Update(Model: int64; Tick: Game.Tick of [string]): Game.Transition of [int64, string];
begin
  return Game.Transition(Model := Model + 1, Effects := ['step']);
end function;

function View(Previous: int64; Current: int64; Fraction: float64): int64;
begin
  return Current;
end function;

function Run(Within: Threads.Scope): result of [int64, Host.HostError];
begin
  const Initial: Game.Session of [int64, string, string, int64] := Game.Start(
    0, Update, View, Game.Options(Mode := Game.Mode.TurnBased)
  ).Unwrap();
  var State: Host.Session of [int64, string, string, int64] := Host.Open(Within, Initial, 1, None);
  var Cursor: Host.Cursor := Host.Cursor();
  for Request: Turn in [Turn.Replay, Turn.Step, Turn.Redraw] do
    discard Host.Send(var State, Request).Unwrap();
    const Pass: Batch := Host.Pump(var State, 0).Unwrap();
    for Item: Game.Effect of [string] in Host.TakeLive(var Cursor, Pass) do
      Console.WriteLn($'{Item.Step}/{Item.Sequence} {Item.Value}');
    end for;
  end for;

  Host.Close(var State);
  return Ok(Game.Describe(State.Snapshot()));
end function;

begin
  Console.WriteLn(Threads.Run(Run, 1).Unwrap());
end program;

```

```text stdout
2/0 step
2
```

## Handle errors

| `Host.HostError` | Action |
| --- | --- |
| `Closed` | Stop sending commands and finish cleanup. |
| `Rejected(Reason)` | Inspect the [admission result](../game.md#queue-input). A worker result can also fail admission during a pump. |
| `InvalidWork` | Supply a nonempty ID and a nonnegative sequence number. |
| `InvalidAnimation` | Use a turn-based session and positive nanosecond values for the duration and interval. |
| `Busy` | Wait for a slot, cancel a job or replace an existing ID. |
| `Simulation(Cause)` | Check the [game error](../game.md#handle-errors) before continuing. |

[Host source](../../../../src/fpas/std/game/host.fpas) · [Frame scheduling](../../../../src/fpas/std/game/loop/host/schedule.fpas) · [Turn timeline](../../../../src/fpas/std/game/loop/host/turns.fpas) · [Tests](testing.md) · [Night Mail](courier.md)
