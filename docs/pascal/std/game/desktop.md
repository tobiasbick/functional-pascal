# Native game window

Use `Std.Game.Desktop` to run a [game session](../game.md) with a native window,
a [2D renderer](../graphics.md) and optional [playback](../audio/session.md).
The [Night Mail example](courier.md) supplies a complete application.
The [Lantern Isles example](isles.md) uses the displayed map for building placement.
[Harbor Lights](harbor.md) uses the same window for the chart, controls and modal dialogs.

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
| `DrainMs` | Zero closes without waiting for playback. A positive value limits the wait for submitted sound on a clean exit. |
| `SoundPolicy` | `None` keeps the supplied settings and order. Supply a [scene sound policy](sound.md) for spatial playback and voice limits. |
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
| `Assets` | [Named RGBA images](scene2d.md#name-images-once) to upload once per renderer. |
| `Start` | Optional [host commands](host.md#send-commands) to send after startup. |
| `Controls` | An optional [game UI binding](ui-input.md#bind-controls-to-a-game) for the model and action types. The default is `None`. |
| `Overlay` | An optional CUI overlay created with `Desktop.BindOverlay`. Shares the game's Vulkan render pass. Default `None` leaves CUI unloaded. |
| `Route(Event, State)` | Map one unconsumed window event and the latest committed state to an array of commands. Return an empty array to ignore the event. |
| `Draw(Picture, View)` | Return a [scene](scene2d.md) for the frame description and the current neutral viewport. Use `View.Crop` to position the HUD. |
| `Effect(Item)` | Handle one live effect after the update commits. Return a sound cue or `None`. |
| `Finished` | Optional function of the current model and counters. Return true to close after this pass. |
| `Save` | Optional function that receives a [checkpoint](../game.md#save-a-step) on a clean exit. Return true after a successful write. |

Keep textures, clips and device resources outside the game model.
Use IDs or other application values in the model and resolve them in `Draw` and `Effect`.
You can start with historical `Replay` commands and then send live `Step` commands.
Only new live effects reach `Effect`. A historical step still updates the model and produces a picture.

### Connect game controls

Set `Controls` to `Some(Ui.Binding(View := Describe, Update := Handle))`.
The loop starts the UI on the window thread and adds the [bitmap atlas](ui.md#measure-and-draw-text) to the assets.
Reserve the asset name `Std.Game.Ui` and one texture slot for it.
The loop uploads each [asset](scene2d.md#name-images-once) with its own filter.
The bitmap uses nearest sampling. A [TrueType asset](ui.md#use-a-truetype-atlas) uses linear sampling and one additional slot.
The typeface selects the glyph shader for coverage or a signed distance field. The bitmap still supplies solid fills.
The UI view receives the committed model and the neutral viewport. The loop appends its sprites after the scene HUD.
The loop uses the smaller of [`Page.MaxSprites`](ui.md#describe-the-page) and `Graphics.MaxCommands` for the controls.
The world, HUD and controls together must fit within `Graphics.MaxCommands`.
The loop commits the layout and the scene display together. A failed or deferred draw leaves the last displayed pair in use.

Each [UI input decision](ui-input.md#handle-a-signal) precedes `Route`.
A local change can request a redraw. An accepted command enters the queue with `Step + 1` and the event sequence.
In turn mode, the loop requests one step for all accepted UI commands in the same event batch.
A world `Step` or `Animate` in that batch already supplies the step.
In real time, the next tick processes the commands.

### Connect a CUI overlay

Set `Overlay` to `Some(Desktop.BindOverlay(Desktop.OverlaySpec(...)))` to render CUI widgets on top of the 2D scene in one Vulkan render pass and one presentation.
When `Overlay` is `None`, the game never calls CUI and runs without `cui.dll` or `libcui.so`.

Pointer events route against the last presented overlay `DisplayedFrame` before `Controls` and `Route`.
A click on an overlay widget or active modal is consumed and never reaches the game world.
Key, text and focus events dispatch through `cui_dispatch_input` when an overlay control or modal owns keyboard focus.
Overlay updates emit `OverlayCommand.GameAction`, `SetPaused` or `Close` without storing CUI state in `TModel` or checkpoints.
An overlay timer can redraw a paused game without advancing `Counters.Steps`.
`Presentation.Draw` commits overlay hit geometry atomically with `Stats.Display` only after `Graphics.Status.Presented`.

### Route input

`Desktop.Context` supplies `Model`, the committed `Step`, an event `Sequence` and the effective `Paused` flag.
Read `TurnBased` and `Animating` to choose between a timed step, a [turn animation](host.md#animate-a-turn) and a skip.
The event sequence starts above all sequence numbers in the initial queue.
If the next number exceeds the signed 64-bit range, the host reports `InvalidSequence`.
Use `Step + 1` for an action on the next step. For one action per event, use the event sequence as its order.
If one event produces several actions, assign a unique order to each. Reserve separate numbers for deferred actions.

Use `State.Display` for [pointer coordinates](scene2d.md#use-the-displayed-frame).
It is absent before the first successful frame. A deferred frame keeps the last viewport, transforms and HUD regions.
For a map, call [`Display.PickCell`](projection.md#select-a-displayed-cell) with the original pointer coordinates.
Keep the logical board identity with the selected cell if an input batch can switch boards.
Map press and release events, and clear held keys on [focus loss](../game.md#map-physical-keys).
The host handles a native close request directly. Return `Host.Command.Close` to close from another event.

### Draw a frame

The owner drains up to 64 events per pass. It then collects job results, advances the simulation and applies live effects.
A committed update, a window redraw, a geometry change or a due frame request can trigger drawing.
The host suspends updates and drawing when the surface is hidden, changing mode or empty.
Restoring the surface preserves an explicit pause.

The host prepares visible sprites within `Graphics.MaxCommands`.
It resolves their asset names and submits one frame with the current drawable revision and a neutral camera.
Only a successful presentation updates the displayed geometry and the listener.

A deferred frame or a new surface revision schedules a retry after 8 ms.
An earlier frame can replace the retry. A later application frame request remains pending.
Each attempt describes the latest committed state. Drawing never consumes a sound cue.

The host waits until input, a worker report or the earliest deadline.
An idle turn without a pending frame or time limit waits indefinitely.
The host converts nanosecond deadlines to the window clock after presentation and rounds the remaining time up to milliseconds.

### Play a sound

Return `Some(Desktop.Cue(Content := Source, Sound := Request))` from the effect handler.
Use `Desktop.Source.Clip(Samples)` for a buffered clip.
Use `Desktop.Source.Stream(Path)` for a WAV file and reserve a decoder slot.
Build `Request` with [`Scene2D.Sound`](sound.md) and the original [`Audio.Playback`](../audio.md) settings.
Read the selected [device](../audio/device.md) and its negotiated format from the counters.

If output is disabled or fails to open, the game continues and counts muted cues.
An invalid playback request or a decoder failure increments the failure count.
The host collects audio events on owner passes and once more before shutdown.
With a positive `DrainMs`, it waits for idle output before the last collection.
If the wait expires, the report sets `Audio.DrainTimeout`.

## Save on exit

Set `Application.Save` when you need to keep a game across runs.
The loop calls the function once on normal shutdown, after it collects the last audio events.
It skips the function on a window, graphics, host or deadline error.
If [host capture](host.md#capture-a-checkpoint) cannot include a required worker result, the loop returns `SaveFailed`.
The same error indicates that the function returned false.

Load the file before you open another window. Supply the restored session in `Initial`.
The host uploads the images again and starts a new sound session.
Use [the island examples](missions-save.md) to compare playback before and after a save.

## Inspect the result

On success, `Desktop.Report` contains the final `Model`, the absolute `Step` and `Counters` for this run.

| Counters | Meaning |
| --- | --- |
| `Desktop`, `Events`, `Wakes`, `IdleWaits` | Selected window backend, received events, worker wake events and waits without a deadline |
| `Steps`, `Effects`, `Historical` | Committed updates, delivered live effects and suppressed historical effects |
| `UpdateNs`, `PeakUpdateNs` | Total and longest simulation pass in nanoseconds, including grouped catch-up ticks |
| `TickSamples`, `TickNs`, `PeakTickNs` | Count, total duration and longest duration of measured passes with exactly one tick |
| `PeakPending` | Largest action count before an update, including completed worker results |
| `DrawNs` | Total time inside `Graphics.Draw`, including driver and presentation waits |
| `Frames`, `Retries`, `Displayed` | Presented frames, deferred attempts and last successful [drawing report](../graphics.md) |
| `DisplayedStep` | Absolute simulation step of the last accepted frame, or `None` before the first frame |
| `Display`, `Animating` | Last accepted scene geometry and whether that frame showed a turn in progress |
| `Controls`, `Interface` | Layout and local state at the last successful UI presentation, or `None` before it |
| `Consumed`, `Commands` | Events consumed by the UI and game actions accepted from the UI |
| `Uploads` | Number of named images uploaded to the renderer, including the optional UI atlas |
| `PeakSprites`, `PeakDrawCalls`, `PeakBufferBytes` | Maximum visible instances, draw calls and graphics buffer bytes across presented frames |
| `PeakDebt`, `Overloads` | Largest observed tick backlog and passes with persistent overload |
| `Audio.Output` | Selected endpoint and stream format, or `None` |
| `Audio.Submitted`, `Audio.Started`, `Audio.Ended` | Accepted cues and observed start and end events |
| `Audio.Active`, `Audio.PeakVoices` | Active and maximum simultaneous voices according to the collected playback events |
| `Audio.MixBlocks`, `Audio.DrainTimeout` | Mixer calls through shutdown, including partial blocks, and the result of the optional wait |
| `Audio.Dropped`, `Audio.Adjustments` | Requests omitted by the policy and accepted gain or pan changes |
| `Audio.Muted`, `Audio.Failures`, `Audio.LastFailure` | Suppressed cues, failure count and latest audio error |

Divide `TickNs` by `TickSamples` only when the count is positive.
The update timer excludes waiting for workers, drawing, file decoding and audio submission.
The draw timer measures time on the calling thread. It cannot isolate GPU execution time.
The [audio output](../audio/device.md) reports the buffer and period sizes of the stream.
To measure latency at the speakers, use a separate playback test.

`Desktop.DesktopError` reports `InvalidOptions`, `Clock`, `SaveFailed` or `TimedOut`.
The cases `Window`, `Graphics`, [`Scene`](scene2d.md#handle-scene-errors), [`Controls`](ui.md#handle-invalid-pages), `Overlay` and `Host` carry the original service error.
On success or failure, the owner stops admission and settles the jobs before releasing audio.
It releases the textures and renderer before closing the window and leaving the thread scope.

[Desktop source](../../../../src/fpas/std/game/desktop.fpas) · [Settings and clocks](../../../../src/fpas/std/game/loop/desktop/platform.fpas) · [Presentation](../../../../src/fpas/std/game/loop/desktop/presentation.fpas) · [GUI overlay](../../../../src/fpas/std/game/loop/desktop/overlay.fpas) · [Overlay test](../../../../tests/native/gui/rendering/overlay.fpas) · [Audio adapter](../../../../src/fpas/std/game/loop/desktop/sound.fpas) · [Tests](testing.md)
