# Library boundaries

The [roadmap](README.md) separates the libraries from the game that uses them.
The [SDK](../../../src/fpas/std/core.fpasproj) exports [`Std.Ui.Window`](../../pascal/std/ui/window.md),
[`Std.Graphics.Vulkan`](../../pascal/std/graphics/vulkan.md), [`Std.Graphics`](../../pascal/std/graphics.md),
[`Std.Graphics.Png`](../../pascal/std/graphics/png.md) and [`Std.Audio`](../../pascal/std/audio.md).
The [namespace policy](../../specs/std-namespaces.md#reserved-names) reserves `Std.Game`.

## Public units

| Unit and source under `src/fpas/std/` | Caller and inputs | Results and lifetime |
| --- | --- | --- |
| `Std.Ui.Window` · `ui/window.fpas` | A native program provides a title, client size and display preference. | A scoped window owns the connection, events and any temporary display change. |
| `Std.Graphics.Vulkan` · `graphics/vulkan.fpas` | A Vulkan program borrows a window and selects presentation options. | A scoped presenter owns the Vulkan objects. It reports the selected device, extent and present mode. |
| `Std.Graphics` · `graphics.fpas` | A drawing program supplies textures, a camera and ordered sprites. | A renderer owns device storage. Each draw reports the status, displayed viewport and submission counts or an error. |
| `Std.Graphics.Png` · `graphics/png.fpas` | A caller supplies PNG bytes and decoder limits. | The caller owns an RGBA image. No window or texture ID is necessary. |
| `Std.Audio` · `audio.fpas` | Supply clips, tones, PCM blocks or a WAV file path. | The offline mixer accepts clips and PCM feeds. A [session](../../pascal/std/audio/session.md) plays clips and streams on a [native device](../../pascal/std/audio/device.md) or returns simulated blocks. |
| `Std.Game` · `game.fpas` | A game supplies initial state, input, a fixed update and a view. | A session advances simulation time and produces frame descriptions and effects. |

Keep implementation units beside their public owner in a directory with the same base name.
Add a child to the public API only when another program needs to use it independently.
Do not expose OS handles, C pointers, driver structures or platform conditions in application code.

## Dependencies

Read each arrow as “uses”. The game host connects the simulation to the selected services.

```text
Application
  |-- Std.Game ------> Std.Ui.Mvu
  |-- Std.Graphics --> Std.Graphics.Vulkan --> Std.Ui.Window
  |-- Std.Graphics.Png
  |-- Std.Audio
  +-- Std.Ui.Window
```

- A window can process events without Vulkan. A Vulkan program can present without the 2D renderer.
- The 2D renderer translates drawing commands into Vulkan work. It keeps presentation details out of the drawing API.
- The host decodes images and owns atlas IDs. The view selects source rectangles and preserves the simulation's drawing order.
- Audio needs no display. It can start, stop and report failure independently.
- Keep the simulation and its tests free of device imports. A separate host maps committed effects to library calls.
- Use [MVU](../../pascal/std/ui/mvu.md) for interactive state. The host owns the event loop, device lifetimes and time sources.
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
