# Move the GUI to Std.Ui.Window

This proposal covers the desktop GUI and game overlays. All phases are open.
Use [the GUI handbook](../../pascal/std/ui/gui/host.md) for the implemented behavior.

## Goal

Use [Std.Ui.Window](../../pascal/std/ui/window.md) for every native FPAS window on Win32, X11 and Wayland.
Keep CUI for widgets, layout, fonts, drawing commands and software rendering.
Remove the CUI app layer from the published SDK.

FPAS owns the event loop, routes each event and decides when to draw and present.
CUI receives selected input, builds the frame and returns drawing commands.
CUI never pumps native events, waits for input, reads the native window or presents.
The GUI reacts to CUI through widget messages, redraw and timer requests, and [platform callbacks](host.md#handle-cui-callbacks).

Desktop applications keep calling `Gui.Run` or `Gui.RunWithSubscriptions`.
Games can draw the same views in their own window.
Each window has one event loop, one owner thread and one presenter.

| Component | Responsibility |
| --- | --- |
| `Std.Ui.Window` | Own the native window, input queue, display state, desktop services, waits and wake signals. |
| `Std.Ui.Gui` | Run the desktop MVU session, route input, schedule frames and apply platform requests. |
| Shared GUI frame code | Manage one CUI context, submit views, collect widget messages and expose drawing commands. |
| Presentation code | Manage graphics resources and display a desktop frame or a scene with an overlay. |
| `Std.Game.Desktop` | Own game timing, input routing, simulation and presentation when a game uses the GUI. |

Keep window and graphics units independent of GUI widgets. Keep game code out of the desktop GUI.
An application that uses only the window or game API must still run without loading CUI.
Retain the single top-level window limit for this migration.

## Work order

| Phase | Deliverable | Completion check |
| --- | --- | --- |
| 0 | [FPAS and CUI contract](contract.md) | Verify event delivery, callback limits and presentation rules against the CUI core. Record required API changes. |
| 1 | [Desktop window services](window.md) | A native probe exercises input and window commands without CUI. |
| 2 | [GUI frame and event loop](host.md) | The desktop host and test driver produce the same widget messages for the same input. |
| 3 | [Software and Vulkan presentation](rendering.md) | Display a standalone GUI and draw an overlay in a game frame with one presentation. |
| 4 | [Switch applications and tests](migration.md#phase-4-switch-applications-and-tests) | The public GUI, gallery and test driver use FPAS windows on each target. |
| 5 | [Remove the app layer](migration.md#phase-5-remove-the-app-layer) | A clean SDK passes the release checks without exporting or loading any `cui_app_*` symbol. |

Record the [reference results](migration.md#record-the-reference-results) in phase 0.
Keep the existing host available for comparison until phase 4.
Do not add a public option to switch between two GUI hosts.

## Backend and renderer decisions

The target SDK supports the three native window protocols in `Std.Ui.Window`: Win32, X11 and Wayland.
On Linux, one SDK selects Wayland or X11 at runtime through `Std.Ui.Window`.
Remove `FPAS_CUI_BACKEND` (including `sdl2`, `sdl3`, `glfw` and separate Linux CUI backend builds) and `FPAS_CUI_BACKEND_NOTICES` with the CUI app layer in phase 5.

The target SDK supports two renderers, FPAS Vulkan and CUI software.
For desktop applications, `Gui.Renderer.Automatic` prefers hardware Vulkan and falls back to software.
Game overlays share the game's Vulkan presenter.
Remove OpenGL, Direct3D 12 and the GUI-specific GLSL API during the migration.
See [renderer selection](rendering.md#renderer-selection) for explicit requests and failure behavior.

## Remaining decisions before the switch

- Record any change to public options, desktop capabilities or application requirements before phase 4.
  Keep the existing behavior until each change has a decision and a test.
- Verify the [phase 0 scenarios](contract.md#acceptance) on each backend.
  Resolve any missing CUI capability before switching the affected path.

The migration needs no language changes. Obtain approval before adding a third-party DLL.
