# GUI behavior tests

Keep the [driver](../pascal/std/ui/gui/testing.md) independent of any application.
Use synthetic views in [native tests](../../tests/native/gui/driverchecks.fpas).
The SDK build and verification must work with only the compiler, library, documentation and test sources.

## Phase 0 — Public API review complete

Use the [pinned CUI snapshot](../../third-party/cui/UPSTREAM.md).
The public API accepts input before a frame. It returns bounds after layout, the focused ID, redraw demand and the next wakeup.
Retained rectangles cannot establish presence. Collect submissions in the renderer only when the test requests them.
Do not infer private child IDs from labels or hashes.

## Phase 1 — Headless driver complete

`Std.Test.Gui` owns the context for a bounded exercise. It copies observations before returning to the caller.
The tests exercise scoped buttons, text editing, resize, stale targets, duplicate IDs, wrong messages and wait deadlines.
Run `fpas test --filter DrawsAndEditsWithCui tests/native/native-tests.fpasproj` with the published SDK.
The headless test passed on Windows x86-64 with the SDK inspection adapter.

## Phase 2 — Isolated regression tests implemented

The [diagnostic suite](../pascal/std/ui/gui/testing.md#isolated-regressions) passed 13 of 14 cases on `480abe6` on Windows and Linux x86-64.
All four controls and all nine search, dismissal and timer checks passed. Only CUI-185 failed.

The original comparison used one FPAS test binary per platform across four libraries.
Each isolated fix has `bb7793b` as its direct parent.
Windows and Linux x86-64 produced the same results for all 14 cases per library.
Each cell shows passing cases out of the total on one platform.

| Case | Baseline bb7793b | d9560dd | 82279f7 | 5ea60b9 |
| --- | ---: | ---: | ---: | ---: |
| Positive controls | 4/4 | 4/4 | 4/4 | 4/4 |
| [CUI-042](cui-upstream-bugs.md#cui-042) search and deferred focus | 0/2 | 2/2 | 0/2 | 0/2 |
| [CUI-043](cui-upstream-bugs.md#cui-043) dismissal and disabled input | 0/5 | 0/5 | 5/5 | 0/5 |
| [CUI-051](cui-upstream-bugs.md#cui-051) idle and independent deadline | 0/2 | 0/2 | 0/2 | 2/2 |
| [CUI-185](cui-upstream-bugs.md#cui-185) Escape restores focus to the multi-select trigger | 0/1 | 0/1 | 0/1 | 0/1 |

- Space sent with text toggled a row. A deferred transfer took focus after the test cleared it.
  The search fix preserves the space and Enter selects Beta Test.
- Fading or disabled menus sent one unexpected change. The dismissal fix prevents it and permits a fresh choice on reopening.
- The held link requested immediate work after 40 frames. The timer fix permits idle and preserves the earlier application deadline.
- Escape does not restore trigger focus after search. Retest that separate diagnostic when popup focus handling changes.

Keep strict failures out of required verification until a dependency update passes them.
Test each fix separately to identify its effect.

### Linux library SHA-256

The regenerated pin matched both source hashes and the installed shared library byte for byte.
The loader trace confirmed the selected library for each run.

| Revision | Shared library |
| --- | --- |
| bb7793b | `b278c0893bfe17d57a596f189b12dd0a9ff49c07c162099e8476221888960b18` |
| d9560dd | `20eb319d1fa91f1aeb22bfa3233d0856a92528441362b4aaf91275ada41a083d` |
| 82279f7 | `4b793be8dd77722cc91a4c723d56ca19925659b7cc0deaa1f40cd3846dabbbf9` |
| 5ea60b9 | `9a1dc435492c111dfd76b06da9a794ce9b3a180dded9e994891537c01115b766` |

### Windows library SHA-256

The regenerated pin matched both source hashes. Its DLL differed from the SDK DLL only in the PE header and debug directory timestamps.
Each MSVC Release build included the SDK inspection adapter.
The loaded module path confirmed the selected `cui.dll` in all 56 isolated test processes.

| Revision | Windows x86-64 DLL |
| --- | --- |
| bb7793b (SDK) | `856442c714490a4e5b23b8c84d8d9ff98bccc288187bd457354abe5ec47181d1` |
| bb7793b (regenerated) | `e91cc848821e74dd245426a2d6aa2b8ee2082595fd7c9b80eabeb37d8e1fd1b0` |
| d9560dd | `aee256bd5b572d8a6722efa21023d999d8d8574e599591e2ac89edec4000733e` |
| 82279f7 | `9a9ce4d048a577c259e86867cad949805019befdb60158bfffdd6e10ceace566` |
| 5ea60b9 | `6d2921e0d8d1731c1f47b5d5b9b2de42509fe2ee2017cdaafb088f8159a780e5` |

## Phase 3 — Controlled frames and OS tests implemented

Run the same exercise through [Run and RunWindow](../pascal/std/ui/gui/testing.md#step-through-a-window).
Both queue input before CUI resolves keyboard focus. Each step returns a copy of the completed layout.
The display-free driver uses simulated time. The software window uses the current desktop and its native clock.

Keep [OS tests](../pascal/std/ui/gui/testing.md#os-window-tests) separate.
The [SDK test](../../tests/native/gui/window.fpas) checks failure reporting, a direct click and a second window with OS input.
It checks resize, close cancellation, shutdown, and focus changes before the click and after resize.
The controller waits for a matching state with a deadline. An extra frame does not prove that the observation pipe woke the window.

The previous SDK test passed with software rendering on both platforms.

| Platform | Desktop | Scales |
| --- | --- | --- |
| Linux x86-64 | X11 | 1, 1.25 |
| Windows x86-64 | Win32, unlocked interactive desktop | 1, 1.25, 1.5 |

At each Windows scale, the test reported `PASS window failure diagnostics` and `PASS subscriptions`.
`RunWindow` returned exactly one click on frame 4.
On Win32, each OS scenario runs on a [private desktop](../pascal/std/ui/gui/testing.md#windows).
The child loses and restores keyboard focus on its window thread before the click on `form/go`.
Its reported width changes from 480 to 512 logical points.
The window loses and restores focus again, cancels the first close request and exits on the second.
If the controller reports `Lost keyboard focus in the test window`, verify that the window retains focus.
If Windows denies desktop access, the test reports a blocked run.

## Frame inspection implemented

The [test driver](../pascal/std/ui/gui/testing.md#inspect-a-frame) reads clipped layout, named scroll offsets,
interactive parts, focus, ordinary editor values and floating surfaces. It accepts file hover and drop input.
Passive widgets and reader anchors have geometry. Parts expose icons and color picker roles.
Use `StepWithShortcuts` for primary keys and `Geometry` for comparisons within a session.
The [synthetic tests](../../tests/native/gui/driverchecks.fpas) cover both successful and rejected requests, credential exclusion,
popup dismissal, tooltip delay, toast expiry, passive controls, progress fractions, shortcut validation,
scroll clipping and filtered Unicode paths.
Use the [SDK adapter](../../src/bootstrap/gui/inspection.c) with the pinned CUI source.
Recheck the node, tooltip and toast contracts on each CUI update. Build isolated candidates with the adapter too.

## Remaining checks

Custom paint, occlusion, animation opacity and menu highlight state still need separate evidence.
