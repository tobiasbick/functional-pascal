# Library boundaries

The [roadmap](README.md) separates the libraries from the game that uses them.
The [SDK](../../../src/fpas/std/core.fpasproj) exports [`Std.Ui.Window`](../../pascal/std/ui/window.md),
[`Std.Graphics.Vulkan`](../../pascal/std/graphics/vulkan.md), [`Std.Graphics`](../../pascal/std/graphics.md),
[`Std.Graphics.Png`](../../pascal/std/graphics/png.md), [`Std.Audio`](../../pascal/std/audio.md), [`Std.Game`](../../pascal/std/game.md),
[`Std.Game.Host`](../../pascal/std/game/host.md) and [`Std.Game.Desktop`](../../pascal/std/game/desktop.md).
The [2D scene](../../pascal/std/game/scene2d.md), [camera](../../pascal/std/game/camera2d.md)
and [animation](../../pascal/std/game/animation.md) units also work without a window.
The [namespace policy](../../specs/std-namespaces.md) separates the [game controls](../../pascal/std/game/ui.md) from desktop widgets.

## Public units

| Unit and source under `src/fpas/std/` | Caller and inputs | Results and lifetime |
| --- | --- | --- |
| `Std.Ui.Window` · `ui/window.fpas` | A native program provides a title, client size and display preference. | A scoped window owns the connection, events and any temporary display change. |
| `Std.Graphics.Vulkan` · `graphics/vulkan.fpas` | A Vulkan program borrows a window and selects presentation options. | A scoped presenter owns the Vulkan objects. It reports the selected device, extent and present mode. |
| `Std.Graphics` · `graphics.fpas` | A drawing program supplies textures, a camera and ordered sprites. | A renderer owns device storage. Each draw reports the status, displayed viewport and submission counts or an error. |
| `Std.Graphics.Png` · `graphics/png.fpas` | A caller supplies PNG bytes and decoder limits. | The caller owns an RGBA image. No window or texture ID is necessary. |
| `Std.Audio` · `audio.fpas` | Supply clips, tones, PCM blocks or a WAV or MP3 file path. | The offline mixer accepts clips and PCM feeds. A [session](../../pascal/std/audio/session.md) plays clips and streams on a [native device](../../pascal/std/audio/device.md) or returns simulated blocks. |
| `Std.Game` · `game.fpas` | Supply the model, update, view and timing policy. Queue actions by step and sequence number. | A session commits fixed ticks or explicit steps. The caller receives ordered effects and can replay the session without devices. |
| `Std.Game.Host` · `game/host.fpas` | Attach a simulation to an existing thread scope. Send commands and monotonic readings. | The owner collects job results, committed effects and deadlines. Close the host before leaving the scope. |
| `Std.Game.Desktop` · `game/desktop.fpas` | Supply a game session, input mapping, draw function and effect handler. | One native loop owns the window, graphics, optional audio and shared thread scope. It returns the final model and counters. |
| `Std.Game.Scene2D` · `game/scene2d.fpas` | Supply named sprites, layers, a HUD and a viewport. | Prepare visible copies in drawing order. Keep the last displayed geometry for input and positional sound. |
| `Std.Game.Camera2D` · `game/camera2d.fpas` | Supply a target, anchor, zoom and scroll factors. | Project and pick world pixels through one rounded transform per layer. |
| `Std.Game.Animation` · `game/animation.fpas` | Supply atlas rectangles and positive tick durations. | Reuse a validated sequence and select a pose by elapsed tick. |
| [`Std.Game.Tilemap`](../../pascal/std/game/tilemap.md) · `game/tilemap.fpas` | Supply a logical grid, a projection and a region budget. | Project and select cells. Read terrain, edit overlays and place or remove whole buildings. |
| [`Std.Game.Physics2D`](../../pascal/std/game/physics2d.md) · `game/physics2d.fpas` | Supply body bounds, velocity, gravity, platforms and an optional tile layer. | Advance one fixed tick. Return the body, times of impact and final contacts. |
| [`Std.Game.Navigation`](../../pascal/std/game/navigation.md) · `game/navigation.fpas` | Supply a board snapshot, movement rules, a start and a goal or budget. | Return minimum-cost steps or reachable cells. Validate inspected regions before accepting the result. |
| [`Std.Game.Ui`](../../pascal/std/game/ui.md) · `game/ui.fpas` | Supply an MVU view and update, a viewport and input events. | Draw controls after the scene. The window owner keeps the displayed layout and sends accepted actions to the simulation. |

Group implementation units by their public owner. The shared `game/loop/` directory contains timing, input, host and desktop services.
Add a child to the public API only when another program needs to use it independently.
Do not expose OS handles, C pointers, driver structures or platform conditions in application code.

## Game ownership

The [2D engine](engine.md) separates deterministic game rules from presentation.
Keep the model, action queue and game state independent of device resources.
Use [game checkpoints](../../pascal/std/game.md#save-a-step) for committed values and future actions.
The [application](../../pascal/std/game/missions-save.md) validates its version, random state and rules before it opens a new host.
The game supplies its turn rules, economy, terrain costs, world generation and save format.
The host owns the window, renderer, textures and optional audio session.

## Dependencies

Read each arrow as “uses”. The [desktop loop](../../pascal/std/game/desktop.md) connects the simulation to the selected services.
An application can also use the host or the simulation directly.

```text
Application
  |-- Std.Game.Desktop
  |     |-- Std.Game.Host
  |     |     |-- Std.Game --> Std.Time
  |     |     |-- Std.Ui.Mvu
  |     |     +-- Std.Ui.Mvu.Runner
  |     |-- Std.Game.Ui --> Std.Ui.Mvu
  |     |     +-- Std.Game.Scene2D
  |     |-- Std.Game.Scene2D --> Std.Game.Camera2D
  |     |-- Std.Graphics --> Std.Graphics.Vulkan --> Std.Ui.Window
  |     |-- Std.Audio
  |     +-- Std.Ui.Window
  |-- Std.Game.Ui
  |-- Std.Game.Scene2D --> Std.Game.Tilemap
  |-- Std.Game.Camera2D
  |-- Std.Game.Animation
  |-- Std.Game.Tilemap
  |-- Std.Game.Physics2D --> Std.Game.Tilemap
  |-- Std.Game.Navigation --> Std.Game.Tilemap
  +-- Std.Graphics.Png
```

- A window can process events without Vulkan. A Vulkan program can present without the 2D renderer.
- The 2D renderer translates drawing commands into Vulkan work. It keeps presentation details out of the drawing API.
- The application decodes images once. The desktop host owns the live texture IDs.
  The scene orders sprites by layer, ground and ID before binding each asset name.
- Audio needs no display. It can start, stop and report failure independently.
- Keep the simulation and its tests free of device imports. A separate host maps committed effects to library calls.
- Use [MVU](../../pascal/std/ui/mvu.md) for interactive state. The host owns the event loop, device lifetimes and time sources.
- Use [grid neighbors](engine.md#44-tile-maps) for navigation. Projection, camera motion and parallax affect only the view.
- Draw the [game UI](../../pascal/std/game/ui-input.md) with the same renderer as the scene. Route input through the UI before the playfield.
  Keep the game host independent of CUI and `Gui.Run`.
- [Desktop renderers](../../pascal/std/ui/gui/renderers.md) remain part of the CUI host.
  [Audio widgets](../../pascal/std/ui/gui/voice.md) can display measurements supplied by an application.

## System interfaces

Use the ABI of the [native target](../../pascal/program-structure/native-targets.md) and its installed desktop.
Load optional interfaces only when the caller selects a service.
Do not copy OS libraries or drivers into the SDK.

| Target or service | Interface used from FPAS | Missing capability |
| --- | --- | --- |
| Windows x86-64 | User32 and Kernel32 for windows, messages, waits and display settings | Report the failed operation and native code. |
| Linux x86-64 with X11 | System glibc, XCB and the RandR extension when available | Report a missing connection. Disable physical mode changes without RandR. |
| Linux x86-64 with Wayland | System glibc and the Wayland client library. Describe the required protocols in FPAS. | Report missing globals. Expose compositor limits in the window capabilities. |
| Vulkan | Installed [loader](https://github.com/KhronosGroup/Vulkan-Loader/blob/main/docs/LoaderApplicationInterface.md), driver and [surface extensions](https://docs.vulkan.org/guide/latest/wsi.html) | Return a graphics error. Leave the window usable. |
| Windows audio | System COM and WASAPI | Report device and format failures to the audio caller. |
| Linux audio | [Native PipeWire or PulseAudio](../../pascal/std/audio/device.md#linux) through the installed client library | Return `NoOutput` when neither service offers a playback endpoint. |

Automatic selection prefers [native PipeWire](audio/README.md#36-add-native-pipewire) and falls back to [PulseAudio](audio/README.md#35-add-pulseaudio).
Both clients stay private to `Std.Audio`. The game uses the same session API on Windows and Linux.
Offline mixing and simulated output need no audio server.

“FPAS only” applies to our code. A desktop session, its client libraries and a Vulkan driver are host prerequisites for the corresponding features.
Use the [target directives](../../pascal/language/basics/target-directives.md) in private adapter units.
Use [optional symbol checks](../../pascal/language/functions/c-imports.md#optional-symbols-and-exported-data) before the first call.
Keep unrelated programs runnable without a display, a sound device or a Vulkan installation.

## Ownership rules

1. Bind each fresh resource with [`using const`](../../pascal/language/error-handling/resources.md).
   Acquire parents before children. Release children first, including on partial failure.
2. Keep native state in owned storage. Pass a borrowed resource to a synchronous routine.
   Use [immediate callbacks](../../pascal/language/functions/closures.md#callback-lifetimes) for nested lifetimes.
3. Put values and checked IDs in models and queues. Reject IDs from another session or an earlier generation.
   Never store a borrowed resource in an escaping closure.
4. Keep each event loop on its owning OS thread. Call FPAS from native code only within the [callback rules](../../pascal/std/interop-c.md#callbacks-and-context).
5. Return expected failures in the owning unit's error family. Preserve the operation, native code and recovery action.
   Reserve contracts for caller obligations. A missing device is a normal failure.

## Publication

For each delivered unit, register its export and move its entry from reserved names into the public catalogue.
Keep private units out of the export list. Test that an external program cannot import them.
Document public declarations, meaningful contracts, source links and handbook links with the implementation.
Update the agent and tooling references where the available tasks change.
Verify each example with the installed SDK outside the checkout.
Keep game assets, application paths and game rules out of the compiler, SDK and handbook.
