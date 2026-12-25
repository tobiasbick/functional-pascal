# Game sessions

Use `Std.Game` to run a fixed-rate simulation or process explicit turns.
A session holds the model, input queue, held keys and simulation time.
The same update runs with a window or in a headless replay.
Use [`Std.Game.Host`](game/host.md) for deferred actions, deadlines and one-time effects.
Use [`Std.Game.Desktop`](game/desktop.md) to run the session with a native window, sprites and optional sound.
Build a [scene](game/scene2d.md) with a [camera](game/camera2d.md) and [sprite animation](game/animation.md).
Try the complete loop in [Night Mail](game/courier.md).
Use [`Std.Game.Physics2D`](game/physics2d.md) to move a body and resolve contacts on the [delivery route](game/jump.md).
Use [`Std.Game.Tilemap`](game/tilemap.md) to store terrain and objects on square or hexagonal cells.
[Lantern Isles](game/isles.md) switches projections and places a workshop across four regions.
Use [`Std.Game.Navigation`](game/navigation.md) to find routes, show reachable cells and [move a traveler](game/travel.md).
Use [`Std.Game.Ui`](game/ui.md) to draw controls and [route input](game/ui-input.md) before the world. Try [Harbor Lights](game/harbor.md).
Play [Beacon Watch or Lamp Relay](game/missions.md) to compare a resumed turn or shipment with a complete replay.

## Start a session

Import `Std.Game` as `Game`. Call `Game.Start(Initial, Update, View, Settings)`.
The result contains a session at step zero with an empty queue, or `Game.GameError.InvalidOptions`.

| Argument | Meaning |
| --- | --- |
| `Initial` | Model before the first update |
| `Update` | Function that receives the committed model and one `Game.Tick`. Return a `Game.Transition` with the next model and optional effects. |
| `View` | Function that receives the previous model, current model and interpolation fraction. Return a frame description. |
| `Settings` | `Game.Options()` selects `Game.Mode.RealTime(20, 5)` and a capacity of 256 pending actions. |

The type parameters of `Game.Session` specify the model, action, effect and frame types in that order.
Keep the callbacks deterministic. Read clocks, launch work and use devices in the host.
Pass values through the session. A copy retains its own model, queued actions, key state and clock.

Use `State.Model()`, `State.StepNumber()` and `State.Pending()` to inspect the last commit and queue length.
Call `Game.Describe(State)` for a frame. A redraw consumes no actions and returns no effects.
`State.TurnBased()` reports the clock mode even during a pause.
`State.Interpolate(Fraction)` applies the view to the two committed models with a weight from zero through one.
Use [the host timeline](game/host.md#animate-a-turn) to animate a committed move without advancing the simulation.

## Queue input

1. Choose a future step. Use `State.StepNumber() + 1` for the next update.
2. Assign a nonnegative sequence number within that step. Numbers can have gaps.
3. Put the step, sequence and application value in `Game.Action(Target := Step, Sequence := Index, Value := Command)`.
4. Check the result of `Game.QueueAction(var State, Item)`. Only `Game.Admission.Accepted` changes the queue.

| Other result | Reason |
| --- | --- |
| `Late` | The target is zero, negative or already committed. |
| `InvalidSequence` | The sequence number is negative. |
| `Duplicate` | Another action has the same target and sequence number. |
| `Full` | All slots are in use. The capacity applies to all pending steps together. |

The session checks these conditions in table order. Set `Options.Capacity` from 1 through 1,073,741,824.
Record accepted actions with their original target and sequence numbers for replay.

### Map physical keys

Pass the `Code` and `Pressed` fields of a [key event](ui/window/events.md) to
`Game.MapKey(Target, Sequence, Code, Pressed, Translate)`.
The application function `Translate(Code, Pressed)` returns `Some(Command)` for a binding or `None` to ignore the key.
Queue each returned action. Map both edges of a binding. Filter repeated presses in the host if necessary.

`Tick.Actions` contains every due action in sequence order. A press and release between ticks remain two actions.
`Tick.Keys.Held(Code)` gives the state after all changes in this tick. `State.Held(Code)` reads the last committed state.
Use `Tick.Keys.Codes()` to list all held codes in ascending order.
Queue an action with `Key := Game.KeyChange.FocusLost` when the window loses focus.
It clears all held keys at its position in the sequence. A later press can hold a key again.
Actions without a key change leave the held keys intact.

## Advance real time

`Game.Mode.RealTime(Hertz, CatchUpLimit)` accepts 1 through 1,000,000,000 ticks per second and a positive limit.
Choose how the host supplies time.

- Pass a [duration](time.md) to `Game.AdvanceTime(var State, Elapsed)` for a known interval.
- Pass a successful `Time.MonotonicNanoseconds()` reading to `Game.AdvanceClock(var State, SampleNs)`.
  The first sample sets the baseline. Each later sample adds the difference from the preceding sample.

A successful interval or manual step clears the sample baseline. The next sample contributes zero elapsed time.
Each timed pass can still process existing debt. A pass returns a `Game.Report` with these fields.

| Field | Meaning |
| --- | --- |
| `Steps` | Number of updates committed in this pass, up to the catch-up limit |
| `Effects` | Effects of those updates in step and sequence order |
| `Debt` | Whole ticks still due. Return to host events before the next pass. |
| `RemainderNs` | Whole nanoseconds in the unfinished tick. The clock retains smaller fractions. |
| `Fraction` | Weight of the current model in the view. A value of 1 selects the current model. |
| `Overloaded` | At least two consecutive timed passes left whole ticks due. A pause or manual step resets this count. |

The clock accumulates elapsed nanoseconds multiplied by the rate. Each billion units completes one tick.
This preserves the remainder at rates such as 60 Hz. At 20 Hz, 125 ms completes two ticks and leaves 25 ms.
The view gets a fraction of 0.5. If a whole tick remains due, the view gets 1 to prevent extrapolation.

`State.TickDelayNs()` gives the delay from the latest sample to the next tick.
It rounds up to whole nanoseconds. At 60 Hz the first delay is 16,666,667 ns.
`Some(0)` means at least one tick is due. A paused or turn-based session returns `None`.

Call `Game.SetPaused(var State, true)` before suspension. While `State.Paused()` is true, the session ignores elapsed time.
It retains debt, the partial tick and queued input. Resume with `Game.SetPaused(var State, false)`.
The next sample starts a new baseline. For explicit durations, exclude the suspended interval yourself.
The view uses the current model until the next timed update.

## Process turns and replay

Select `Game.Mode.TurnBased` for explicit turns. Call `Game.Step(var State)` once per update.
Each step consumes only the actions for that step. The game decides when an order ends a turn.
Camera movement, inspection and menus can use the current model for as long as needed.

```pascal run
program Orders;

uses Std.Console as Console;
uses Std.Game as Game;

type Order = enum
  Move;
  EndTurn;
end enum;

function Update(Player: int64; Tick: Game.Tick of Order): Game.Transition of (int64, string);
begin
  var Next: int64 := Player;
  for Item: Game.Action of Order in Tick.Actions do
    if Item.Value = Order.EndTurn then
      Next := 3 - Next;
    end if;
  end for;

  return Game.Transition(Model := Next);
end function;

function View(Previous: int64; Current: int64; Fraction: float64): string;
requires Fraction = 1.0;
begin
  return $"Player {Current}";
end function;

begin
  const Settings: Game.Options := Game.Options(Mode := Game.Mode.TurnBased);
  var State: Game.Session of (int64, Order, string, string) := Game.Start(
    1,
    Update,
    View,
    Settings
  ).Unwrap();
  for Value: Order in [Order.Move, Order.Move, Order.EndTurn] do
    const Item: Game.Action of Order := Game.Action(
      Target := State.StepNumber() + 1,
      Sequence := 0,
      Value := Value
    );
    if Game.QueueAction(var State, Item) <> Game.Admission.Accepted then
      panic('Order rejected');
    end if;

    discard Game.Step(var State).Unwrap();
    Console.WriteLn(Game.Describe(State));
  end for;
end;

end program;

```

```text stdout
Player 1
Player 1
Player 2
```

`Step` also works in real time. It consumes one overdue tick if available and preserves the partial tick.
For a headless replay, start with the same model and actions. Call `Step` the exact number of times without reading a clock.
After a manual step, `Describe` shows the current model until the next timed update.

Each successful step returns the ordered effects after the model changes.
An effect has the committed `Step`, a zero-based `Sequence` within that step and the application `Value`.
Use a [host cursor](game/host.md#consume-effects-once) to apply each live effect once.
Compare the returned values during replay and skip device calls.

## Save a step

Call `State.Capture()` after a commit to get a `Game.Checkpoint of (TModel, TAction)`.
The checkpoint contains only values that the next step needs.

| Field | Contents |
| --- | --- |
| `Step`, `Model` | Last committed step and its model. Keep the random generator state in the model. |
| `Pending` | Future actions in target and sequence order, including their key changes. |
| `Held` | Distinct physical key codes in increasing order. |
| `Paused` | Pause flag of the simulation. Use [host capture](game/host.md#capture-a-checkpoint) to exclude temporary window suspension. |

1. Define the [file format and version](game/missions-save.md) in the application.
2. Read and validate the model and the type of game.
3. Use `Game.Start` to create a template with the same callbacks, timing policy and queue capacity.
4. Call `Game.Restore(Template, Saved)`. Check the result before you start the host.

The new session uses the saved model for both view snapshots.
It starts with zero time credit and no clock reading. The next clock sample sets the baseline.
The loader never executes a past action. It restores neither effects nor device resources.
The template stays unchanged on success and failure.

## Handle errors

A failed step or timed pass leaves the session unchanged.

| `Game.GameError` | Cause |
| --- | --- |
| `InvalidOptions` | The rate, limit or capacity is outside its supported range. |
| `InvalidCheckpoint` | The step is negative, the held keys are unordered or repeated, or the queue exceeds capacity. The same error covers late, invalid, duplicate or unordered actions. |
| `WrongMode` | A turn-based session received a timed call. |
| `Paused` | A paused session received a manual step. |
| `TimeReversed` | A duration is negative or a sample precedes the last reading. |
| `StepOverflow` | An update or interval would exceed step 9,223,372,036,854,775,807. |

## Run the replay example

Copy [replay.fpas](../../../examples/std/game/replay.fpas) into an empty directory.
With the [SDK](../program-structure/build/distribution.md) on your path, run the example.

```sh
fpas run replay.fpas
```

```text
Step 2, position 4, remaining 25 ms
View position 2.5
Effect 2/0 dash
Replay matched
```

The example holds the movement key and taps the space bar.
The second tick moves the player from position 1 to 4. The view interpolates halfway between these positions.
The example compares the model and all effects with two manual steps.

[Session API](../../../src/fpas/std/game.fpas) · [Input queue](../../../src/fpas/std/game/loop/input.fpas) · [Clock](../../../src/fpas/std/game/loop/timing.fpas) · [Tests](game/testing.md) · [Standard library](README.md)
