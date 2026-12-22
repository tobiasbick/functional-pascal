# Window and presentation acceptance

Use these checks for [milestone 1](README.md). See the [current evidence](#current-evidence) below.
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
3. Save the virtual display configuration. Exercise confirmation, timeout and focus loss separately.
   Read back the output configuration after each run.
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

## Current evidence

These observations apply to the milestone 1 working tree based on `8f90f72ea`.
Use the [window commands](../../../pascal/std/ui/window/testing.md) and
[presentation commands](../../../pascal/std/graphics/vulkan/testing.md) to repeat the checks.
Run [the example](../../../pascal/std/graphics/vulkan/example.md) with `--once` for a single frame.

| Target | Verification | Workspace result |
| --- | --- | --- |
| Windows x86-64 | `verify.cmd quick` and `verify.cmd full` passed. | 51 projects checked. 2775 tests passed, 0 failed. |
| Linux x86-64 on WSL | `sh ./verify quick` and `sh ./verify full` passed on the Linux filesystem. | 51 projects checked. 2820 tests passed, 0 failed. |

On each target all seven bootstrap tests passed. Both compilers passed `fmt --check` for the changed FPAS sources.
The workspace checks include the missing presentation capabilities and the
[imported C data regression](../../../pascal/std/interop-c.md#test-libraries).

### Desktop observations

| Environment and probe | Observed result |
| --- | --- |
| Windows x86-64, Win32, integrated GPU | The lifetime, event and mode probes passed. At 144 DPI the initial 960 × 540 client used 1440 × 810 pixels. The visible center was blue, yellow and then blue after restoration. Ten resizes and a minimize and restore produced one additional swapchain generation. |
| Win32, `present.fpas --fullscreen` | FIFO and immediate presentation worked with three images. The probe presented in borderless mode at 3840 × 2160 and returned to the resized 827 × 454 client. A separate mode probe restored the original 1440 × 810 client. |
| Win32, example input | Messages to the test window exercised Space, primary click, V, Alt+Enter with repeat and Escape. The title, client coordinates and visible colors matched. Escape restored the window and then closed it. |
| Win32, `measure.fpas` | During 60016 ms, one wait expired with zero event wakes, redraws or additional frames. |
| Win32 private test desktop, `measure.fpas --cycles` | 100 cycles passed. Handle samples ranged from 230 to 231 after startup. USER and GDI counts stayed at 2 and 9. Private memory was 195264 KiB at cycle 50 and 195384 KiB at cycle 100. |
| Linux x86-64, WSLg XWayland, XCB, software Vulkan | The lifetime and event probes passed. FIFO and immediate presentation worked with four images. The fullscreen probe presented at 3840 × 2160 and returned to 960 × 540. |
| Linux x86-64, WSLg Wayland, software Vulkan | The lifetime and event probes passed. FIFO used five images. Immediate presentation and physical mode requests were unavailable. Borderless presentation at 3840 × 2160 returned to 960 × 540. |
| WSLg Wayland, `measure.fpas` | During 60050 ms, one wait expired with zero event wakes, redraws or additional frames. |
| Missing loader | Isolated SDK copies on Windows and Linux reported `MissingLoader`. A title change still worked. The example returned exit code 1. |
| Missing desktop library | Separate SDK copies with one absent Linux client library each ran on the other desktop. Both forced requests for the absent library failed with exit code 1. |
| Linux Xvfb, software Vulkan, `measure.fpas --colors` | XCB read the expected blue and yellow center pixels from the window on a 24-bit screen. |
| Linux Xvfb, software Vulkan, `measure.fpas --x11` | During 60060 ms, one wait expired with zero event wakes, redraws or additional frames. |
| Linux Xvfb, `measure.fpas --cycles` | 100 cycles passed. Five file descriptors remained at each sample. Resident memory was 96152 KiB at cycle 10, 98320 KiB at cycle 50 and 99112 KiB at cycle 100. |
| Installed SDK outside the checkout | Window lifetime and Vulkan presentation passed on both targets. X11 and Wayland each cancelled a pending fullscreen request on close and delivered the close event. |

An extended probe repeated the same cycle 300 times.
On Win32 the process had 236 handles after cycles 1 and 300, with 237 at some intermediate samples.
On Xvfb the first extended run lost the display connection after cycle 270.
With `-noreset` on the virtual X server, all 300 cycles passed with five descriptors at each sample.
These counts do not establish a bound on memory use.

### Simulated Win32 settings

A private Win32 desktop hosted real windows. In a separate SDK copy, FPAS functions replaced
`ChangeDisplaySettingsExW` and the readback of a changed configuration.
The test binary contained no binding for changing the desktop resolution.

All eight cases passed. The probe checked normal restoration, rejection during the initial test,
rejection during the switch, mismatched readback, focus loss, an external change,
a failed restore followed by a successful retry and a disconnected output.
It checked the native window placement and the order of the simulated settings calls.

### Virtual RandR changes

Xvfb reports no physical dimensions. The standard adapter therefore offers no physical modes on this server.
In an isolated SDK copy, the size check accepted only the zero-size virtual output named `screen`.
Openbox managed the test window. The probe added a 1024 × 600 mode to a 1280 × 720 Xvfb screen.

- The XCB adapter switched to the selected mode and confirmed the 1024 × 600 client.
  Returning to a window restored the 960 × 540 client and the original output mode.
- Cancellation during the request, focus loss and scope exit each restored the original mode.
  An independent `xrandr` query checked the result after the process exited.
- In a separate run, another X client changed the output to 800 × 600 during fullscreen.
  The application returned to windowed mode and left the new setting in place on exit.
- A copy of the Vulkan example received key events in its own queue.
  Enter kept the selected mode until Escape. Without confirmation the countdown ran from 15 to 1.
  The original window and output returned after 15013 ms.

### Linux VM

The x86-64 VM ran KWin on two virtual outputs with Mesa llvmpipe.
The SDK check passed for 55 projects. The window and graphics suites passed all 19 portable tests and 11 native tests.

| Check | Result |
| --- | --- |
| Wayland colors | The center pixel changed from RGB (0, 0, 255) to (255, 255, 0) after Space. |
| Output change | The yellow window moved from the first output at scale 1 to the second at scale 2. A 640 × 480 logical window used 1280 × 960 pixels. |
| Alt+Tab | Two switches transferred keyboard focus between two windows and back. The focused window received Space. |
| Fullscreen | The presenter switched from 960 × 540 to 1280 × 960 and back. Closing the window cancelled a pending change. |
| Idle | Wayland waited 60063 ms and X11 waited 60060 ms. Each run used one wait with zero event wakes, redraws or additional frames. |
| X11 lifecycle | All 100 cycles passed. Each sample showed four file descriptors. Resident memory at cycles 10, 50 and 100 was 101380, 104828 and 109192 KiB. |

A second run traced owner creation and release in a separate SDK copy.
Each cycle closed the presenter before the window. No owner remained after any cycle.
The runtime audit reported zero live managed bytes at exit.
The Khronos validation layer reported no errors during Wayland presentation or the 100 X11 cycles.
The fault tests used simulated driver replies for surface and device loss.
