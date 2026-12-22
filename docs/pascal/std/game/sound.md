# Sound in a 2D scene

Use `Std.Game.Scene2D.SoundPolicy` to select effects and adjust their gain and pan.
Set `Desktop.Options.SoundPolicy` to `Some(Scene2D.SoundPolicy())` to enable it.
With `None`, the [desktop host](desktop.md#play-a-sound) submits the original settings in effect order.
The [offline mixer](../audio/mixer.md) works independently of the policy.

## Describe a sound

Give each `Sound` a stable integer `Id` and the original `Audio.Playback` settings.
Set `Position` to a world pixel for a positional effect.
Use `None` for a fixed sound, such as a menu click.
The music bus always keeps its original gain and pan.

`Display.Ear()` returns a listener at the center of the visible playfield.
Its `HalfWidth` is the horizontal distance to a visible edge in world pixels.
The displayed crop, zoom and translation determine these values.

`Policy.Mix(Ear, Item)` returns [playback settings](../audio.md) without opening a device.
For positional effects it multiplies the original gain by a linear falloff.
The gain reaches zero at `Radius` world pixels. It sets pan to the horizontal offset divided by the half-width.
Pan stops at −1 on the left and 1 on the right. With no listener, the original settings apply.

Save this program as `balance.fpas` and run `fpas run balance.fpas`.

```pascal run
program Balance;

uses Std.Audio as A;
uses Std.Console as Console;
uses Std.Game.Scene2D as S;
uses Std.Graphics as G;

begin
  const Rules: S.SoundPolicy := S.SoundPolicy(Radius := 100.0);
  const Ear: S.Listener := S.Listener(X := 0.0, Y := 0.0, HalfWidth := 100.0);
  const Bell: S.Sound := S.Sound(Id := 7, Position := Some(G.Point(X := -50, Y := 0)));
  const Voice: A.Playback := Rules.Mix(Some(Ear), Bell);
  Console.WriteLn($"Gain {Voice.Gain} pan {Voice.Pan}");
end;

end program;

```

```text stdout
Gain 0.5 pan -0.5
```

The desktop host keeps each admitted voice ID until its terminal report.
When the camera moves, the host sends changed gain and pan values to that voice.
It uses the original settings for each calculation. The voice keeps its current playback position.

## Select simultaneous sounds

Call `Policy.Select(Ear, Capacity, Active, Pending)` to obtain indices into `Pending`.
The desktop host groups the live requests of one pass and uses `Audio.MaxVoices` as the capacity.
Active voices keep their slots.

1. Rank pending sounds by decreasing `Priority`, then increasing distance and increasing `Id`.
   Equal keys preserve input order. Music and fixed sounds use distance zero.
2. Leave enough free slots for the music and critical reservations.
   Active and newly selected voices in each class count toward that reservation.
3. For a positioned effect with a nonempty `Family`, count nearby voices in the same family with the same `Critical` flag.
   Include accepted sounds from the current pass. Omit the candidate when the limit is reached.

| Policy field | Default | Meaning |
| --- | --- | --- |
| `Radius` | 512 | Distance to silence in world pixels. Use a positive value. |
| `NearbyRadius` | 32 | Maximum distance between nearby sources in world pixels, including the boundary. |
| `NearbyLimit` | 2 | Maximum number of nearby voices, from 1 through 256. |
| `Music` | 1 | Reserved music slots. |
| `Critical` | 1 | Reserved slots for critical effects or speech. |

Call `Policy.IsValid(Capacity)` to check the settings.
The reservations must be nonnegative and their sum must fit the capacity.
A music cue consumes only a music reservation. Streaming audio also needs a [decoder slot](../audio/session.md).

[Policy source](../../../../src/fpas/std/game/scene2d/acoustics.fpas) · [Scenes](scene2d.md) · [Tests](testing.md)
