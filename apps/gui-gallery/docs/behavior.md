# Gallery behavior tests

See [gallery verification](verification.md) for the automated runs and failure reports.
Use a native SDK with `Std.Test.Gui.Run` and its matching CUI library.
Put the SDK on `PATH`. On Linux and FreeBSD, add its library directory to `LD_LIBRARY_PATH`.
Run these commands in the directory that contains [the workspace](../gui-gallery.workspace).

```sh
fpas check gui-gallery.workspace
fpas test --filter Behavior --jobs 1 gui-gallery.workspace
```

Expect 79 cases, including 29 complete page scenes.
These tests need no display, font installation, CLR checkout, .NET SDK or video decoder.
Run the [pixel tests](../README.md#pixel-test) separately in a graphical session.

## Real window

The [behavior tests](../tests/behavior/journey.fpas) and the [window program](../tests/window.fpas) run the same
[journeys](../tests/support/journeys.fpas). Each step sends input directly to CUI and returns a snapshot.
The [test host](../tests/support/host.fpas) dispatches the widget messages through the [application update](../src/app/host.fpas).
The resize check uses the [viewport subscription](../src/app/view.fpas).

Use the separate [window project](../tests/window.fpasproj) with an installed SDK that provides `Std.Test.Gui.RunWindow`.
Run the following command from the gallery directory. The windows open in sequence on the current desktop.
Keep other input away from the test windows. No desktop switch or special Windows permission is required.

```sh
fpas run tests/window.fpasproj
```

On Linux without a display, use `xvfb-run -a -s '-screen 0 1920x1200x24 -noreset' fpas run tests/window.fpasproj`.
Expect `PASS title`, `PASS desktop`, `PASS drawer` and `PASS browse`, followed by `PASS page 0` through `PASS page 33`.
The [title test](../tests/support/chrome.fpas) checks both named segments at widths of 1100 and 550 points.
Each tool must fit inside the main segment and send its command exactly once.
The test and the interactive gallery use the same [window view](../src/app/view.fpas).

The [test host](../tests/support/host.fpas) selects software rendering when `CUI_RENDERER` is unset or empty.
Set `CUI_RENDERER` to `software` or `vulkan` to require that renderer.
An unsupported selection or a fallback fails the test.
See [renderer checks](verification.md#choose-a-window-renderer) for commands.

1. Open the palette and dismiss it with Escape.
2. Select Inputs from the sidebar at 1240 points or from the drawer at 740 points.
3. Insert one `x` in the name field and press Tab. Check the email focus and retained name.
4. Increase the width by 32 points. Check the measured viewport and the model. Both windows have a sidebar.
5. Inject focus loss and return through CUI. Check the retained edit.

Browse starts at 1080 × 900. Select Browse and Save. Switch to dark mode during Save.
Resize to 740 × 900 and check that the saving indicator and dark theme survive.
Select Reset. Open Overlays through the drawer, open the notifications sheet and dismiss it with Escape.

Each resize and layout wait has a 60-frame limit. The gallery checks widget behavior.
OS focus transfer, close cancellation and process cleanup belong to separate platform integration tests.

## Native Windows input

The [Windows probe](../tests/win32.fpas) moves the desktop pointer and sends real mouse clicks.
Run it on an idle Windows desktop with a separate, visible gallery window.
Leave the default page, theme and size unchanged. Keep the pointer still during the test.
Build the [gallery](../gui-gallery.fpasproj) and the probe from the gallery directory in PowerShell.

```powershell
fpas build gui-gallery.fpasproj .temp-data/gallery.exe
fpas build tests/win32.fpas .temp-data/input.exe
$gallery = Start-Process .temp-data/gallery.exe -PassThru
try {
    Start-Sleep -Seconds 3
    $gallery.Refresh()
    .temp-data/input.exe $gallery.MainWindowHandle $gallery.Id
    if ($LASTEXITCODE -ne 0) { throw 'Windows input test failed' }
} finally {
    if (!$gallery.HasExited) { [void]$gallery.CloseMainWindow() }
}
```

The probe checks the window owner, DPI-scaled hit regions and the selection change from Overview to Buttons.
It maximizes and restores the window with the button and with double-clicks on both caption segments.
It then drags the right edge and clicks Minimize.

## Page journeys

The [page runner](../tests/support/pages.fpas) opens each page in a fresh 1240 × 900 session.
The [headless cases](../tests/behavior/pages.fpas) use the same assertions as the window test.
Disclosure (13), Social and media (17), Canvas and bars (28), App chrome (30) and Text and display (32)
load textures. Run these five in a real window.

To repeat only the grid and the canvas, pass their zero-based [catalog](../src/shared/catalog.fpas) indices.

```sh
fpas run tests/window.fpasproj -- 15 28
```

[Input steps](../tests/support/steps.fpas) use the current control bounds. Scrolling stops after 25 attempts.
Use an installed SDK with its matching CUI library. The [inspection helpers](../tests/support/inspection.fpas)
read clipped hit areas, text, focus, selection, scroll positions and overlay anchors after layout.
Resolve parts again after a layout change. The reader test targets the Install row and compares both scroll offsets.
The JSON and swatch canvases still use logical points at the stated viewport.
The [surface cases](../tests/behavior/surfaces.fpas) check hints, notifications and both launchers of the project dialog.
The [detail cases](../tests/behavior/details.fpas) cover breadcrumbs, tabs, profile edits, time, date, focus and drawer scrolling.
Simulated file drops check the destination, order and extension filter without reading files or injecting OS events.

| Test group | Examples |
| --- | --- |
| [Interaction](../tests/support/interaction.fpas) | Sidebar order, simultaneous and split clicks, hold and cancel, selection, dismissal and delayed save |
| [Editing](../tests/support/editing.fpas) | Unicode, password deletion, staged text, dates, nested rows, grid commit and cancel, calendar and node drags |
| [Media](../tests/support/media.fpas) | Upload results, synthetic files, replay, mixer, voice clock, composer and terminal |
| [Display](../tests/support/display.fpas) | Reader outline, JSON, chart data, tools, palette and timeline playback |
| [Chrome](../tests/support/chrome.fpas) | Title bar actions, deferred placement and clipboard replies, mirrored layout and invalid input |

The driver renders the normal gallery view and dispatches its messages in order.
Tests take timer and command callbacks from the application subscriptions. They choose when to deliver a result.
They never need a real clipboard value, a microphone, a user file or an external service.
The [source map](../tests/inventory/phase-4.md) records the limits of these observations.

The [retained state cases](../tests/behavior/retained.fpas) use fresh headless sessions.
They exercise UTF-8 tag commits, invalid numeric input, navigation during confirmation, a held success timer
and clicks outside a drawer. For scroll reset, the test moves the viewport with the wheel, then checks the exact
host request emitted by reselection and return. The driver leaves host commands to the application.

## Layout boundaries

Run `fpas test tests/fast.fpasproj --jobs 1 --filter Tests.Behavior.Layout`.
The [layout cases](../tests/behavior/layout.fpas) compare visible child positions after layout.
They cover two and four grid columns, wrapping, gaps, flexible space, two-axis scrolling and automatic reading direction.
Use a 520-point headless surface to force stacked fields and wrapped chips. The window minimum remains 720 points.

[Indicators](../tests/behavior/indicators.fpas) measures fixed, percentage and fill skeletons across resizes.
It checks mapped progress, timeline text, meter limits, ring captions and the hit targets left after dismissal.
[Layout](../tests/behavior/layout.fpas) also checks compact pagination and stepper bounds. To detect stray spacer paint,
it compares draw geometry with two colors at zero height and repeats at a positive height as a control.
The cursor test advances the graph by eight seconds. [Canvas](../tests/support/editing.fpas) checks the result card in a real window.

[Targets](../tests/behavior/targets.fpas) drives the password eye, tag removal, calendar, color picker and dialog close button.
The color picker test enters a hexadecimal RGB value and checks that the alpha channel stays unchanged.
The grid test cycles through both sort directions and verifies that the third click restores the source order and keeps edits.
It passes the current subscription shortcuts through the same key handler as the window.
[Surfaces](../tests/behavior/surfaces.fpas) checks the account and reaction focus targets and anchored tooltips.
A tooltip check verifies the string shown by CUI. It does not exercise an operating system accessibility service.

## Remove one language

The [test](../tests/behavior/pickers.fpas) uses the [selection journey](../tests/support/selection.fpas).
The journey calls [Update](../src/app/update.fpas) to select Pickers.
The [test host](../tests/support/host.fpas) builds the [application view](../src/app/view.fpas).
It records the completed frame and then applies each message to the model.
The test uses the [page control](../src/pages/pickers/view.fpas) and its [actual update](../src/pages/pickers/update.fpas).

1. Start at 1080 × 900 logical units with reduced motion and scale one.
2. Wait up to five frames or 200 ms of simulated time for `langs`.
3. Move to the first clear icon. It has no public ID. Use the field origin plus 39 units and the vertical midpoint.
4. Press and release the left button in separate frames. Each step advances time by 1/60 second.
5. Expect a single `Picker(SetLanguages(...))` on release. The model contains Rust and Swift.
   The submitted flags still include C for that frame.
6. Present the new model. Verify the two remaining chips, no further message, the same page and the same date range.

For a negative control, expect the message on press in a disposable copy.
The assertion must report the frame, the expected selection and an empty actual batch.
A compilation failure does not count.

Keep each new scenario in [the test project](../tests/gui-gallery-tests.fpasproj).
Return evidence from the driver before making assertions.
Use a fresh context per journey. Never add test switches to the application.
See the [source inventory](../tests/inventory/README.md) and [migration plan](future/behavior-tests.md).

## Popup tests

The [menu scenarios](../tests/support/menus.fpas) use the actual Pickers and AI pages.
The [required tests](../tests/behavior/menus.fpas) check the exact messages and the state after dispatch.

- Start with C, Rust and Swift selected. Open Languages, enter Rust and advance the highlight.
  Only Rust must change. A second Enter restores Rust and proves that the list still accepts input.
  This checks the original item through its effect. The public API does not expose a checkbox ID.
- Start the composer on the second model. Select the first model and verify the full edit message.
  After Escape, Enter on the focused trigger can reopen the menu. A new Down and Enter must commit the choice.

The [menu diagnostics](../tests/diagnostics/menus.fpas) use the same setup.
Keep motion enabled. Let the menu open for 30 frames before sending Down.
Test activation during dismissal and on a disabled frame without clearing focus externally.
Check the model again after the animation. Check trigger focus after search separately.

## Hover card

The [hover scenario](../tests/support/hover.fpas) uses the exported [assignee row](../src/pages/disclosure/view.fpas).
The row excludes the countdowns and animated veils. The full page also needs a texture renderer for its landscape.
The test dispatches link messages through the application update.

The [required test](../tests/behavior/disclosure.fpas) checks the initial delay, hold, release, pointer crossing, grace period, Escape and reentry.
The [deadline tests](../tests/diagnostics/disclosure.fpas) inspect the redraw flag and next wakeup at held frames 40 and 41.
With no other timer, expect a negative wakeup. With a one-second timer, expect its remaining time.

## Run strict diagnostics

Run `fpas run tests/verify.fpasproj -- diagnostics` to collect a report for the installed SDK.
The [diagnostic project](../tests/diagnostics.fpasproj) includes the behavior suite and fourteen additional tests.
It stays outside the application workspace while the installed library has known failures.

- [Calendar](../tests/diagnostics/calendar.fpas) clicks day 17. The date changes and the popup closes, but the field loses focus.
- [Mapped alerts](../tests/diagnostics/alert.fpas) check for one dismissal while the view remains present and a fresh alert after removal.
  The pinned build sends another message for the hidden alert and keeps the same ID hidden when reinserted.
- [Country selection](../tests/diagnostics/country.fpas) clicks Japan. The menu closes and updates the country, but the field loses focus.
- [Compact drawer](../tests/diagnostics/drawer.fpas) expects visible accents on opening at 740 × 820. Scrolling reaches them.
- [Number input](../tests/diagnostics/number.fpas) focuses Seats at 3 and sets the model to 7. Appending 1 produces 31. Expect 71.
- [Theme switch](../tests/diagnostics/theme.fpas) changes the theme by pointer. Focus is lost on the next frame before Space can switch it back.
- [Menus](../tests/diagnostics/menus.fpas) checks trigger focus, dismissal and disabled input.
- [Hover](../tests/diagnostics/disclosure.fpas) checks idle deadlines with and without another timer.

Run from the application directory. On Linux and FreeBSD, set `CUI_DIR` to an isolated directory containing the candidate `libcui.so` built with the SDK inspection entry point.

```sh
sha256sum "$CUI_DIR/libcui.so"
LD_LIBRARY_PATH="$CUI_DIR" fpas test --jobs 1 tests/diagnostics.fpasproj
LD_LIBRARY_PATH="$CUI_DIR" fpas test --no-build --jobs 1 tests/diagnostics.fpasproj
```

Change `CUI_DIR` between runs. Check the loaded path with `LD_DEBUG=libs` on glibc.
Keep the same test binary and viewport. Review each failure against the [revision results](future/behavior-tests.md).
Only the expected assertion demonstrates a regression. Keep the SDK library unchanged.
