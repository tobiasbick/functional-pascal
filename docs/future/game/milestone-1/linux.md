# Linux window adapters

Implement [step 1.7](README.md#implementation-sequence) in two passes.
Use the same [public events](window.md#event-contract), [display requests](display.md) and [Vulkan presenter](vulkan.md) on both paths.
Select the desktop at run time within the Linux target. Load only the selected client interfaces.

Let a test require X11 or Wayland. A forced selection must report unavailability without switching.
For automatic selection, try a usable Wayland session and then X11 if connection or required globals are absent.
Close partially opened connections before retrying. Report the selected backend and the reason for any retry.
Never change backend after returning an open window.

## X11

1. Bind [XCB](https://xcb.freedesktop.org/tutorial/) in FPAS. Verify request cookies returned by value, event layouts, reply ownership and error objects.
   Check the connection, obtain the screen, choose a compatible visual and create the window.
2. Select exposure, structure, focus, key, button and motion notifications.
   Set the title and `WM_DELETE_WINDOW` protocol before mapping. Confirm that the window mapped.
3. Flush requests before sleeping. Drain queued events before polling the connection descriptor and the wake descriptor.
   Recheck buffered events after a reply. Handle a closed connection even if no event was returned.
   Release each native event, reply and error exactly once.
4. Handle `ConfigureNotify`, expose, unmap, remap and the close client message.
   Compare the actual client pixels with the latest requested size. Invalidate key and pointer state on focus loss.
5. Check the window manager's supported atoms. Request [fullscreen](https://specifications.freedesktop.org/wm/latest/ar01s05.html) with a root client message.
   Check the resulting property and geometry. Report an unsupported output choice when placement cannot be confirmed.
6. Use [RandR](https://x.org/releases/X11R7.7/doc/randrproto/randrproto.txt) only after extension and version discovery.
   Read outputs, controllers, modes, positions, rotation and configuration timestamps.
   Save the full affected controller configuration before switching.
7. For the first physical switch, require one active output on the controller and a mode that fits the existing screen bounds.
   Reject changes that would alter another output. On a stale timestamp, refresh the topology and require a new selection.
   Read back the mode before confirmation. Restore only a configuration the session still owns.
8. Pass the same connection and window ID to [vkCreateXcbSurfaceKHR](https://docs.vulkan.org/refpages/latest/refpages/source/vkCreateXcbSurfaceKHR.html).
   Destroy the Vulkan surface before destroying the window or disconnecting.

Under XWayland, exercise the X11 path. A virtual output does not establish physical mode control.
Test monitor switching on a native X11 session separately.

## Wayland

1. Bind the installed [Wayland client API](https://wayland.freedesktop.org/docs/html/apb.html).
   Implement protocol requests and listener descriptions in FPAS.
   Use the exported marshalling operations with typed argument arrays. Header-only C wrappers are unavailable as dynamic symbols.
2. Discover registry globals. Bind compatible versions of `wl_compositor` and `xdg_wm_base`.
   Track output and seat additions and removals. Release listeners before their storage expires.
3. Create a `wl_surface` and an [xdg-shell](https://wayland.app/protocols/xdg-shell) toplevel.
   Set the title, commit without a buffer and wait for the initial configure.
   Respond to pings during startup. Bound the initial wait and handle compositor disconnect.
4. Collect size and state from toplevel events. Apply them together at `xdg_surface.configure`.
   A zero suggested dimension lets the client choose. It does not imply a minimized surface.
   Acknowledge the applicable serial before presenting content for that configuration.
5. Track surface scale and output changes. Convert logical coordinates to buffer pixels once.
   Start with integer scale. Use [fractional scale](https://wayland.app/protocols/fractional-scale-v1) with a [viewport](https://wayland.app/protocols/viewporter) only after negotiation and tests.
6. Request fullscreen on a live output. Confirm the fullscreen state from the configure event.
   Track output enter and leave events separately. Report an unknown output if the compositor cannot confirm placement.
   The compositor controls placement and the physical mode. Return `ModeUnsupported` for a physical switch.
   Continue to support a separate application render resolution.
7. Dispatch pending callbacks before preparing a read. Flush outgoing requests. If the socket is full, wait for writable readiness too.
   After a successful prepare, either read events or cancel that read on timeout, interruption, wake or error.
   Cancel a pending read before entering other operations that can dispatch on the connection.
8. Create the [Wayland Vulkan surface](https://docs.vulkan.org/refpages/latest/refpages/source/vkCreateWaylandSurfaceKHR.html) from this display and surface.
   Keep the display live across driver operations. Release Vulkan resources, roles, surface, remaining proxies and connection in dependency order.

Test the actual Wayland path with X11 unavailable.
Include a compositor that chooses its own size, refuses fullscreen or removes the selected output.

## Input and waiting

- Normalize physical keys, repeat and modifiers from each protocol. Verify Alt+Enter on two keyboard layouts.
  Keep keyboard layout text entry outside this milestone. Do not equate physical codes with Unicode.
- Bind and release pointer and keyboard capabilities as the seat changes. Release any received file descriptor even when its contents are unused.
- Use [poll](https://man7.org/linux/man-pages/man2/poll.2.html) with the display descriptor and an [eventfd](https://man7.org/linux/man-pages/man2/eventfd.2.html) for host wakes.
  Use an infinite wait only when no deadline exists. Recompute the remaining time after an interruption.
- Record native X11, XWayland, native Wayland and WSLg runs separately in the [verification matrix](verification.md).
