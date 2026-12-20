# Behavior inventory

This inventory tracks source expectations. The [verification report](../../docs/verification.md) counts native executions separately.
Use the [test guide](../../docs/behavior.md) for executable tests and the [plan](../../docs/future/behavior-tests.md) for verification.
The [native checks and exceptions](phase-4.md) map the source groups to the page tests.
All 34 pages have a [window test](../../docs/verification.md#choose-a-window-renderer). The 29 pages without textures also run headless.

## Baseline

- CLR source: [functional-pascal at 3a9e43eb6](https://github.com/tobiasbick/functional-pascal/tree/3a9e43eb64a25cb654c884470c2264143f1611c7).
  All external links pin that revision. They are for review only.
- Native source before the driver change: `5e25c60fd5041ae5949f918036d4bb302384c204`.
  SDK compiler SHA-256: `e09e7a617e3b547fc1d7289db047bbae67f39419fc4a44958e9153d5eb9b6e3c`.
- CUI 1.5.0 at `bb7793b8035b343f7085a1272bfbd95d74b7acf9`.
  The LF source hashes are `34bf7c587ede2535515948bbd09fc0cfde995118c0c23862637d2f5be78a3bc6` for cui.c
  and `8b4265d77409690f36ae2f9e27a9019787d4dfcdc7ccec3db9285f20fb8f78c5` for cui.h.
- Linux x86-64. The SDK library with frame inspection has SHA-256 `28c0daf0a18422a1272491ddf341c3300910d054e43cd0ff5bfe39385b0b5544`.
  Headless cases use the layout engine. Software window cases run on X11 at scales 1 and 1.25.

## Counts and ownership

| Source | Count | Unit |
| --- | ---: | --- |
| [Entry order](entry.md) | 64 | Calls from PublishedGallery.Verify |
| [ActionWidgets onward](fixtures-1.md) | 257 | Fixture checks |
| [CuiCapabilities onward](fixtures-2.md) | 252 | Fixture checks |
| [Display onward](fixtures-3.md) | 282 | Fixture checks |
| [Media onward](fixtures-4.md) | 247 | Fixture checks |
| [Selection onward](fixtures-5.md) | 247 | Fixture checks |
| [Treemap onward](fixtures-6.md) | 90 | Fixture checks |
| [C# tests](widgets.md) | 264 | 259 widget and host methods, five packaging methods |
| [Adapter](adapter.md) | 163 | Guard references to 122 distinct issues |

The six fixture tables cover 67 files and 597 routines, including local helpers.
Follow **Native checks and limits** below a fixture heading for the matching page, procedure and exceptions.
The 1,375 checkpoints include explicit checks, exception paths, focus requirements and validation cases.
A journey can contain several checkpoints. Do not add calls, assertions, methods and guard sites to calculate a pass rate.
A theory counts once. Preserve all data rows when transferring it.

Each fixture heading links to its setup. The routine list gives the declaration lines.
The suffix of a checkpoint ID is its source line at the pinned revision. Keep IDs stable across edits.
The input column lists direct input cues in source order. Follow the linked routine for helper bodies, loops and frame counts.
`Step` presents a frame. `Send` and `Post` inject messages. A click helper can span several frames.
An exception message describes the failure to prevent. Validation cases can require rejection.
Use the [page catalog](../../src/shared/catalog.fpas) and [state and message declarations](../../src/app/state.fpas)
to read the model field → message mapping above each table.
Use [model tests](../navigationmodel.fpas), [page assertions](../pageupdates.fpas) and [pixel probes](../pixels.fpas) as starting evidence only.

## Fixture dispositions

All 1,375 source IDs have a disposition. These counts apply only to the six fixture tables.
The 64 calls, C# methods, adapter sites and independent journeys have their own status.

| Evidence or owner | All fixtures | What to do next |
| --- | ---: | --- |
| Linux | 419 | Repeat the linked check on Windows. Includes the rows marked “Linux evidence” and “Linux passed”. |
| Partial | 341 | Verify the remaining outcome named in the row. |
| Failure | 9 | Reproduce with the [diagnostic project](../../docs/behavior.md#run-strict-diagnostics). A regression can affect several source lines. |
| Driver | 0 | No checkpoint is blocked solely by missing input or observation. Partial results can still need additional evidence. |
| Host | 413 | Exercise the binding, renderer, validation or platform contract at its own layer. |
| Product | 110 | Revisit if the native example adopts this contract. |
| Harness | 83 | Helper or exception plumbing in the source suite. |
| Total | 1,375 | Each source line counts once. |

A Linux result records the named outcome on Linux only. A presentation guard establishes that the frame succeeded.
It says nothing about other controls in that frame. A pixel comparison alone leaves semantic assertions partial.
The [entry list](entry.md) tracks whole source calls. Leave them pending until both platforms pass.
The native input sequence can differ. The source column retains the original gesture for review.
For a C# method, follow the linked declaration for the setup, input order and result.
For a guard, reproduce the symptom on the indicated widget before adopting any workaround.
The two CLR-only publishing rows cover framework-dependent, apphost, self-contained, single-file and AOT delivery.
Keep only the portable requirement to build and run with an installed native SDK outside the source checkout.

## Independent journeys

| ID | Setup and frame sequence | Native evidence or next action | Status |
| --- | --- | --- | --- |
| capture.drop | Hover, drop mixed extensions on Files, then PDF and JPG on Images | [Browse](../support/media.fpas) checks Unicode paths, filtering, single dispatch and isolation. [Evidence](../verificationchecks.fpas) hides paths. Linux passed. Run on Windows. | pending |
| drawer.accents | Open at 740 × 820, inspect the footer, scroll and choose an accent | [Initial visibility](../diagnostics/drawer.fpas) fails. [Wheel access](../behavior/details.fpas) passes. | known failure |
| calendar.focus | Select day 17 by pointer and present again | [Calendar](../diagnostics/calendar.fpas) changes the date and closes the popup but loses focus. | known failure |
| alert.once | Dismiss a mapped alert and keep the view | [MappedAlertDismissesOnlyOnce](../diagnostics/alert.fpas) receives another dismissal from the hidden alert. | known failure |
| alert.reinsert | Dismiss the alert, omit it for a frame and restore its ID | [ReinsertedAlertAppears](../diagnostics/alert.fpas) cannot find the restored control. | known failure |
| country.focus | Click Japan, present, check selection, menu and focus | [Country](../diagnostics/country.fpas) loses focus after pointer selection. The keyboard case passes. | known failure |
| pickers.chip.remove | Select Pickers, locate langs, hover, press, release, present | [RemoveOneLanguage](../behavior/pickers.fpas) checks ActionsPickers.184 and the additional removal path. Linux passed. Run on Windows. | pending |
| pickers.search.rust | Open Languages, filter Rust and toggle twice | [FilterAndToggleRust](../behavior/menus.fpas) checks ActionsPickers.190–204 through the resulting selection on Linux. Run on Windows. | pending |
| pickers.search.escape | Close the search and wait for focus | [RestoreTriggerAfterEscape](../diagnostics/menus.fpas) fails ActionsPickers.210 on all four revisions. Retest after a focus change. | known failure |
| pickers.dismiss | Send Enter or Space after Escape or Enter while disabled | [Menu diagnostics](../diagnostics/menus.fpas) pass with 82279f7. Retest after an SDK update. | known failure |
| composer.model | Select the first model, dismiss and reopen with keyboard input | [Menu controls](../behavior/menus.fpas) pass on Linux. Run on Windows. | pending |
| composer.disabled | Disable the open menu and press Enter | [DisableComposer](../diagnostics/menus.fpas) passes with 82279f7. Retest after an SDK update. | known failure |
| disclosure.hover | Hold, release, cross, leave, dismiss and return | [Hover control](../behavior/disclosure.fpas) passes on Linux. Run on Windows. | pending |
| disclosure.idle | Hold past the delay with and without another timer | [Deadline tests](../diagnostics/disclosure.fpas) pass with 5ea60b9. Retest after an SDK update. | known failure |
| os.inputs | Open the palette, dismiss, navigate, edit and Tab at two widths | [In-process](../behavior/journey.fpas) and [controlled windows](../window.fpas) passed on Linux. Run on Windows. | pending |
| os.wait | Withhold input from a sleeping window, then repeat with real input | OS scheduling belongs to the platform host. Frame counts cannot identify a wake source. | outside gallery |
| desktop.initial | Start at 1000 × 760, present once, check renderer, destinations and brand | [Overview](../support/interaction.fpas) checks the brand, sidebar order, theme geometry and individual accent selection. | pending |
| drawer.focus | Start at 740 × 680, open drawer, present, select Overlays | [Drawer](../behavior/retained.fpas) checks outside clicks. [Browse](../support/journeys.fpas) checks focus presence and selection. No close-button focus ID. | pending |
| snapshot.reentry | Observe a completed frame and attempt reentry | The driver returns a completed snapshot without an observation callback. | outside gallery |
| os.browse.save | Wait for the first frame, click Browse, wait for Save, click Save | [Browse](../support/journeys.fpas) checked the saving state on Linux. Run on Windows. | pending |
| os.theme.resize | Select dark, wait for dark, resize to 520 × 900 | [Browse](../support/journeys.fpas) checked both values at 740 × 900 on Linux. The native minimum width is 720. | pending |
| os.drawer.sheet | Open drawer, select Overlays, wait for dismissal, open sheet | [Browse](../support/journeys.fpas) verified Escape and dismissal on Linux. Check focus separately. The native sheet exposes no close-button ID. | pending |
| os.close | Close the observed window and wait for exit | The [window test](../window.fpas) releases each window. OS close requests belong to the platform host. | outside gallery |

The [OS sequence](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fpas.Ui.Gui.Cui.Tests/Packaging/GuiPublishingTests.X11.cs)
uses [X11 events](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fpas.Ui.Gui.Cui.Tests/Packaging/X11Input.cs).
The [native test](../../docs/behavior.md#real-window) injects input directly in CUI. It does not establish OS event delivery.
The native window has a 720-point minimum width. Use 740 points for the compact layout.
The [11 crop definitions](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fpas.Ui.Gui.Cui.Tests/Packaging/GalleryReferenceTests.cs)
are pending visual checks for Actions, Selection, Pickers, Disclosure, Audio, Inputs, Canvas, Board and Creative.
Keep the crop dimensions and thresholds separate from semantic expectations.
