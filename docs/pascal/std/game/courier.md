# Night Mail

Follow a courier along a lakeside path. The courier walks between two markers.
The camera follows the courier. Each time a boot touches the path, the simulation emits one footstep.
You can watch the walk, move one step at a time or compare the complete walk with a replay.

## Run the example

Copy [main.fpas](../../../../examples/std/game/courier/main.fpas) into an empty directory.
Create a `courier` subdirectory there and copy [route.fpas](../../../../examples/std/game/courier/courier/route.fpas),
[art.fpas](../../../../examples/std/game/courier/courier/art.fpas) and
[trace.fpas](../../../../examples/std/game/courier/courier/trace.fpas) into it.
Put the [SDK](../../program-structure/distribution.md) on your path. Run this command beside `main.fpas`.

```sh
fpas run main.fpas
```

The window needs a [supported desktop](../ui/window.md) and [Vulkan](../graphics/vulkan.md).
The default run requests the system audio output. You can play without a sound device.

| Key | Action |
| --- | --- |
| Left or Right | Turn toward the selected marker on the next step. The courier turns back at the end of the path. |
| Space | Pause or resume. |
| Enter | Advance one step when the game is active. |
| R | Redraw the current view. |
| Esc | Close the window and print the counters. |

## Choose a run

Pass program arguments after `--`. For example, use the following command to advance with Enter and disable sound.

```sh
fpas run main.fpas -- --turns --mute
```

| Argument | Behavior |
| --- | --- |
| `--turns` | Start at the western marker and wait for an explicit step. |
| `--once` | Close after at least 18 timed steps. With `--turns`, close after the first frame. |
| `--wake` | Let a worker prepare a direction. Wake the waiting turn, apply one step and close. |
| `--replay` | Replay 16 historical steps and close. Expect four contacts and no playback requests. |
| `--headless` | Compare 256 timed steps with 256 historical steps without opening any device. |
| `--mute` | Skip audio startup. Count each suppressed live cue. |
| `--output ID` | Request a specific [playback endpoint](../audio/examples.md#play-on-a-device). |
| `--wayland` or `--x11` | Select a Linux window backend. Otherwise use the system selection. |

The windowed runs that close automatically have a ten-second deadline.
A missing output prints an audio error and leaves the walk active.
A window, graphics or simulation failure sets the exit code to 1.

## Compare the replay

```sh
fpas run main.fpas -- --headless
```

```text
Headless steps 256 turnaround 416 position 160 contacts 64
Live 64 history 64 replay playback 0
```

The [route](../../../../examples/std/game/courier/courier/route.fpas) advances two world pixels per step at 20 Hz.
Every fourth step alternates between the left and right boot.
The [comparison](../../../../examples/std/game/courier/courier/trace.fpas) checks each model, ordered contact and intermediate position.
It collects live effects as values. It verifies that the [replay cursor](host.md#consume-effects-once) releases no sound.

The [drawing code](../../../../examples/std/game/courier/courier/art.fpas) creates a landscape and two walking poses once.
It draws a 320 by 180 grid and places the camera 160 pixels to the left of the courier.
The [application](../../../../examples/std/game/courier/main.fpas) maps each live contact to one of two generated clips.
A resize or redraw uses the same model without another footstep.

[Native game window](desktop.md) · [Game host](host.md) · [Verification](testing.md)
