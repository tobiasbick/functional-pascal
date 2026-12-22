# Native game window

Use `Std.Game.Desktop` to run a [game session](../game.md) with a native window,
a [2D renderer](../graphics.md) and optional [playback](../audio/session.md).
The [Night Mail example](courier.md) supplies a complete application.

## Configure the run

Call `Desktop.Run(App, Settings)` on the window owner thread, outside any task scope.
It starts one [thread scope](../execution/threads.md) and drives [window events](../ui/window/events.md) directly.
Leave the event loop to `Desktop.Run`. It uses the [game host](host.md) for all simulation work.

Set these fields in `Desktop.Options`.

| Field | Default and use |
| --- | --- |
| `Window` | [`Window.Options()`](../ui/window.md) selects the system desktop. Supply a title, initial client size and optional backend. |
| `Graphics` | [`Graphics.Options()`](../graphics.md) sets the logical grid, synchronization and texture budgets. |
| `Audio` | `None` disables audio. Use `Some(Audio.Options())` for the default playback device. |
| `Workers` | Two simultaneous game jobs. Choose a value from 1 through 256. |
| `DeadlineMs` | `None` for normal use. Set an absolute monotonic time in milliseconds to bound the event loop. |

`Settings.IsValid()` checks the worker, graphics and audio limits.
The window service validates the title and dimensions when it opens the window.
`Settings.ThreadLimit()` includes the game jobs and, when audio is enabled, one output thread plus `Audio.MaxStreams` decoder threads.
The host reserves these slots before it accepts application work.

## Connect the application

Use the model, action, effect and frame types of the simulation as the type parameters of `Desktop.Application`.

| Field | Supply |
| --- | --- |
| `Initial` | A new or restored [session](../game.md#start-a-session). |
| `Images` | Optional RGBA images. The renderer uploads them once and preserves their order in the texture array. |
| `Start` | Optional [host commands](host.md#send-commands) to send after startup. |
| `Route(Event, State)` | Map one window event and the latest committed state to an array of commands. Return an empty array to ignore the event. |
| `Draw(Picture, Textures, Surface)` | Convert a frame description to a `Graphics.Frame`. The host sets the current drawable revision before submission. |
| `Effect(Item)` | Handle one live effect after the update commits. Return a sound cue or `None`. |
| `Finished` | Optional function of the current model and counters. Return true to close after this pass. |

Keep textures, clips and device resources outside the game model.
Use IDs or other application values in the model and resolve them in `Draw` and `Effect`.
You can start with historical `Replay` commands and then send live `Step` commands.
Only new live effects reach `Effect`. A historical step still updates the model and produces a picture.

### Route input

`Desktop.Context` supplies `Model`, the committed `Step`, an event `Sequence`, the effective `Paused` flag and an optional `View`.
Use `Step + 1` for an action on the next step. For one action per event, use the event sequence as its order.
If one event produces several actions, assign a unique order to each. Reserve separate numbers for deferred actions.

Use the last displayed `View` for [pointer coordinates](../graphics/coordinates.md).
It is absent before the first successful frame. A deferred frame leaves the displayed transform intact.
Map press and release events, and clear held keys on [focus loss](../game.md#map-physical-keys).
The host handles a native close request directly. Return `Host.Command.Close` to close from another event.

### Draw a frame

The owner drains up to 64 events per pass. It then collects job results, advances the simulation and applies live effects.
A committed update, a window redraw, a geometry change or a due frame request can trigger drawing.
The host suspends updates and drawing when the surface is hidden, changing mode or empty.
Restoring the surface preserves an explicit pause.

A deferred frame or a new surface revision schedules a retry after 8 ms.
An earlier frame can replace the retry. A later application frame request remains pending.
Each attempt describes the latest committed state. Drawing never consumes a sound cue.

The host waits until input, a worker report or the earliest deadline.
An idle turn without a pending frame or time limit waits indefinitely.
The host converts nanosecond deadlines to the window clock after presentation and rounds the remaining time up to milliseconds.

### Play a sound

Return `Some(Desktop.Cue.Clip(Source, Settings))` for a buffered clip.
Use `Some(Desktop.Cue.Stream(Path, Settings))` for a WAV file and reserve a decoder slot.
Both take [`Audio.Playback`](../audio.md) settings. Read the selected [device](../audio/device.md) and its negotiated format from the counters.

If output is disabled or fails to open, the game continues and counts muted cues.
An invalid playback request or a decoder failure increments the failure count.
The host collects audio events on owner passes and once more before shutdown.
It does not wait for a sound to end when the game closes.

## Inspect the result

On success, `Desktop.Report` contains the final `Model`, the absolute `Step` and `Counters` for this run.

| Counters | Meaning |
| --- | --- |
| `Desktop`, `Events`, `Wakes`, `IdleWaits` | Selected window backend, received events, worker wake events and waits without a deadline |
| `Steps`, `Effects`, `Historical` | Committed updates, delivered live effects and suppressed historical effects |
| `Frames`, `Retries`, `Displayed` | Presented frames, deferred attempts and last successful [drawing report](../graphics.md) |
| `PeakDebt`, `Overloads` | Largest observed tick backlog and passes with persistent overload |
| `Audio.Output` | Selected endpoint and stream format, or `None` |
| `Audio.Submitted`, `Audio.Started`, `Audio.Ended` | Accepted cues and observed start and end events |
| `Audio.Muted`, `Audio.Failures`, `Audio.LastFailure` | Suppressed cues, failure count and latest audio error |

`Desktop.DesktopError` reports `InvalidOptions`, `Clock` or `TimedOut`.
The cases `Window`, `Graphics` and `Host` carry the original service error.
On success or failure, the owner stops admission and settles the jobs before releasing audio.
It releases the textures and renderer before closing the window and leaving the thread scope.

[Desktop source](../../../../src/fpas/std/game/desktop.fpas) · [Settings and clocks](../../../../src/fpas/std/game/desktop/platform.fpas) · [Audio adapter](../../../../src/fpas/std/game/desktop/sound.fpas) · [Tests](testing.md)
