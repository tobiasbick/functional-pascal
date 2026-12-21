# Milestone 1. Native window and Vulkan presentation

Deliver one FPAS example that opens a window, accepts input and presents a solid color.
The caller owns the event loop. Changing the display mode must preserve the windowed placement.
Start with Win32. Run the same example on X11 and then on native Wayland.

This milestone excludes audio, textures, shaders, game rules, continuous animation and the game clock.
Use the [library boundaries](../architecture.md). Each step below builds on a visible or testable result.

## Implementation sequence

| Step | Work | Stop and verify before continuing |
| --- | --- | --- |
| 1.1 | [Win32 lifetime](windows.md#open-one-window). Create one resizable window with a 960 × 540 client area at scale 1. | Create, close and reopen on the main thread. A failed open leaves no window, callback context or class registration. |
| 1.2 | [Window and events](window.md). Add the application loop, keyboard, pointer, focus, redraw and wake requests. | The title changes on input. An idle window blocks. Closing while idle terminates the program. |
| 1.3 | [Vulkan setup](vulkan.md#select-a-device). Resolve the loader, create the surface and choose a device and queues. | Report the actual choices. Reject a graphics queue without a presentation path. Exercise a missing loader. |
| 1.4 | [First image](vulkan.md#present-a-color). Acquire, clear, submit and present with VSync. | Show two distinct colors on command. Verify a successful present and the displayed result. |
| 1.5 | [Resize and recovery](vulkan.md#rebuild-and-release). Handle scale, minimize, restore, surface loss and presentation options. | Resize repeatedly. Submit no work at zero extent. Restore and present the latest color once. |
| 1.6 | [Display modes](display.md). Select monitors, switch window modes and restore the desktop. | Check Alt+Enter, Alt+Tab, rejected modes, disconnection and shutdown during a transition. |
| 1.7 | [X11](linux.md#x11) followed by [Wayland](linux.md#wayland). Implement each adapter and its Vulkan surface. | Run the same program without OS branches. Record the active window system and its capabilities. |
| 1.8 | [Acceptance](verification.md). Repeat the lifecycle and fault tests and measure idle work and resource use. | Publish only the cases with evidence. List blocked hardware cases separately. |

## Source and test locations

See the [window API](../../../pascal/std/ui/window.md), [presenter API](../../../pascal/std/graphics/vulkan.md)
and [runnable example](../../../pascal/std/graphics/vulkan/example.md).
Use the [evidence table](verification.md#current-evidence) to distinguish completed checks from open cases.

| Location | Responsibility |
| --- | --- |
| `src/fpas/std/ui/window.fpas` | Public window operations and types |
| `src/fpas/std/ui/window/` | Event values, display transitions and private access to a borrowed native window |
| `src/fpas/std/ui/window/windows/`, `x11/`, `wayland/` | One binding and event adapter per desktop under the window directory |
| `src/fpas/std/graphics/vulkan.fpas` | Public Vulkan presentation operations |
| `src/fpas/std/graphics/vulkan/` | Loader, ABI declarations, device selection, surfaces, swapchain, commands and synchronization in separate units |
| `examples/std/graphics/vulkan/window.fpas` | One portable example using the public units and MVU |
| `tests/fpas/std/ui/window/`, `tests/fpas/std/graphics/` | Portable contract tests |
| `tests/native/window/`, `tests/native/graphics/` | ABI checks, controlled failure cases and interactive probes |

Keep the first two steps runnable without Vulkan.
Retain a window-only test after adding the presenter.
Keep the portable API buildable on both native targets during steps 1.1 to 1.6.
Until a desktop adapter is ready, return an explicit unavailable result on that target.
Do not count that result as a successful desktop test.
Do not add an empty graphics or game unit to satisfy a future import.

## Demonstration

1. Start windowed. Display the active backend, client pixels and presentation mode in the title or a diagnostic line.
2. Use Space to alternate between opaque blue and opaque yellow. A primary click reports the client position and changes the color.
3. Use Alt+Enter to toggle borderless fullscreen on the current monitor. Ignore key repeats.
4. Use V to request the other VSync setting. Show the effective mode or the reason for rejection.
5. Offer an explicit display and mode selection for the [temporary mode test](display.md#temporary-monitor-mode).
   Use the arrow keys to select a display and mode. Show dimensions and refresh rate before applying a choice.
   Enter requests the selected mode. A second Enter confirms it after readback. Never change the physical mode on startup.
6. Escape leaves fullscreen first. In a window it requests close. The system close action works in every state.

Report the confirmed state after each change. A driver or window manager can reject a request.
Use the [verification matrix](verification.md) before marking any step complete.

[Back to the roadmap](../README.md)
