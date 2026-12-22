# Sprite animation by tick

Use `Std.Game.Animation` to select an atlas rectangle from elapsed ticks.
Store the animation name and the tick of the first frame in the model.
Keep the sequence, [decoded image](../graphics/png.md) and live upload outside the simulation.

## Create a sequence

Give each `Frame` a half-open `Source` rectangle in texels and a positive `Duration` in ticks.
The duration defaults to one. Call `Create(Frames, Repeating)` once per sequence.
The result holds the frames and their cumulative end ticks.

| Error | Cause |
| --- | --- |
| `Empty` | The array contains no frames. |
| `InvalidFrame(Index)` | The zero-based frame has a nonpositive duration or an empty or out-of-range rectangle. |
| `TooLong` | The total duration would exceed the largest signed 64-bit tick. |

The rectangle must fit within 16384 by 16384 texels.
The [renderer](../graphics.md#draw-a-frame) also checks the rectangle against the actual image.

## Select a pose

`Sequence.Duration()` returns the number of ticks in one pass.
Call `Sequence.Sample(Elapsed)` with a nonnegative tick count, such as the current step minus the start step.
Each sample returns a `Pose`. Assign its `Source` to the [sprite](scene2d.md).
Use `Index` for the zero-based frame number and `Tick` for the offset within that frame.

A repeating sequence wraps at its duration. A one-shot sequence holds its last frame and tick.
Its `Finished` flag becomes true at the first tick past the sequence.
Sampling never consumes time. Redraws can reuse the same tick, and a catch-up pass can go straight to the new tick.

Save this program as `gait.fpas` and run `fpas run gait.fpas`.
The first pose lasts two ticks. The second lasts one.

```pascal run
program Gait;

uses Std.Console as Console;
uses Std.Game.Animation as A;
uses Std.Graphics as G;

begin
  const Walk: A.Sequence := A.Create(
    [
      A.Frame(Source := G.Rect(Width := 8, Height := 12), Duration := 2),
      A.Frame(Source := G.Rect(X := 8, Width := 8, Height := 12))
    ], true
  ).Unwrap();
  for Tick: int64 := 0 to 3 do
    const Pose: A.Pose := Walk.Sample(Tick);
    Console.WriteLn($"{Tick} frame {Pose.Index} at {Pose.Source.X}");
  end for;
end;

end program;

```

```text stdout
0 frame 0 at 0
1 frame 0 at 0
2 frame 1 at 8
3 frame 0 at 0
```

Use a [turn animation](host.md#animate-a-turn) to move between committed cells while the turn clock waits.

[Sequence source](../../../../src/fpas/std/game/animation.fpas) · [Night Mail](courier.md) · [Tests](testing.md)
