# Gallery behavior tests

Keep the [workspace](../../gui-gallery.workspace) independent. Run each test with the installed SDK.
The shipped [entry point](../../src/main.fpas) has no test mode.
Keep the [pixel tests](../../tests/pixels.fpas) as a separate check. Two images can share the same bug.

## Phase 0 — Source inventory complete

The [inventory](../../tests/inventory/README.md) records the source revision, target pages, observations and dispositions.
Keep the original denominators when a platform skips a test.
Mark a scenario covered only after Windows and Linux pass. Link the native test and record partial results separately.
For a blocked case, record the missing capability and the condition for another run.

## Phase 1 — Headless selection complete

The [behavior test](../behavior.md) drives the exported view and update through the SDK.
It checks the exact dispatch batch and the model before and after the next presentation.
Use direct messages only for setup. A direct message cannot prove pointer routing.
Keep application scenarios in the test project. Do not copy native widget code or private CUI layouts.
Run the [window test](../behavior.md#real-window) separately from this suite.

## Phase 2 — Regression tests implemented

The [headless suite](../behavior.md) checks messages, model changes and later presentations.
The [strict diagnostics](../behavior.md#run-strict-diagnostics) run separately from the required workspace tests.
On `ecebbd1`, Windows and Linux x86-64 each passed all 118 fast tests and 6 of 14 strict diagnostics.
All four dismissal and disabled input cases and both hover timer cases passed.
The other eight checks still fail for alerts, calendar focus, country focus, the compact drawer, Languages focus, number input and the theme switch.

The original Linux x86-64 comparison below counts passes. Each comparison uses the same FPAS test binary.
The loader trace and shared library hashes identify the isolated CUI build.

| Case | Baseline bb7793b | d9560dd | 82279f7 | 5ea60b9 |
| --- | ---: | ---: | ---: | ---: |
| Required controls | 6/6 | 6/6 | 6/6 | 6/6 |
| Escape restores Languages focus | 0/1 | 0/1 | 0/1 | 0/1 |
| Fading and disabled controls | 0/4 | 0/4 | 4/4 | 0/4 |
| Held link and independent timer | 0/2 | 0/2 | 0/2 | 2/2 |

- [CUI-042](https://github.com/tobiasbick/CUI/commit/d9560dd187fa66bbaf11c1b6be55905e2e59ea55).
  The labels have no spaces. The application tests the original Rust index and keeps the popup interactive.
  The isolated widget comparison covers space input and cancellation of deferred focus.
  Restoring focus after Escape is a separate known failure on all four builds. Retest after a popup focus change.
- [CUI-043](https://github.com/tobiasbick/CUI/commit/82279f7d72f138d5d78a754feb9ee3c712d52deb).
  The baseline accepted Enter and Space during dismissal and Enter on disabled Languages and composer menus.
  The focused composer trigger legitimately reopens. A later choice succeeds on every revision.
- [CUI-051](https://github.com/tobiasbick/CUI/commit/5ea60b98540299b82b3d1d7993d1d52135d444db).
  The baseline requested an immediate wakeup during the hold. The isolated fix preserves idle and the independent timer.

Retest after each SDK update. Move each strict case into required verification when the shipped dependency passes it.
Keep the application independent of sibling repositories and other verification suites.

## Phase 3 — Shared journeys implemented

The [headless cases](../../tests/behavior/journey.fpas) and [window program](../../tests/window.fpas) use the
[same steps](../../tests/support/journeys.fpas). The [application host](../../src/app/host.fpas) supplies settings and dispatch.
The driver injects input directly into CUI. Each step returns a layout snapshot and ordered messages.
Resize and settling waits stop after 60 frames. Keep the [window test](../behavior.md#real-window) outside the regular workspace.

| Linux x86-64, software window, X11, scales 1 and 1.25 | Result |
| --- | --- |
| 1240 × 820, sidebar | Palette, editing, Tab, resize and focus changes passed |
| 740 × 820, drawer | The same checks passed, including the switch to a sidebar at 772 points |
| 1080 × 900, Browse | Save, dark theme, compact resize, Reset, drawer navigation and sheet dismissal passed |

All eight headless tests and the three window journeys passed on Linux with a separate SDK copy and a clean gallery build.
Repeat them on Windows before counting cross-platform coverage.
Use the normal desktop. The [inventory](../../tests/inventory/README.md) separates direct input from OS event delivery.
Keep OS integration checks outside the application. No SDK build or test depends on this workspace.

## Phase 4 — Page journeys implemented, cross-platform review open

The [page tests](../behavior.md#page-journeys) run inside the gallery workspace with a separate SDK.
No SDK build, compiler test or handbook depends on the application.
The [entry list](../../tests/inventory/entry.md) and 67 fixture headings link all 64 calls and their source groups to the [source map](../../tests/inventory/phase-4.md).
The map records native assertions, product differences and the observations that still need host or driver support.

| Linux x86-64 | Verified |
| --- | --- |
| Isolated gallery workspace | 118/118 fast tests including five verifier tests. See the [execution matrix](#execution-matrix) for pixel comparisons. |
| Headless behavior | 79/79 cases, including 29 complete page scenes |
| X11 software windows at scale 1 | 34/34 pages and 3/3 shared journeys |
| X11 software windows at scale 1.25 | 34/34 pages and 3/3 shared journeys |
| Selected pages | Grid and Canvas ran together with `fpas run tests/window.fpasproj -- 15 28` |

Five pages load textures and require the software window. The headless count excludes them.
The [interaction tests](../../tests/support/interaction.fpas) cover canceled and held presses, modal ownership and a save across navigation.
[Editing](../../tests/support/editing.fpas) checks Unicode, date endpoints, grid edits, scrolling and drag release.
[Media](../../tests/support/media.fpas) and [Display](../../tests/support/display.fpas) exercise controlled completions and late ticks.
[Chrome](../../tests/support/chrome.fpas) checks reply cancellation, invalid input and recovery without changing the system clipboard.

[Inspection](../../tests/support/inspection.fpas) covers interactive parts, focus, selection, popup anchors and menu contents.
[Surface cases](../../tests/behavior/surfaces.fpas) check tooltip timing, toast stacks, swipe and Undo.
[Details](../../tests/behavior/details.fpas) check narrow drawer scrolling, input focus, breadcrumbs, dates and visible content.
Capture injects file hover and drops through the public SDK. The evidence log records counts without paths.
The installed SDK must include its matching CUI build. No source tree or test fixture from the compiler is needed.

The gallery ignores voice ticks on other pages and retires a pending desktop command on departure.
The Actions comparison binds the CUI switcher to the same theme as the toggle. See the [reference contract](../../README.md#cui-reference).

### Checkpoint review

The [six tables](../../tests/inventory/README.md#fixture-dispositions) assign all 1,375 source lines.
Linux checks cover 419 outcomes. Another 341 have partial evidence and nine fail.
Host contracts account for 413 rows, product differences for 110 and test helpers for 83.
Of the 58 checks that needed driver support, 50 pass on Linux and three reproduce failures.
The other five cover CLR meter limits, literal meter and ring captions and the legacy voice orb.
[Color surfaces](../../tests/behavior/targets.fpas) also complete one previously partial check.
A page pass gives evidence only for the actions and outcomes asserted in that journey.

- Repeat the [headless](../behavior.md#page-journeys) and software window suites on Windows.
- Recheck the [fourteen strict diagnostics](../behavior.md#run-strict-diagnostics) separately.
  The date and country fields lose focus after pointer selection. The compact drawer needs scrolling to reach the accents.
  A dismissed alert can repeat its message and stay hidden after removal and reinsertion.
- Keep partial checks open where only one input path passes or the result still needs pixel or platform evidence.
- Leave SDK validation, platform scheduling and renderer lifetimes with their owners.
  Keep the gallery runnable with an installed SDK alone.

### Source groups

The table groups calls from `PublishedGallery.Verify`. Names omit the common `Contract` suffix.
Use the last column to find related partial results and driver or host dependencies.

| Wave | CLR source groups | Native behavior to verify |
| --- | --- | --- |
| 1 | Model, Model.VerifyDisplay, VerifyDesktop, VerifyDrawer, Navigation | Page selection, theme, drawer breakpoint, focus after navigation and retained state |
| 1 | Buttons, Actions, ActionWidgets, Segmented, ToggleGroup, Selection | Exactly one activation, disabled rejection, held commands, cancellation and keyboard selection |
| 1 | ActionsPickers, PickerFields, Dropdown | Filtered indices, chips, focus return, keyboard reopening and disabled options |
| 1 | Disclosure, DisclosureFeedback, Tooltip, Popover, Context | Delay, overlap, Escape, click outside, pointer crossing and focus ownership |
| 1 | Dialog, ModalComposition, ModalPreflight, Tour, Toast | Topmost input, nested dismissal, restoration, queued messages and timeouts |
| 2 | TextField, TextArea, CredentialFields, EditorCommands, MoneyDecimal | Selection, editing, UTF-8 text, clipboard isolation, decimal round trips and validation |
| 2 | DateRange, DateCalendar, TimePickers, ColorEmoji, RulerHistogram | Month boundaries, range endpoints, drag release, scrolling, recent values and reopening |
| 2 | GridRename, Table, TableGroup, TreeTableMenu, Completion | Edit commit and cancellation, filtered rows, item identity, context target and completion |
| 2 | PlanningInteractions, CanvasBars, Treemap | Drag thresholds, pointer capture, final position, clipped hits, links and reset |
| 3 | Feedback, Skeleton, TypewriterObservation, Audio | Timers, reduced motion, paused updates, pending work and leaving a page |
| 3 | VoiceAi, Media, Capture, DrawingResources | Model selection, file drops, cancellation, stale replies and resource release |
| 3 | Reader, Display, DeveloperTools, SourceTools, EditingTools | Link targets, selection, nested controls, scroll position and shortcuts |
| 3 | Layout, NativeBox, ScrollOptions | Bounds, clipping, narrow layouts, nested scrolling, hidden and removed controls |
| 4 | DesktopCommands, DesktopChrome, TitleBar, VerifySnapshotReentry | Resize, close, window state, safe observation and reentry rejection |
| 4 | ValidationBoundary, CuiCapabilities | Invalid values, unsupported operations, error reporting and cleanup |

Use controlled replies for asynchronous work. Hold a completion, interact with another control, then release the completion.
Repeat after navigating away. Check that stale results cannot change the new page.
Avoid external services, personal files and real credentials. Use temporary files and synthetic data.

For each applicable group, vary input order and ownership. Cover a press and release in one frame and across frames.
Test hiding, disabling or removing the focused control between events. Include a second instance with the same label.
For scrolling, check the hit target after movement. For drags, check the final movement on release.
For deferred work, check the next frame and the settled state. Keep negative assertions about unexpected messages.

**Exit condition.** Every interactive page has a window journey. Each applicable CLR assertion maps to a passing native check or a documented exception.
The [lower-level review](../../tests/inventory/phase-4.md#lower-level-sources) separates binding and OS checks from page behavior.

## Phase 5 — Verification implemented, platform review open

Use the [verification commands](../verification.md) from the gallery directory with the installed SDK.
The [entry point](../../tests/verify.fpas) belongs to this project only. It never builds the SDK.
The [runner](../../tests/verification/runner.fpas) checks CUI, display scale and FFmpeg.
It builds the window and capture programs once and serializes access to the display.

### Execution matrix

| Run | When | Linux x86-64 result |
| --- | --- | --- |
| `fast` | Each affected change | 118/118 model, widget and report tests without a window |
| `full` | Gallery changes and releases | 227 required executions across suites. Workspace check, 118 fast tests, 37 window cases at each scale and 35 pixel tests |
| `stress` | Scheduled runs and timing changes | 189/189. Six headless controls and three window journeys ran 20 times, then once in reverse |
| `diagnostics` | Candidate CUI changes | 0/14 on the pinned library. See the [checkpoint review](#checkpoint-review) |

On Linux the runner counts two blocked capabilities, fifteen skips (Wayland and fourteen strict probes) and two CLR-only contracts.
Keep these separate from the required runs.

Run `full` and `stress` on Windows before claiming cross-platform coverage.
Keep X11 separate from Wayland. On Linux, use the [Xvfb settings](../verification.md#select-a-run).
With the default server reset, window creation failed intermittently between cases.
The same isolated gallery binary passed all 37 cases at each scale with `-noreset`.
Without a display, the window probe reported a block and returned status 2.
The [Layout comparison](../layout.md) fixes the skeleton animation at 18 ms and uses the original PNG.
Keep the first failed report even when the next run passes.

The SDK forces software rendering in `RunWindow`. Repeat the same journeys with OpenGL when the SDK
allows a renderer choice and the host supports it. Only software rendering has a pixel baseline.
Real OS input remains blocked. Injected focus events test the application response.
The two CLR publishing contracts have no native equivalent.

### Failure report

Each run has a distinct directory under the gallery's ignored `.temp-data/`.
Use the [report and trace guide](../verification.md#investigate-a-failure) for reproduction and cleanup.
The [report](../../tests/verification/report.fpas) separates passes, failures, blocks, skips and CLR-only entries.
Use [source contracts](../../tests/inventory/README.md) to review coverage separately from execution counts.

### Assign a failure to its owner

1. Reproduce the smallest failing sequence with a known initial state. Check the target and timing first.
2. Compare the model transition, native view and direct CUI result against the same independent expectation.
3. If the gallery alone fails, inspect page state, message mapping, subscriptions and update logic.
4. If the native view fails while direct CUI passes, inspect IDs, frame order, ABI, retained buffers and event translation.
5. If direct CUI fails, repeat against the pinned source and current upstream in separate builds.
   Check the [adapter inventory](../../tests/inventory/adapter.md) before assigning an existing ID.
6. If only the window fails, compare its viewport, focus and frame sequence with the headless case.
   Preserve an unresolved result when the evidence cannot identify the owner.

Keep the failing regression independent from the fix. Record the first affected and first verified fixed revision when known.
Treat a workaround in the CLR adapter as evidence to investigate. Do not import it automatically.
Handle upstream reports, dependency updates and fixes as separate work.

## Delivery order and completion

| Change | Deliverable | Review evidence |
| --- | --- | --- |
| 1 | Source inventory and baseline | Every fixture has an owner, target layer and disposition |
| 2 | Deterministic driver and one selection journey | A deliberate wrong expectation fails with a useful trace |
| 3 | Three pilot regressions | Paired before and after results for each isolated revision |
| 4 | Controlled software windows | Shared desktop, drawer and Browse checks with bounded waits |
| 5 onward | One related group per change, in wave order | Source-to-test links, negative cases and Windows and Linux results |
| Final | [Verification and reports](../verification.md) implemented | Windows review, host observations, partial checks and regressions remain open |

The migration is complete when every applicable source behavior has a native assertion and the required platform runs pass.
List approved platform or product differences with reasons. Keep unresolved failures and missing observations visible as open work.
Update the gallery test guide when the corresponding implementation lands.
