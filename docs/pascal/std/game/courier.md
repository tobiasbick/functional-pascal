# Night Mail

Follow a courier along a lakeside path. The courier walks between two markers.
To control the courier and jump over freight, use the [delivery route](jump.md).
The camera follows the courier. Each time a boot touches the path, the simulation emits one footstep.
You can watch the walk, move one step at a time or compare the complete walk with a replay.

## Run the example

Copy [main.fpas](../../../../examples/std/game/courier/main.fpas) into an empty directory.
Create a `courier` subdirectory there. Copy the following units into it.
Also copy the [jump units](jump.md#source-files) into `courier/jump`. Both modes use the same executable.

- [route.fpas](../../../../examples/std/game/courier/courier/route.fpas) defines the steps and contacts.
- [art.fpas](../../../../examples/std/game/courier/courier/art.fpas) draws the landscape strips.
- [atlas.fpas](../../../../examples/std/game/courier/courier/atlas.fpas) contains the PNG, walk sequence and route panel.
- [footsteps.fpas](../../../../examples/std/game/courier/courier/footsteps.fpas) creates the two footstep clips and places each sound.
- [view.fpas](../../../../examples/std/game/courier/courier/view.fpas) builds the scene.
- [trace.fpas](../../../../examples/std/game/courier/courier/trace.fpas) checks each step without a display.

Put the [SDK](../../program-structure/build/distribution.md) on your path. Run this command beside `main.fpas`.

```sh
fpas run main.fpas
```

The window needs a [supported desktop](../ui/window.md) and [Vulkan](../graphics/vulkan.md).
The default run requests the system audio output. You can play without a sound device.

| Input | Action |
| --- | --- |
| Left or Right | Turn toward the selected marker on the next step. The courier turns back at the end of the path. |
| Space | Pause or resume. |
| Enter or click the mail panel | Advance one step when the game is active. In turn mode, animate the move over 240 ms. |
| Click the world | Turn toward the selected point. In turn mode, also advance one step. |
| S | Finish a turn animation without taking another step. |
| R | Redraw the current view. |
| Esc | Close the window and print the counters. |

## Choose a run

Pass program arguments after `--`. For example, use the following command to advance with Enter and disable sound.

```sh
fpas run main.fpas -- --turns --mute
```

| Argument | Behavior |
| --- | --- |
| `--jump` | Start the [delivery route](jump.md) with its own controls, replay and automatic run. |
| `--turns` | Start at the western marker and wait for an explicit step. |
| `--zoom` | Magnify the world by two. Keep the route panel at its normal size. |
| `--animate` | Animate a single turn for 320 ms and close at position 162. |
| `--skip` | Commit the same turn and show the destination immediately. |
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
The [desktop counters](desktop.md#inspect-the-result) separate single ticks, catch-up passes and draws.
They also show peak debt, queue length, active voices and mixer blocks.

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
It decodes the atlas once. It checks the source rectangle, facing direction, ground contact and pointer mapping on each frame.
It collects live effects as values. It verifies that the [replay cursor](host.md#consume-effects-once) releases no sound.

## Inspect the scene

The [camera](camera2d.md) follows the courier at grid pixel (160, 143) on a 320 by 180 grid.
The sky and lake, mountains, village and bridge use horizontal scroll factors of 0.25, 0.5, 0.75 and 1.
The [scene](scene2d.md) repeats each strip and places the courier's boots on the bridge.
The [walk sequence](animation.md) holds each of four poses for two ticks.

The renderer uploads two images. One contains the landscape strips. The other contains the courier and the mail panel.
The panel stays near the upper left of the visible grid. Try resizing the window below the logical grid size.
Click the panel to check that its hit region moves with it.

The [footstep adapter](../../../../examples/std/game/courier/courier/footsteps.fpas) maps each live contact to one of two generated clips.
The [sound policy](sound.md) uses the world position of the contact.
The listener follows the displayed camera. A resize or redraw can change the mix without another footstep.
On exit, compare the upload count, peak sprite count, draw calls, buffer bytes and sound adjustments.
These measurements stay outside the replay.

[Native game window](desktop.md) · [Game host](host.md) · [Verification](testing.md)
