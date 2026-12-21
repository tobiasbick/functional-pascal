# Window and presentation acceptance

Use these checks for [milestone 1](README.md). All results are pending.
Keep portable tests, native failure tests and interactive display checks separate.

## Automated tests

Register FPAS test projects in [the workspace](../../../../fpas.workspace).
Follow the [MVU test project](../../../../tests/fpas/std/ui/mvu-tests.fpasproj) for portable tests.
Register native test namespaces in [native tests](../../../../tests/native/native-tests.fpasproj).
Default verification must run on a machine without a display or Vulkan driver.

Test the actual decision routines with recorded inputs. Use deterministic FPAS substitutes for native operations that return status and resource IDs.
Keep the substitute and call trace in the test fixture.
If a probe needs private units, build it against an isolated SDK copy under `.temp-data/` with `--std-root`.
Expose the required probe only in that copy. Verify that a consumer of the published SDK cannot import private units.

| Case | Stimulus | Pass condition |
| --- | --- | --- |
| ABI | Check structure sizes, member offsets, signed values, handles and a nested callback on each target. | Values match the target ABI. A callback sees valid state during creation and destruction. |
| Ownership | Fail each acquisition in turn, including partial swapchain creation. | Each acquired ID is released once after its dependents. No unacquired ID is released. |
| Event order | Interleave two resizes, a click, focus loss and close. Fill the queue with motion and key events. | The click uses the displayed transform. No held key survives focus loss. Close survives overflow. |
| Wait | Post work before waiting, during the wait and during wake reset. Interrupt a timed wait. | All accepted work runs once. No lost wake or extended deadline. |
| Mode changes | Use stale IDs, denied requests, a late confirmation, timeout, close and a disconnected output. | Exactly one terminal result per accepted request. Restore the owned configuration only. |
| Missing support | Remove a loader symbol, an instance extension, a device extension or a present queue. | Report the matching failure. A window-only consumer still works. |
| Selection | Supply split queues, a fixed extent, an unconstrained extent, a zero maximum image count and FIFO-only support. | Choices stay within capabilities. The actual image count sizes all per-image arrays. |
| Submission | Inject timeout, out of date before submit, suboptimal acquisition, failed submit and out of date after submit. | No wait on an unsignaled orphan fence. No double submission or premature semaphore reuse. |
| Recovery | Lose the surface, then the device. Fail replacement after retiring the previous swapchain. | No acquisition from a retired handle. Recovery is bounded. The host can close. |
| Suspension | Minimize, change scale twice and restore. | No frame while suspended. The next frame uses the last confirmed extent. |

## Interactive matrix

Run the same [demonstration](README.md#demonstration) with the installed SDK.
Record the requested backend, active connection, Vulkan device type, present mode and actual dimensions.
A software Vulkan device can exercise the API. Keep its results separate from GPU evidence.

| Session | Required observations |
| --- | --- |
| Windows x86-64 | Native Win32 surface, resize across two DPI settings, Alt+Tab, Alt+Enter, temporary mode change and restoration |
| Linux x86-64 on X11 | XCB surface, window manager confirmation, RandR mode switch on a suitable output and restoration |
| Linux x86-64 on Wayland | Wayland surface, initial configure, scale changes, fullscreen confirmation or rejection, explicit physical mode refusal |
| XWayland or WSLg | Record the actual protocol and driver. Exercise supported paths and visible capability failures. |

1. Verify both colors through independent observation of the window. Capture the client center after each change.
   Check the color with a tolerance appropriate to the selected color space. A title change alone cannot pass.
2. Minimize, restore, resize rapidly, move between monitors and close during a pending transition.
   Verify the final visible size and screen bounds.
3. On a dedicated interactive display, save the baseline configuration. Exercise confirmation, timeout and focus loss separately.
   Read back the output configuration after each run. Keep physical switches out of unattended tests.
4. Force a missing capability and verify the visible error. Do not count fallback to another desktop as success.
5. Where a system validation layer is available, repeat with validation enabled. Keep the report separate from release measurements.
   Never require a new validation library in the SDK.

## Measurements and release

- After the last repaint, observe 60 seconds with no scheduled work. Count waits, wakes, submissions and presentations.
  Require zero timer-driven wakes and zero redundant frames. Attribute OS messages separately.
- Repeat open, present, resize, minimize, restore and close 100 times. Record live FPAS owners, native handles or file descriptors and memory after warmup.
  Require zero outstanding owned objects after each cycle. Investigate sustained growth separately from driver caches.
- Count acquire retries and rebuilds per confirmed geometry. Check that the program remains responsive when presentation stalls.
  A timeout must yield to the event loop. Never run a retry loop while hidden.
- Keep traces and local captures under `.temp-data/`. Summarize counts and unresolved cases without machine identifiers.

For implementation changes, format the affected FPAS sources, check the workspace and run focused tests.
Run [quick and full verification](../../../pascal/program-structure/bootstrap.md#verify-a-change) with Windows tools on Windows and Linux tools on Linux.
On WSL, build on the distribution's Linux filesystem. Run the window-only and Vulkan examples outside the checkout.
Record each result as passed, failed or unavailable with the reason. Keep required checks open until they pass.
