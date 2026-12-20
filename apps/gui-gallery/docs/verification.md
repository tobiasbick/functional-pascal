# Verify the GUI gallery

Run the [verification project](../tests/verify.fpasproj) from the directory that contains
[gui-gallery.workspace](../gui-gallery.workspace). Use the installed native SDK and its matching CUI library.
Put the SDK directory first on `PATH`. On Linux, add the same directory to `LD_LIBRARY_PATH`.
The gallery contains all test sources, reference programs and expected images.
It can run outside a compiler checkout. Git supplies optional revision information.

## Select a run

| Command | When to run it | Checks |
| --- | --- | --- |
| `fpas run tests/verify.fpasproj -- fast` | After a change | Model, widget and verification tests without a display |
| `fpas run tests/verify.fpasproj -- full` | Before release and after gallery changes | Workspace check, fast tests, windows at two scales and exact software pixel comparisons |
| `fpas run tests/verify.fpasproj -- stress` | On a schedule or after timing changes | Six headless controls and three windows in 20 rounds and one reverse round |
| `fpas run tests/verify.fpasproj -- diagnostics` | To investigate CUI changes | Fourteen [strict probes](behavior.md#run-strict-diagnostics) on the installed library |

Use a Windows checkout and Windows tools on Windows. Run from a Linux filesystem under WSL.
Use one run per display. Close other windows that can take focus. Keep the pointer away from controls.
Install FFmpeg on `PATH` for `full`. On a Linux host without an X11 session, use a fresh display.

```sh
xvfb-run -a -s '-screen 0 1280x1024x24 -noreset -nolisten tcp' fpas run tests/verify.fpasproj -- full
xvfb-run -a -s '-screen 0 1280x1024x24 -noreset -nolisten tcp' fpas run tests/verify.fpasproj -- stress
```

Use the 1280 × 1024 Xvfb screen for [pixel tests](../README.md#pixel-test).
Keep `-noreset` so the X server stays ready between processes. Without it, opening the next window can fail.
A different pointer position can change a hover state.
The [runner](../tests/verification/runner.fpas) resolves the compiler with `fpas env --json`.
It hashes the SDK library and sets the library search path for child processes.
A headless frame checks that CUI loads. A separate window checks the requested renderer and the actual scale.
No desktop switch or system input automation is necessary.

## Choose a window renderer

The [window tests](behavior.md#real-window), `full` and `stress` use the software renderer by default.
Set `CUI_RENDERER` to `software`, `opengl`, `d3d12` or `vulkan` before the run.
Use `d3d12` with a Direct3D 12 build on Win32.
Use `vulkan` with a Vulkan build on X11 or Wayland.
The SDK must open the requested renderer. A fallback fails the window check.
The window backend depends on the SDK build. Test each backend separately.

On Linux, run all window cases with OpenGL or run two pages with Vulkan.

```sh
CUI_RENDERER=opengl fpas run tests/window.fpasproj
CUI_RENDERER=vulkan fpas run tests/window.fpasproj -- 15 28
```

In PowerShell, check Direct3D 12 at the active display scale.

```powershell
$savedRenderer = $env:CUI_RENDERER
try {
    $env:CUI_RENDERER = 'd3d12'
    fpas run tests/window.fpasproj -- probe
    fpas run tests/window.fpasproj -- desktop 5 28
} finally {
    $env:CUI_RENDERER = $savedRenderer
}
```

The probe prints the scale after the window opens. A window test checks layout and interaction.
Pixel comparisons always run with software rendering, including when a window test uses OpenGL, Direct3D 12 or Vulkan.

## What runs

The [entry point](../tests/verify.fpas) selects one mode. The [fast project](../tests/fast.fpasproj)
omits pixel tests. Keep its nonvisual test namespaces in sync with the [workspace tests](../tests/gui-gallery-tests.fpasproj).
All test workers run in sequence. Each scenario starts with a new model and driver.
The [window program](../tests/window.fpas) opens the desktop, drawer and Browse windows, then each catalog page.
Scale 1.25 repeats the same assertions only when the probe reports 1.25.
The two Edit window widths are 1240 and 740 logical points. Browse starts at 1080 × 900.
[Page journeys](behavior.md#page-journeys) start at 1240 × 900.

The reference and gallery programs build once per full run.
Each [capture](../tests/pixelcomparison.fpas) starts a new process at scale 1 with software rendering.
The [capture suite](../tests/pixels.fpas) requires zero differing RGBA pixels.
The [Layout comparison](layout.md) uses the application view with a fixed 18 ms step to position its animated skeleton.
Four reviewed PNGs use Linux fonts. The report counts those cases as skipped on Windows.
The gallery driver sends input directly to CUI. The report counts OS input injection as blocked.

Stress runs `selection rust model reopen language hover desktop drawer browse` in that order.
Each round starts a new process with the same binary. A failure stops the repetitions.
Use the same [window project](../tests/window.fpasproj) to reproduce a single case or a sequence.

```sh
fpas run tests/window.fpasproj -- rust reopen
fpas run tests/window.fpasproj -- drawer
fpas run tests/window.fpasproj -- 15 28
```

## Read a report

Each invocation prints its own `.temp-data/verify-*` directory. Open `report.txt` there.
The [report writer](../tests/verification/report.fpas) records the source revision when available,
SDK version, CUI SHA-256, platform, window renderer, commands, durations and results.
The [report tests](../tests/verificationchecks.fpas) check exclusions, missing results and redaction.

- **Passed** counts successful native executions. A second scale or repetition counts separately.
- **Failed** counts failed tests and driver errors. An empty or invalid test report fails the group.
- **Blocked** counts unavailable capabilities. A missing required dependency prevents a complete run.
- **Skipped** includes platform exclusions, the separate strict probes in a full run and remaining cases after a stopped round.
- **CLR-only** counts the two publishing contracts in the [source inventory](../tests/inventory/widgets.md).

Exit status 0 means the required checks passed. Status 1 means a check failed.
Status 2 indicates incorrect usage or a missing prerequisite.
Optional backend limits remain visible on success. Use the [source map](../tests/inventory/phase-4.md)
to review individual expectations. Native execution counts do not measure the 1,375 source checkpoints.

## Investigate a failure

1. Keep the first run directory. Repeat the smallest failing test with the same renderer, scale and library.
2. Open the failed group's `.trace` file. Find the scenario and the last checked invariant.
   The [frame recorder](../tests/support/evidence.fpas) writes input before each step.
   Read the frame number, simulated elapsed time, viewport, focus, bounds, enabled flags and popup indicators.
   Message names follow dispatch order. Model fields, redraw and wakeup describe the state before the next input.
3. For a timeout, check the last input and process status. For a pixel mismatch, open the retained
   `reference.png`, `actual.png` and `difference.pgm`. White pixels mark differences.
4. Follow the [ownership checks](future/behavior-tests.md#assign-a-failure-to-its-owner) before assigning the failure.

Use synthetic data only. The recorder omits entered text and private message payloads.
The report keeps numeric and Boolean observations and removes private strings and directory names.
Use the linked test source for text expectations. The runner removes successful traces, captures and temporary binaries.
