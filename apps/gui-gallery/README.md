# FPas GUI based on CUI

Explore the CUI component gallery in a desktop window or a browser. Both targets use the same FPAS project, pages and MVU updates.
[Gallery source](src/main.fpas)

## CUI acceptance criteria

Use only widgets, options and behavior from the [pinned CUI version](https://github.com/tobiasbick/CUI/tree/f6e58e61ab16ee3f4a51ab1eb6266c65f8a78d25). Report a missing reference before adding a feature.
Preserve the upstream scene’s data, layout, styling and interactions. Verify the direct CUI fixture independently of the FPAS implementation.
Extend the [pixel test](#pixel-test) for each new or changed scene. Match viewport, scale, fonts, renderer, theme, accent, input and animation timing.
Require **zero differing RGBA pixels**. Investigate differences before accepting a change. A missing comparison leaves the scene unverified.

## Build and run

Add the native FPAS SDK directory to `PATH`. On Windows, the same directory supplies `cui.dll`.
On Linux and FreeBSD, add the SDK directory to `LD_LIBRARY_PATH` for `libcui.so`, or start with `fpas run gui-gallery.fpasproj`.
Use an X11 display for the default SDK or a Wayland session for a native Wayland build.
See [window renderer tests](docs/verification.md#choose-a-window-renderer) to check software and Vulkan.

Run these commands from this directory on Linux or FreeBSD.

```sh
mkdir -p .temp-data
fpas build gui-gallery.fpasproj .temp-data/gui-gallery
./.temp-data/gui-gallery
```

In PowerShell on Windows, run these commands from the same directory.

```powershell
New-Item -ItemType Directory -Force .temp-data
fpas build gui-gallery.fpasproj .temp-data/gui-gallery.exe
.\.temp-data\gui-gallery.exe
```

[App project](gui-gallery.fpasproj) · [App workspace](gui-gallery.workspace)

## Browser

Use an FPAS SDK with `web/cui-wasm32.wasm` and the matching browser modules.
Put the SDK directory first on `PATH`. From the directory that contains `gui-gallery.fpasproj`, run this command on Windows, Linux or FreeBSD.

```sh
fpas run tools/web.fpas
```

Open [the local gallery](http://127.0.0.1:8080/) after the build completes.
Press Ctrl+C in the terminal to stop the server. Close the browser tab to end its session.
The browser must support WebAssembly exception handling and tail calls.

| Command | Result |
| --- | --- |
| `fpas run tools/web.fpas -- build` | Build the static site in `.temp-data/site/` without starting a server. |
| `fpas run tools/web.fpas -- serve` | Serve the built site on the loopback interface without a rebuild. |
| `fpas check --target web-wasm32 gui-gallery.fpasproj` | Check the browser program without building the site. |

The [launcher](tools/web.fpas) calls the [site builder](tools/preview/build.fpas) and the [preview server](tools/preview/server.fpas).
The builder runs `fpas build --release --target web-wasm32 gui-gallery.fpasproj .temp-data/site/main.wasm`.
It copies the SDK host, widgets, the FPAS license and third-party notices. It also installs the [page](web/index.html) and [startup module](web/gallery.mjs).
To publish the gallery, serve the contents of `.temp-data/site/` over HTTPS.
Use `text/javascript` for `.mjs` and `application/wasm` for `.wasm`.

The browser opens Overview. Select any of the 34 destinations in the sidebar or the compact drawer.
The canvas follows the size of the tab. Click in the gallery or press Tab to give it keyboard focus.
On a touch screen, tap the menu button to open the drawer. Swipe up or down to scroll.
Hold briefly before dragging a control vertically.
The desktop scene arguments and PNG capture apply only to the native program.
See [Files](#files), [App chrome](#app-chrome) and [browser checks](docs/verification.md#browser).

## Gallery navigation

Each destination has a view under `src/pages/`. Pages with local state own their messages and updates. The app retains the state of inactive pages.
The [page router](src/app/pages.fpas) maps page messages to [app updates](src/app/update.fpas). Overview and Overlays apply this mapping directly to control actions.
The compact and docked layouts share the page content and navigation items. The [entry point](src/main.fpas) uses the [shared host](src/app/host.fpas) for the local date at startup and monotonic timestamps for playback.
Overview and Overlays use the same profile and preferences as Inputs and Selection. Pages share [section layouts](src/shared/sections.fpas). The [sample curves](src/shared/curves.fpas) supply the chart, meter and waveform data on both targets.

The window title is **FPas GUI Gallery**. Windows uses a CUI title bar in the navigation scenes. The docked sidebar extends to the top of the window. Its title segment shows the icon and title without a bottom border. The content segment holds the window buttons. In compact mode, one segment spans the window. Linux and FreeBSD keep the system frame. The compact header, drawer and sidebar show **FPas GUI based on CUI**. The layout and controls fixtures keep their system frames.

![Desktop overview](docs/images/overview.png)

The window opens at 1240 × 820 logical points. The 240-point sidebar becomes a 280-point drawer below 760 points. Select a destination to close the drawer and scroll to the top.
The sidebar lists 30 CUI gallery pages, App chrome, Layout, [Text and display](docs/text-and-display.md) and [Editing tools](docs/editing-tools.md).
Choose a theme and accent in the footer. Press Ctrl+K for commands or Ctrl+J to switch themes. Escape closes the drawer or palette.
Use `navigation 759` for the compact header, `drawer 759` for the drawer, `dark 760` for violet accents or `palette` for commands.
[Destinations](src/shared/catalog.fpas) · [Sidebar](src/app/sidebar.fpas) · [MVU model](src/app/state.fpas) · [View](src/app/view.fpas)

## Overview

Run `overview 1080` for the [landing page](src/pages/overview/view.fpas) ([state](src/pages/overview/state.fpas)). Browse components opens Buttons. Open command palette shows the keyboard commands.
The metric cards show fixed sample values. Name and Email also appear in Inputs and the profile dialog. The weekly summary sets the disabled checkbox on Selection.
Create workspace shows a confirmation. Invite is a sample button. Neither action contacts a service. The [CUI reference](tests/reference/overview.fpas) uses the FPAS heading and example addresses.

## Buttons

Select Buttons in the sidebar or start the gallery with `buttons`.
Compare the six variants, three sizes, and leading and trailing icons.
Activate Save changes to start the spinner. Activate Reset to stop it.
Try the joined formatting buttons. Use the copy control beside `npm i cui` to copy the command.
Hold the delete button for 1.2 seconds to show a notification.
Change the view and time range independently. Both selections survive navigation.

Open Options and select Delete. Cancel or confirm the simulated deletion. No files change.
The other menu entries and the visual samples have no application action, as in CUI.
Run `buttons-confirm 960` to inspect the open dialog.
Pass `buttons 1080` to capture all six sections in a 1480-point window.

![Buttons with the six CUI sections](docs/images/buttons.png)

[Buttons source](src/pages/buttons/view.fpas) · [Selectors and menus](src/pages/buttons/widgets/choices.fpas) · [Update](src/pages/buttons/update.fpas) · [State](src/pages/buttons/state.fpas)

## Inputs

Select Inputs or pass `inputs` to open the form. Pass `inputs 1080` for a 1480-point capture.
The grid uses two columns when each column has at least 260 points.
The Email field shows Verified when the sample contains `@` and Optional otherwise. This example does not verify addresses.
Open the Brand color picker to type a six-digit RGB value such as `#123456`. The opacity stays unchanged.
Edit either password field to update both fields and the strength meter.
The short password warning follows the CUI threshold of eight UTF-8 bytes. Use sample data.

Add a topic with comma or Enter. Complete the six boxes to see the code notification.
Select a country, filter the language list, choose a date, adjust Seats and open the color picker.
Switch pages and return to check the committed values.

![Text fields, tags, verification code and pickers](docs/images/inputs.png)

[Inputs source](src/pages/inputs/view.fpas) · [Update](src/pages/inputs/update.fpas) · [State](src/pages/inputs/state.fpas)

## Selection

Select Selection or run `selection`. Pass `selection 1080` to capture all six sections.
Toggle notifications and wireless settings. Select a save frequency and a storage location.
Drag the volume, brightness and price handles. Select several departments.
Click the current star again to clear the rating. The page retains your choices when you leave it.

![Selection with radio cards, sliders and ratings](docs/images/selection.png)

[Selection source](src/pages/selection/view.fpas) · [Update](src/pages/selection/update.fpas) · [State](src/pages/selection/state.fpas)

## Navigation page

Select Navigation or pass `navigation-page` to open the examples. Use `navigation-page 1080` for a 980-point capture.

Select Analytics and then Billing. Each strip keeps its own selection.
Click Projects to display its name in a toast. Use the arrows or page numbers to change pages.
The stepper starts at Workspace. Back stops at Account. Finish shows the All set notification and keeps Done selected.

![Tabs, ancestor links, pages and steps](docs/images/navigation-page.png)

[Page source](src/pages/navigation/view.fpas) · [Update](src/pages/navigation/update.fpas) · [State](src/pages/navigation/state.fpas)

## Overlays

Select Overlays or run `overlays 1080`. Use `profile 1080` or `notifications 1080` to start with a panel open.

![Overlay triggers and tooltip examples](docs/images/overlays.png)

- Drag the profile dialog by its header or resize it. Name and Email share the Inputs values.
  Edits take effect immediately. Cancel closes the dialog and keeps those edits. Save changes also shows a toast.
- Open the [notification sheet](docs/images/notifications.png).
  Comments, Mentions and Weekly digest share Email notifications, Wi-Fi and Bluetooth on Selection.
  Public profile also uses Wi-Fi. Escape and outside clicks dismiss the panel.
- Open Filters. Only active and Include archived share Email notifications and Marketing.
  Minimum score uses Brightness. Apply closes the popover.
- Right-click the muted card. Choose a command or press Escape.
  The sample does not change files or the clipboard.
- Trigger the four native toasts. Hover over the stack to pause it.
  Undo is a sample action label. Hover over the formatting tools to read the shortcut hints.

[Page source](src/pages/overlays/view.fpas) · [State](src/pages/overlays/state.fpas) · [Profile capture](docs/images/profile.png)

## Feedback

Select Feedback or run `feedback 1080`. Dismiss the storage warning and switch pages.
The warning stays hidden. Upload starts a simulated two-second job. The button stays disabled
until the job finishes. Success and failure alternate. No file leaves the computer.
New project shows a confirmation toast.

![Feedback page](docs/images/feedback.png)

[Page source](src/pages/feedback/view.fpas) · [Update](src/pages/feedback/update.fpas) · [State](src/pages/feedback/state.fpas)

## Data display

Select Data display or run `data`. Choose Name, Role or Status to sort the table.
Choose a person and sort again. The same person stays selected.
Click the same header through both directions to restore the original order.
The invoice rows align the amount and status with the invoice text baseline.
Open the folders under src and select a component. The list beside the tree shows three meetings.
Drag a task to change its position. The gallery confirms a move with Order saved.
Expand the questions independently. Scroll the invoice list to inspect 10,000 rows.

![Data display](docs/images/data.png)

[Page source](src/pages/display/view.fpas) · [Update](src/pages/display/update.fpas) · [State](src/pages/display/state.fpas)

## Charts

Select Charts or run `charts`. Move the pointer across the revenue line, visits, platform shares,
request bands and weekly runs. Inspect a storage segment or its legend entry.
Focus Storage and use Left or Right to inspect a part. Select Grayscale to compare densities.
Read the CPU and Memory gauges next to the stacked bars.

![Charts](docs/images/charts.png)

[Page source](src/pages/charts/view.fpas) · [Update](src/pages/charts/update.fpas) · [State](src/pages/charts/state.fpas)

## Actions

Select Actions or run `actions`. Choose Save or open its menu. Try the independent formatting
controls and the exclusive alignment group. Confirm Delete project twice or wait for it to reset.
Save changes shows progress for 1.4 seconds and the result for 1.6 seconds.
Toggle a reaction and inspect the count. Compare the theme controls and open the account menu.
Drag a task sideways to reveal commands. Open the speed dial and choose a creation command.
Export and the account items close their menus without changing application data.
System keeps the current palette until the host supplies a theme.

![Actions](docs/images/actions.png)

[Page source](src/pages/actions/view.fpas) · [Update](src/pages/actions/update.fpas) · [State](src/pages/actions/state.fpas)

## Smart inputs

Select Smart inputs or run `smart`. Click the title or owner to edit it. Press Enter to
save or Escape to cancel. Drag a number or enter it directly. Compare the USD and EUR
amounts. Edit the URL and weight between the fixed labels. Record a shortcut or clear it
with Backspace. Open the emoji picker, search or change category, choose a tone and
select an emoji. The release note can hold 159 UTF-8 bytes.

![Smart inputs](docs/images/smart.png)

[Page source](src/pages/smartinputs/view.fpas) · [Update](src/pages/smartinputs/update.fpas) · [State](src/pages/smartinputs/state.fpas)

## Pickers

Select Pickers or run `pickers`. Filter the languages and click a chip to remove it.
Choose a preset for the first range. The second range and the inline calendar share
the same dates. Try both time formats. Drag a date wheel or the clock hand.
Move the rulers and the two price handles. The listing count is static sample text.

![Pickers](docs/images/pickers.png)

[Page](src/pages/pickers/view.fpas) · [Update](src/pages/pickers/update.fpas) · [State](src/pages/pickers/state.fpas) ·

## Capture

Select Capture or run `capture`. Drop a PNG, JPEG or PDF on the main target.
The page shows the first accepted path. The two compact targets accept any file
or only images. Drop an image on the avatar to replace it. Draw on the pad and
select Clear to erase the strokes.

Clicks send a browse request. The gallery opens no file dialog and sends no files.
The size and resolution hints are sample text.

![Capture](docs/images/capture.png)

[Page](src/pages/capture/view.fpas) · [Update](src/pages/capture/update.fpas) · [State](src/pages/capture/state.fpas)

## Disclosure

Select Disclosure or run `disclosure`. Dismiss and restore the release banner.
Hover over @jonas. Select Delete branch and press Escape or confirm with Enter.
The example only changes the local label. Expand the text and either card.

Compare the two countdowns. Toggle a checklist circle or select the next action.
Archive 3 conversations shows an Undo toast with a timer. The gallery has no message store.
Reveal the landscape, sample key and ending. Select the picture or ending again to cover it.

![Disclosure](docs/images/disclosure.png)

[Page](src/pages/disclosure/view.fpas) · [Update](src/pages/disclosure/update.fpas) · [State](src/pages/disclosure/state.fpas) ·
[Landscape](src/shared/landscape.fpas) · [RGBA image generator](src/shared/pixels.fpas)

## Reader

Select Reader or run `reader`. Scroll the document and watch **On this page**.
Select **With CMake** to jump to a subsection of **Install**.
Press Tab and Enter to follow the next heading. Select **Introduction** to return to the start.

![Reader](docs/images/reader.png)

[Page](src/pages/reader/view.fpas) · [Update](src/pages/reader/update.fpas) · [State](src/pages/reader/state.fpas)

## Data grid

Select Data grid or run `grid`. The [sample data](src/shared/people.fpas) includes 2,000 generated records.
The grid uses a stable sort. Rows with equal keys keep their previous order.
Cycle through both directions to clear the sort. Edits stay with their records.

- Type in Search, open Team or add a filter. As in CUI, the bar retains its own values.
  It does not remove rows from the example.
- Click a sortable heading. Drag the boundary between columns to change their widths.
- Click a row. Use Shift for a range or Ctrl to toggle another row. Press Ctrl+A for all rows.
  Press Escape to clear the selection. Selection follows display positions when the order changes.
- Double-click a name or press Enter on the cursor row. Press Enter to save or Escape to cancel.
- Expand **ui** under **src** to inspect **button.c**.

![Data grid](docs/images/datagrid.png)

[Page](src/pages/datagrid/view.fpas) · [Update](src/pages/datagrid/update.fpas) · [State](src/pages/datagrid/state.fpas)

## Code

Select Code or run `code`. The C example highlights line 7. The Python and shell examples share a row.
Scroll sideways to read long lines. Click the copy button in a header to copy the complete source.
Click a JSON row to select its path and value. Click an object or array to close or open it.
The last example shows the error location in an invalid document.

![Code](docs/images/code.png)

[Page](src/pages/code/view.fpas) · [Update](src/pages/code/update.fpas) · [State](src/pages/code/state.fpas) · [Shared examples](src/pages/code/samples.fpas)

## Social and media

Select Social and media or run `social`. The chat shows two message groups, a receipt and a typing indicator.
Click a heart to add or remove a like. Reply reports a click. As in CUI, the example has no reply editor.
Hover over the avatars to see names. Select Add a sale to increase revenue by $1,287.
Hover over the ticker to pause it.

Use the arrows or dots to change slides. The carousel advances every six seconds while the pointer is outside.
Zoom and pan the landscape. Drag a crop corner or move the square.
Drag the comparison divider. Flick a city to the right to save it or to the left to skip it.
The next card replaces it. The example shows a toast and does not store a list of cities.

![Social and media](docs/images/social.png)

[Page](src/pages/social/view.fpas) · [Update](src/pages/social/update.fpas) · [State](src/pages/social/state.fpas) ·
[Examples](src/pages/social/samples.fpas) · [Landscape](src/pages/social/image.fpas) ·

## Planning

Select Planning or run `planning`. Drag a card to reorder it or move it to another column.
On a wide month grid, drag an event to a different day. A multi-day event keeps its duration.
The In progress count turns red above three cards. Click + to see the column name.
Click a card, event or task to see its details in a toast.

Move a meeting in 15-minute steps. Drag its lower edge to change its duration.
Move a task by whole days or drag either end of its bar. The Beta milestone has no resize handles.
Use the month arrows to change months. Select a day to inspect its events on a narrow screen.

![Planning](docs/images/planning.png)

[Page](src/pages/planning/view.fpas) · [Update](src/pages/planning/update.fpas) · [State](src/pages/planning/state.fpas) ·
[Examples](src/pages/planning/samples.fpas) · [Local dates](src/shared/dates.fpas)

## More charts

Select More charts or run `more-charts`. Point to a cell, bar, node or point to inspect its value.
Select **Shuffle** to change the page counts. Follow each label as the bars change rank.
Drag the price chart to pan. Use the wheel to zoom. Click the chart and use the arrow keys
to move the crosshair through 2,000 periods.

![More charts](docs/images/visualization.png)

[Page](src/pages/morecharts/view.fpas) · [Update](src/pages/morecharts/update.fpas) · [Examples](src/pages/morecharts/state.fpas) ·

## Motion

Select Motion or run `motion`. Select Replay to restart the typewriter and the word reveal.
Move the pointer over a spotlight card or the dock. Toggle the five settings.
Pause the track, drag its scrubber, seek on the separate waveform and select a tab.
The sample simulates playback. It does not play audio.

![Motion](docs/images/motion.png)

[Page](src/pages/motion/view.fpas) · [Update](src/pages/motion/update.fpas) · [State](src/pages/motion/state.fpas)

## AI

Select AI or run `ai`. Expand the explanation or search result. Hover over a citation to read its source.
Choose a suggestion or type a follow-up. Press Enter to send. Press Shift+Enter to start a new line.
Select Stop to end the simulation early. The example uses fixed data. It does not read files or contact a service.

![AI](docs/images/ai.png)

[Page](src/pages/ai/view.fpas) · [Update](src/pages/ai/update.fpas) · [State](src/pages/ai/state.fpas)

## Audio

Select Audio or run `audio`. Drag a knob or fader. Double-click to reset the value.
Select **Take the tour** to inspect the controls and simulated levels. The mixer produces no sound.

![Audio](docs/images/audio.png)

[Page](src/pages/audio/view.fpas) · [Update](src/pages/audio/update.fpas) · [State](src/pages/audio/state.fpas)

## Files

Select Files or run `files`. Browse a folder, choose a path, move sample rows, or type `help`. Dialogs do not write files; `ls` reads the current folder into the page update. In a browser, use F4 for files, Shift+F4 for a folder, or drop files on the canvas. Only entries from the last selection are shown without reading file contents; a new selection replaces the previous tree.
[Page](src/pages/files/view.fpas) · [Update](src/pages/files/update.fpas) · [State](src/pages/files/state.fpas) · [Directory access](src/pages/files/host.fpas)

## Developer tools

Select Developer tools or run `developer`. Inspect the UTC trace, requests, graphs, jobs and problems. Edit headers, a query and a schedule. Check conflicting shortcuts.
[Page](src/pages/developer/view.fpas) · [Update](src/pages/developer/update.fpas) · [State](src/pages/developer/state.fpas) · [Samples](src/pages/developer/samples.fpas)

## More developer tools

Select More developer tools or run `more-developer`. Inspect tests, stack frames, revisions and coverage. Try a pattern or edit a request. Explore endpoints, flags, uptime and log counts.
[Page](src/pages/moredeveloper/view.fpas) · [Update](src/pages/moredeveloper/update.fpas) · [Code samples](src/pages/moredeveloper/samples.fpas) · [Service data](src/pages/moredeveloper/state.fpas)

## Instruments

Run `instruments` or select Instruments. Click the chart to add a cup, drag a marker in 15-minute steps or double-click to remove it. The [page](src/pages/instruments/view.fpas) plots [97 samples](src/pages/instruments/state.fpas) from 06:00 to 06:00. It follows CUI’s “5+” label for counts outside 1–4, including zero. See Instrument for keys. [Update logic](src/pages/instruments/update.fpas)

## Creative controls

Run `creative` or select Creative controls. [Edit tags, sliders, colors and output options](src/pages/creative/view.fpas). The [model](src/pages/creative/state.fpas) retains locks and output settings. Generate and Download update captions. No files change. See Creative. [Update logic](src/pages/creative/update.fpas)

## Canvas and bars

Run `canvas`. [Edit the board](src/pages/canvas/view.fpas), change the text style or select files. The [model](src/pages/canvas/state.fpas) keeps the two cameras independent. See Canvas. [Update logic](src/pages/canvas/update.fpas)

## Voice

Run `voice` to [play a note, record, cancel, or send](src/pages/voice/view.fpas), mute or end the call, and seek. [Update logic](src/pages/voice/update.fpas). The [model](src/pages/voice/state.fpas) simulates speech at 20 Hz without an audio device and stops when leaving Voice; queued ticks are ignored on other pages. [Tests](tests/voice.fpas) cover playback, recording, and timing. See Voice and the [CUI reference](tests/reference/voicepage.fpas).

## App chrome

Select App chrome or run `desktop` for the [editor, docking, split view, title bar and window commands](docs/app-chrome.md).
The browser disables the native window, rendering thread and clipboard buttons. Use the browser shortcuts to copy and paste in text fields.

## Controls

Run the gallery with `controls` to edit the workspace and adjust the preferences. Drag the divider. Select Notes to inspect the text from the editor. Choose Review to open a dialog. Pass `dialog` to start with that dialog open. Both scenes default to 820 × 540 points. The minimum width is 600 points.
![Workspace controls](docs/images/controls.png)

[Controls source](src/pages/controls/view.fpas) · [State](src/pages/controls/state.fpas) · [Update](src/pages/controls/update.fpas)

Set `FPAS_GALLERY_CJK=1` to load a system CJK font for the gallery. For a PNG capture, set `CUI_SCREENSHOT` to the output path and `CUI_SCREENSHOT_FRAMES` to `90`. Set `CUI_RENDERER` to `software` and `CUI_SCALE` to `1`. The app closes after capture. The handbook uses `controls`, `dialog`, `navigation 960`, `navigation 759`, `drawer 759`, `palette` and `layout 720`.

## Layout scenes

Run `empty` for a blank window or `layout 720` for the responsive grid. The grid has up to three columns, a minimum column width of 200 points and a 16-point gap.
Run `layout-page` for the [Layout page](docs/layout.md). See the [layout and grid source](src/pages/layout/view.fpas).

## Tests

Run `fpas run tests/verify.fpasproj -- fast` without a display. Use `full` for [behavior](docs/behavior.md), [windows](docs/behavior.md#real-window) and pixel comparisons. See [verification](docs/verification.md) for stress runs, prerequisites and reports.
[Navigation tests](tests/navigationmodel.fpas) · [Page tests](tests/pageupdates.fpas) · [Test project](tests/gui-gallery-tests.fpasproj)

### Pixel test

The [capture helper](src/shared/screenshot.fpas) calls `Gui.SavePng` with the initial view. The [test bindings](docs/reference.md) use the installed SDK; follow the [display and FFmpeg instructions](docs/verification.md#select-a-run). For the workspace suite alone, run `fpas test --jobs 1 gui-gallery.workspace` (nested builds use `fpas` from `PATH` or `FPAS_APP_TEST_COMPILER`). The gallery and reference render the same frame count; the dark comparison uses the dark theme and violet accent.
Tests compare every RGBA pixel against direct CUI at scale one with the software renderer (frame one for empty window and grid; settled animations for navigation).

| Scene | Capture size in pixels |
| --- | --- |
| Empty window | 480 × 320 |
| Responsive grid | 480 × 320 and 720 × 320 |
| Overview | 759 and 1080 × 960, 760 × 1520 and six interactions at 1080 × 960. |
| Compact header and open drawer | 759 × 480 |
| Docked sidebar in light and dark themes | 760 × 480 |
| Buttons with docked and compact navigation | 1080 × 1480 and 759 × 1480 |
| Feedback | 1080 × 2280, 760 × 3100 and 759 × 2280 |
| Pickers | 1080 × 1660, 760 × 1660 and 759 × 1660, plus 16 input sequences at 1080 × 1660 |
| Capture | 1080 × 1120, 760 × 1120 and 759 × 1120, plus 13 input sequences at 1080 × 1120 |
| Social and media | 1080 × 2000, 760 × 2500 and 759 × 2000, plus 15 input sequences at 1080 × 2000 |
| Planning | 1080 × 2600, 760 × 2600 and 759 × 2600, plus 14 input sequences at 1080 × 2600 |
| More charts | 1080 × 3760, 760 × 3760 and 759 × 3760, plus 16 input sequences at 1080 × 3760 |
| Motion | 1080 × 1760, 760 × 1760 and 759 × 1760, plus 18 sequences at 1080 × 1760 |
| AI | 1080 × 1120, 760 × 1120 and 759 × 1120, plus 17 sequences at 1080 × 1120 |
| Developer tools | 1080 × 4020, 760 × 4320 and 759 × 4020, plus 13 input sequences at 1080 × 4020 |
| Voice | 759, 760 and 1080 × 1320, plus eleven playback, recording and session probes at 1080 × 1320. |
| Canvas and bars | 1080 × 2200, 759 × 2200 and 760 × 2600, plus 14 interactions at 1080 × 2200. |
| Creative controls | 1080 × 1440, 759 × 1440 and 760 × 1720, plus 12 interactions at 1080 × 1440. |
| Instruments | 1080 × 900, 760 × 900 and 759 × 900, plus add, drag and remove at 1080 × 900. |
| More developer tools | 1080 × 4400, 760 × 4400 and 759 × 4400, plus 11 input sequences at 1080 × 4400 |
| Files | 1080 × 1660, 760 × 1660 and 759 × 1660, plus 12 sequences at 1080 × 1660 |
| Audio | 1080 × 920, 760 × 920 and 759 × 920, plus 14 sequences at 1080 × 920 |
| Code | 1080 × 1500, 760 × 1500 and 759 × 1500, plus seven input sequences at 1080 × 1500 |
| Data grid | 1080 × 1240, 760 × 1240 and 759 × 1240, plus 16 input sequences at 1080 × 1240 |
| Reader | 1080 × 800, 760 × 800 and 759 × 800, plus five input sequences at 1080 × 800 |
| Disclosure | 1080 × 2320, 760 × 2320 and 759 × 2320, plus 15 input sequences at 1080 × 2320 |
| Smart inputs | 1080 × 1320, 760 × 1320 and 759 × 1320, plus 13 input sequences at 1080 × 1320 |
| Actions | 1080 × 1580, 760 × 1580 and 759 × 1580, plus 16 input sequences at 1080 × 1580 |
| Charts | 1080 × 2120, 760 × 2600 and 759 × 2120, plus nine input sequences at 1080 × 2120 |
| Data display | 1080 × 2040, 760 × 2400 and 759 × 2040 |
| Overlays | 1080 × 1160, 760 × 1160 and 759 × 1160 |
| Profile dialog and notification sheet | 1080 × 1160 each |
| Delete confirmation | 960 × 480 |
| Navigation page with docked and compact navigation | 1080 × 980, 760 × 980 and 759 × 980 |
| Selection with two columns, one column and compact navigation | 1080 × 1480, 760 × 1880 and 759 × 1480 |
| Inputs with two columns, one column and compact navigation | 1080 × 1480, 760 × 1480 and 759 × 1480 |

On a mismatch, compare `reference.png` and `actual.png` in the failed capture directory under `.temp-data/`. White pixels in `difference.pgm` mark changes.
[Pixel test source](tests/pixels.fpas) · [RGBA comparison](tests/pixelcomparison.fpas) · [Reference project](tests/reference.fpasproj)

### CUI reference

For scenes without a fixed clock, the reference program runs `cui_sw_*` and `Std.Ui.Window` directly without `cui_app_*` and submits native CUI widgets with FPAS branding and the Windows caption.
- **Navigation and forms:** [Buttons](tests/reference/buttons.fpas) (`page_buttons`, initial controls and confirmation), [scene table](tests/reference/scenes.fpas) (command map and 40-point caption offset), [Overlays](tests/reference/overlays.fpas), [Navigation](tests/reference/navigationpage.fpas), [Selection](tests/reference/selection.fpas), [Inputs](tests/reference/inputs.fpas) (matching CLR gallery example email), [Smart inputs](tests/reference/smartpage.fpas) (`page_inputs` in `gallery_more.c`: edits, drag, shortcut capture, emoji picker), [Actions](tests/reference/actionpage.fpas) (`page_actions` in `gallery_more.c`: 32 frames at 50 ms, syncing switcher and moon theme via the [gallery's shared theme](tests/navigationmodel.fpas)).
- **Pickers and capture:** [Pickers](tests/reference/pickerpage.fpas) and [driver](tests/reference/pickerinput.fpas) (`page_pickers` in `gallery_more.c`), [Capture](tests/reference/capturepage.fpas) and [driver](tests/reference/captureinput.fpas) (`page_capture` in `gallery_more.c`: drops, clicks, photo changes, strokes).
- **Disclosure, reading, and data:** [Disclosure](tests/reference/disclosurepage.fpas) and [driver](tests/reference/disclosureinput.fpas) (`page_disclosure`: hover, confirmation, cards, steps, toasts, veils), [Reader](tests/reference/readerpage.fpas) (`page_reader`: nested links, last heading, return to top, wheel, keyboard), [Data grid](tests/reference/gridpage.fpas) and [driver](tests/reference/gridinput.fpas) (`page_grid`: search, chips, sort, resize, scroll, selection, editing, disclosure), [Data display](tests/reference/datapage.fpas) (`page_data`; 2400 px height at width 760 uses the fixed frame driver), [Code](tests/reference/codepage.fpas) (`page_code`: horizontal scroll, copy hover, tree expansion, selection), [Feedback](tests/reference/feedback.fpas) and [fixed frame driver](tests/reference/fixed.fpas) (`page_feedback`, 125 ms per frame).
- **Charts and planning:** [Charts](tests/reference/chartpage.fpas) (`page_charts`, 32 frames at 50 ms, pointer, keyboard, Grayscale click at 1080), [More charts](tests/reference/vizpage.fpas) and [driver](tests/reference/vizinput.fpas) (`page_viz`: hover, Shuffle, crosshair, pan, zoom), [Planning](tests/reference/planningpage.fpas) and [driver](tests/reference/planninginput.fpas) (`page_planning`: card moves, times, edges, months; recaptures if the minute changes during the week-calendar pair).
- **Media, motion, and AI:** [Social and media](tests/reference/socialpage.fpas) and [driver](tests/reference/socialinput.fpas) (`page_social`: reactions, presence, sales, ticker, slides, zoom, crop, comparison, card flicks), [Motion](tests/reference/motionpage.fpas) and [driver](tests/reference/motioninput.fpas) (`page_motion`, 50 ms per frame), [AI](tests/reference/aipage.fpas) and [driver](tests/reference/aiinput.fpas) (`page_ai`: composer, votes, task progress, sources, disclosures), [Audio](tests/reference/audiopage.fpas) and [driver](tests/reference/audioinput.fpas) (`page_audio`: drags, keys, wheel, three tour steps).
- **Files, tools, and editors:** [Files](tests/reference/filepage.fpas) (`page_files`, shared local directory), [Developer tools](tests/reference/devpage.fpas) (`page_devtools`, masked authorization placeholder), [More developer tools](tests/reference/inspectpage.fpas) (`page_devtools2`), [Canvas](tests/reference/canvaspage.fpas) and [editors](tests/reference/canvaseditors.fpas) (bars, files, graph, board), [Creative controls](tests/reference/creativepage.fpas), [Instruments](tests/reference/instrumentpage.fpas) (caffeine samples, track edits).

The [navigation test](tests/navigationmodel.fpas) checks captions, order, and icons against the reference catalog.
[Reference program](tests/cui-reference.fpas) · [Reference navigation](tests/reference/navigation.fpas) · [Reference catalog](tests/navigationcatalog.fpas) · [CUI snapshot](https://github.com/tobiasbick/CUI/tree/f6e58e61ab16ee3f4a51ab1eb6266c65f8a78d25)
