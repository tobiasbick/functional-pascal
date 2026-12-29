# Browser widgets

The [browser host](web.md#use-browser-services) renders the same CUI controls as the desktop.
The [control adapter](../../../../src/web/widgets/controls.mjs) builds an [accessibility tree](../../../../src/web/widgets/accessibility.mjs) from the current frame.
It exposes the active layer and the keyboard target. Closing a modal restores the underlying controls.
The [adapter for compound controls](../../../../src/web/widgets/parts.mjs) reads [CUI nodes](../../../../src/web/widgets/semantics.h) for selected calls.
It copies captions and identifiers before the frame ends. It does not retain pointers to CUI nodes.

The [choice controls](../../../../src/web/widgets/choices.mjs) expose selected options and adjustable values.
The focused input also describes the formatted value of a control, including units such as `dB`.
The [status controls](../../../../src/web/widgets/announcements.mjs) expose progress and alerts. The [command palette](../../../../src/web/widgets/palette.mjs) lists matching commands.
Each session keeps one alert region. It lists the messages from the active layer in reading order, with one message per line.
The adapter clears the previous text and publishes the latest messages in the next animation frame. A change of focus can then finish before the announcement.
The [collection controls](../../../../src/web/widgets/collections.mjs) expose row counts, selection, sort direction and expansion.

## Edit grid cells

Give each [editor](../../std/ui/gui/widgets/gridedit.md) a stable key that includes the record identity.
Keep the key with the record when you sort or filter a [data grid](../../std/ui/gui/grid.md).
The [grid adapter](../../../../src/web/widgets/grid.mjs) uses the column heading and one-based display row for the accessible name.
For example, activate `Edit Name, row 1` to open `Name, row 1`.
The button describes the committed value. Each visible, closed cell includes it in the name, for example `Edit Name, row 1, Ada`.
The focused input also identifies the active cell. When editing starts, the input drops the committed value.
The adapter does not publish the editor buffer as a label or description.

| Input | Result |
| --- | --- |
| Up, Down, Home, End | Move the CUI row cursor. |
| Left, Right | Move the active cell in a grid with editors or tree cells. Skip hidden columns. |
| Enter | Open the current editor or toggle a branch. A read-only cell leaves other editors closed. |
| F2 or double-click | Open an editable cell. |
| Enter in an editor | Submit the value to the model. |
| Escape | Cancel the edit. |
| Tab or Shift+Tab | Commit and open the next or previous submitted editor. At an edge, use CUI focus traversal. |

The [keyboard adapter](../../../../src/web/widgets/grid-navigation.mjs) identifies the active cell through `aria-activedescendant`.
The [CUI adapter](../../../../src/web/widgets/grid.h) scrolls the cursor into view below the header.
Virtual grids report the full row count including the header. Only submitted rows have nodes.
If the cell leaves the submitted rows, becomes hidden or changes identity, the adapter discards its draft.
The adapter rechecks the key, capacity and committed value before opening a cell.
A detached control cannot start an edit in a recycled row.
If the editor changes before the clipboard replies, the host ignores that reply.
The input test also commits composed text before Tab moves to the next cell.

## Operate specialized controls

Use the keyboard target for native CUI actions. Activate a named child to address one part of a compound control.
Use the arrow keys to adjust sliders. For a painted slider, Home and End select the limits.
Some controls expose a bounded page of items. Use their page buttons to inspect other entries.
The host checks the active layer and disabled state before applying an action.
A chart with a hit callback can expose data points as actions. A read-only chart exposes labels and values.

| Controls | Browser implementation |
| --- | --- |
| Forms and private inputs | [fields](../../../../src/web/widgets/fields.mjs), [emoji](../../../../src/web/widgets/emoji.mjs), [emoji grid](../../../../src/web/widgets/emoji.h) |
| Calendars and clocks | [calendar](../../../../src/web/widgets/calendar.mjs), [dates](../../../../src/web/widgets/dates.mjs) |
| Menus, hold, swipe, reorder and signatures | [actions](../../../../src/web/widgets/actions.mjs), [gestures](../../../../src/web/widgets/gestures.mjs), [CUI actions](../../../../src/web/widgets/actions.h), [keyboard pen](../../../../src/web/widgets/signature.h) |
| Source, JSON, popovers, status and help | [documents](../../../../src/web/widgets/documents.mjs), [disclosure](../../../../src/web/widgets/disclosure.mjs), [feedback](../../../../src/web/widgets/feedback.mjs), [CUI state](../../../../src/web/widgets/details.h) |
| Audio, creative controls, AI and motion | [studio](../../../../src/web/widgets/studio.mjs), [conversation](../../../../src/web/widgets/conversation.mjs), [media](../../../../src/web/widgets/media.mjs), [motion](../../../../src/web/widgets/motion.mjs) |
| Plots and instruments | [charts](../../../../src/web/widgets/charts.mjs) |
| Requests, queries and diagnostics | [developer](../../../../src/web/widgets/developer.mjs), [diagnostics](../../../../src/web/widgets/diagnostics.mjs) |
| Desktop tools and property editors | [desktop](../../../../src/web/widgets/desktop.mjs), [properties](../../../../src/web/widgets/properties.mjs), [keyframes](../../../../src/web/widgets/keyframes.mjs), [CUI editors](../../../../src/web/widgets/desktop.h) |
| Calendars, tasks and cards | [planning](../../../../src/web/widgets/planning.mjs), [CUI planning actions](../../../../src/web/widgets/planning.h) |
| Social controls and images | [social](../../../../src/web/widgets/social.mjs), [slides](../../../../src/web/widgets/slides.mjs), [pictures](../../../../src/web/widgets/pictures.mjs) |
| Drawing and formatting | [drawing](../../../../src/web/widgets/drawing.mjs), [formatting](../../../../src/web/widgets/formatting.mjs), [boards](../../../../src/web/widgets/boards.mjs), [CUI board actions](../../../../src/web/widgets/board.h) |

Use the [signature pad](../../std/ui/gui/widgets/signaturepad.md) with a pointer or a keyboard.
The accessibility tree reports the stroke count and keyboard cursor. It does not expose the path of a stroke.
Voice controls send events. They do not record sound.
Browser controls cannot move or minimize an ordinary browser tab.

## Select files

[File controls](../../std/ui/gui/files.md) show the most recent drop or picker selection.
Set `browse: true` to expose `Choose local files` and, on supported browsers, `Choose local folder`.
With focus on the list, use F4 for files or Shift+F4 for a folder.
The [file and terminal adapter](../../../../src/web/widgets/storage.mjs) uses a [file list](../../../../src/web/widgets/storage.h) local to the session.
The roots `.` and `/` show the same entries. Select a folder to see its direct children. Use Backspace to return to the parent.
Each file has a name, size and modification time. Replacing the selection clears the old navigation history.
The save dialog returns a name. To read bytes or export data, enable [browser file access](../../std/ui/gui/browser-files.md).
The terminal accepts input and shows application output. It does not start a system shell.

## Verify the controls

Build each FPAS program below for the native target. Run it with the matching CUI library.
Build the same file for `web-wasm32` with its base name and the extension `.wasm`.
Copy the [case runner](../../../../tests/native/wasm/cases/index.mjs) and its modules into `cases/` beside the [browser runner](web.md#test-the-browser-host).
In Chromium, the [accessibility checks](../../../../tests/native/wasm/cases/assistive.mjs) also read the browser accessibility tree.
They check the active editor, the committed cell value, two protected fields and two audio controls.
The tree must exclude uncommitted cell text, verification codes and passwords.
The [screen reader tests](web-assistive.md) also check keyboard echo in protected fields and the result of each file operation.
The browser checks verify that a replaced alert and an alert from a closed session do not publish stale text.
Each case opens a fresh session with a private clipboard.
The [image comparison](../../../../tests/native/wasm/cases/pixels.mjs) captures the first frame before the application receives input.
At both scales, the browser software image must match the corresponding native RGBA8 hash.
At scale two, the test enables reduced motion. The grid case also changes this preference during an idle session.
The test compares the WebGL2 image with the software image at the same scale.
Each channel can differ by up to 16. The mean absolute difference must stay at or below 0.01.

| FPAS program | Browser check |
| --- | --- |
| [editors](../../../../tests/fpas/compiler/wasm/editors.fpas) | [Grid edits, row selection and tree expansion](../../../../tests/native/wasm/cases/editors.mjs) |
| [virtualedit](../../../../tests/fpas/compiler/wasm/virtualedit.fpas) | [Draft isolation and Tab traversal across virtual grid rows](../../../../tests/native/wasm/cases/virtualedit.mjs) |
| [specialized](../../../../tests/fpas/compiler/wasm/specialized.fpas) | [Audio, creative, composer and player controls](../../../../tests/native/wasm/cases/specialized.mjs) |
| [plots](../../../../tests/fpas/compiler/wasm/plots.fpas) | [Chart values, hit indices and instrument controls](../../../../tests/native/wasm/cases/plots.mjs) |
| [devtools](../../../../tests/fpas/compiler/wasm/devtools.fpas) | [Editable request fields and nested query conditions](../../../../tests/native/wasm/cases/devtools.mjs) |
| [inspection](../../../../tests/fpas/compiler/wasm/inspection.fpas) | [Diagnostics, event traces and code coverage](../../../../tests/native/wasm/cases/inspection.mjs) |
| [workbench](../../../../tests/fpas/compiler/wasm/workbench.fpas) | [Property editors, commands, timeline and curve editing](../../../../tests/native/wasm/cases/workbench.mjs) |
| [schedule](../../../../tests/fpas/compiler/wasm/schedule.fpas) | [Day, task and card selection and rescheduling](../../../../tests/native/wasm/cases/schedule.mjs) |
| [filesystem](../../../../tests/fpas/compiler/wasm/filesystem.fpas) | [Folder selection, binary transfers and terminal input](../../../../tests/native/wasm/cases/filesystem.mjs) |
| [sharing](../../../../tests/fpas/compiler/wasm/sharing.fpas) | [Messages, slides and image operations](../../../../tests/native/wasm/cases/sharing.mjs) |
| [drawingtools](../../../../tests/fpas/compiler/wasm/drawingtools.fpas) | [Diagram editing, board commands and formatting](../../../../tests/native/wasm/cases/drawingtools.mjs) |
| [guides](../../../../tests/fpas/compiler/wasm/guides.fpas) | [Guided steps and motion controls](../../../../tests/native/wasm/cases/guides.mjs) |
| [formfields](../../../../tests/fpas/compiler/wasm/formfields.fpas) | [Number and color editors, private inputs, selectors and emoji search](../../../../tests/native/wasm/cases/formfields.mjs) |
| [appointments](../../../../tests/fpas/compiler/wasm/appointments.fpas) | [Date ranges, time columns and clock hands](../../../../tests/native/wasm/cases/appointments.mjs) |
| [commands](../../../../tests/fpas/compiler/wasm/commands.fpas) | [Menus, confirmation, gestures and signature events](../../../../tests/native/wasm/cases/commands.mjs) |
| [details](../../../../tests/fpas/compiler/wasm/details.fpas) | [Source listings, JSON paths, disclosures and popovers](../../../../tests/native/wasm/cases/details.mjs) |
| [reader](../../../../tests/fpas/compiler/wasm/reader.fpas) | [Reader navigation, help cards and status messages](../../../../tests/native/wasm/cases/reader.mjs) |

### Reproduce a native reference

1. Use a temporary copy of the test program. Pass `Describe(Model())` as the only child of a `Screen.Container`.
2. Set both extents to `Fill`, padding to 24 and gap to 12. Enable vertical scrolling and use the theme background.
3. Set `ContentPadding` to `None` in the GUI options. Use 640 by 820 for `editors` and 720 by 900 for the other programs.
4. Save one frame with [Gui.SavePng](../../std/ui/gui/host.md#verification) at scale one. Keep motion enabled.
5. To generate the second image, copy the SDK `std/` directory into a temporary directory.
   In that copy of [SavePng](../../../../src/fpas/std/ui/gui.fpas), double the pixel width and height before computing the area.
   Pass the original logical dimensions and scale `2.0` to `Core.SetViewport`. Call `Core.SetReducedMotion(Ui, true)` before drawing.
   Build with `--std-root` pointing to the temporary copy. Save one frame to a separate file.
6. Decode each PNG. Compare SHA-256 over its RGBA8 pixels in row order with the matching pair in `nativeFrames`.
   The first entry uses scale one and the second uses scale two.

The native tests check model changes. Browser tests also check roles, names, focus, selection and keyboard actions.
The [Orca tests](web-assistive.md) check speech and braille output for selected controls.
The image tests compare the initial frames. They do not compare each state of every control.
