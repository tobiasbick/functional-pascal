# Native page checks and CLR differences

Run the [page journeys](../../docs/behavior.md#page-journeys) with an installed SDK.
The [runner](../support/pages.fpas) maps each [catalog](../../src/shared/catalog.fpas) index to a procedure.
Each window owns its driver, gallery model and editor buffers. The runner releases them before opening another window.
All 34 pages use the same host as the application. Only the test controls the timing of events and replies.

## How to read the map

The [entry list](entry.md) names the 64 CLR calls. The six [fixture tables](README.md#counts-and-ownership) retain the original 1,375 checkpoints.
Use the prefix before the source line number to find the group below. A line number identifies a specific expectation.
The native check column describes what the test actually asserts. A related test can provide only part of the evidence for a source line.
A window that opens does not prove that every widget inside it works.

Use the [fixture dispositions](README.md#fixture-dispositions) for individual results and counts.
The tables below summarize related checks. The final column also records limits on partial evidence.
No source row depends solely on a missing driver operation.

- **Product** means the native example has a different contract. Revisit the check if the example changes.
- **Partial** means the test covers only some results or input paths.
- **Host** means the case needs a platform, runtime or binding test outside this application.

The [retained state tests](../behavior/retained.fpas) cover tag commits, invalid numbers, delete confirmation,
success feedback, drawer dismissal and scroll requests. The [layout tests](../behavior/layout.fpas)
measure actual child positions, gaps, wrapping, direction and two-axis scrolling.
The [inspection helpers](../support/inspection.fpas) use the SDK snapshot and native hit areas.
[Surface checks](../behavior/surfaces.fpas) cover shortcuts, handoff, stack lifetime, swipe, Undo and both deletion launchers.
[Detail checks](../behavior/details.fpas) cover focus, keyboard actions, captions, profile state and drawer scrolling.
Keep [strict regressions](../../docs/behavior.md#run-strict-diagnostics) separate from the required runs.

## Interaction

Use [Interaction](../support/interaction.fpas), [Journeys](../support/journeys.fpas) and the [navigation tests](../navigationmodel.fpas).

| CLR group | Native check | Differences and follow-up |
| --- | --- | --- |
| PublishedGallery, GalleryHostAssertions | Overview counts all destinations in order and checks sidebar bounds. Edit and Browse cover the drawer breakpoint, focus, appearance, resize, sheet and navigation. See PublishedGallery.104, .113, .127, .163, .185 and .195. | Overview checks brand and accents. [The compact drawer](../diagnostics/drawer.fpas) needs scrolling to reach its footer. The sheet close button has no stable name. The minimum window width is 720. |
| GalleryModel, Navigation | Navigate checks Next, Back and the lower bound (Navigation.291, .297). The model tests visit every destination, reset scrolling and retain edits. | Product. Native controls own some breadcrumb, clock and toast state. Page commands and rendering are separate checks. |
| Buttons, Segmented, ToggleGroup | Actions and Browse check Save and Reset, the disabled sample, Bold, the two segments, a short hold, cancellation and exactly one held activation. See Buttons.90–104, .111 and .129. | HoldConfirmsOnce checks the Deleted notice across release. Segments and Toggles cover per-item focus and independent choices. Icon names need separate accessibility checks. |
| Actions, ActionWidgets | Save arms a delete, confirms once, rejects a second busy save, changes theme, navigates and releases success and reset (Actions.172, .179, .201 and .211). | [Surfaces](../behavior/surfaces.fpas) checks account and reaction focus and the target theme tooltip. Split checks choice, focus and dismissal. Dial checks trigger focus, mode changes and keyboard opening. Highlight paint remains separate. |
| Selection | Selection exercises checkboxes and switches, radio choices, a slider drag, keyboard brightness and chip activation by mouse and Space (Selection.335, .339, .398, .451 and .461). | Partial. Card and star clicks use offsets from nearby controls. Individual card focus remains internal. |
| ActionsPickers, PickerFields, Dropdown | [Chips](../behavior/pickers.fpas) and [menus](../behavior/menus.fpas) check original filtered indices, dismissal and keyboard reopening. See ActionsPickers.184 and .190–204. | Known failure. Keep ActionsPickers.210 and the disabled and fading menu cases in [diagnostics](../../docs/behavior.md#run-strict-diagnostics). |
| Disclosure, DisclosureFeedback, Tooltip | [Hover](../behavior/disclosure.fpas) tests initial delay, hold, crossing, avatar width, details, keyboard activation, grace, Escape and reentry. Billing checks an action in the full image page. | Disclosure checks trigger focus, Escape and archive Undo. Tooltip content and delays use a simulated clock. See the [timer diagnostics](../diagnostics/disclosure.fpas). |
| Popover, Context, Dialog | Overlays checks a popover and focus return, right click and Escape, a confirmation, profile input, two Escapes and an outside sheet click (Popover.187, Context.176 and Dialog.179–187). | Context checks pointer placement, commands and dismissal. The native dialog close button lacks a stable ID. |
| ModalComposition, ModalPreflight, Tour, Toast | Overlays checks that the topmost sheet consumes the click. Actions checks a held command before and after release. | Product. No nested reasoning surface or modal declaration pass exists here. The tests check tour navigation, toast bounds and simulated timeouts. They do not prove OS wakes. |

## Editing and movement

Use [Editing](../support/editing.fpas), [page updates](../pageupdates.fpas) and [navigation tests](../navigationmodel.fpas).

| CLR group | Native check | Differences and follow-up |
| --- | --- | --- |
| TextField, TextArea, CredentialFields | Inputs edits and deletes Unicode scalars, isolates password, search and multiline state, updates the code and releases focus with Escape (CredentialFields.210). Edit checks Tab. | Partial. [Targets](../behavior/targets.fpas) checks the eye action, password redaction and middle tag removal. Text selection range, strength and clipboard remain separate. |
| MoneyDecimal, EditorCommands | SmartFields checks a deferred title commit, a URL edit and unchanged money on Enter. | Product. The gallery uses float64 for the two amounts. CLR decimal precision checks and editor command objects have no equivalent here. |
| DateRange, DateCalendar, TimePickers | Pickers checks the two field widths, November state, both endpoints in the inline calendar, popup cancellation, wheel movement and hour selection (DateRange.145 and .149). | The tests check day selection, reopening, the December to January transition and Escape. See the [focus failure](../diagnostics/calendar.fpas). Day selection highlighting and dial hands need separate checks. |
| ColorEmoji, RulerHistogram | Pickers checks drag release and clamps the lower price endpoint (RulerHistogram.162). Design checks hue and removal. Palette checks a single swatch. | The popup exposes saturation and hue. [Targets](../behavior/targets.fpas) checks presets and alpha after an external edit. Emoji history remains separate. |
| GalleryGridRename, GalleryTable, TableGroup | Rows checks selection replacement, cancellation, commit by record ID and sorting (GalleryGridRename.85). The stable team sort has a separate model test. | Product. [Grid selection](../../README.md#data-grid) follows display positions. The SDK keeps the cursor and range anchor private. The example filter bar leaves the document intact. |
| TreeTableMenu, Completion | Primary shortcuts stay with the active editor. Tree checks removal and restoration of children and retained file selection. Dialog submits an echo command to the example terminal. | Product. The example tree has no per-row context model. Partial. Completion lists and their active row are absent from the snapshot. |
| PlanningInteraction, Board, CanvasBars, Treemap | Planning checks the event hit area and snapped interval. Canvas checks the cursor wrap, node position, neighbour, independent reset and result card. The navigation tests exercise links. Ranking checks shuffle. | Partial. Individual board cards, link pins and treemap nodes expose no hit IDs. Do not equate shuffling a ranking with selecting a treemap node. |

## Timers, media and display

Use [Media](../support/media.fpas), [Display](../support/display.fpas), [Voice](../voice.fpas) and [Editing tools](../editing.fpas).

| CLR group | Native check | Differences and follow-up |
| --- | --- | --- |
| Feedback, Skeleton, TypewriterObservation | Upload holds the timer, delivers success twice, retries and gets failure (Feedback.366–369 and .399). Replay checks reduced motion. | [Indicators](../behavior/indicators.fpas) checks skeleton resizing, mapped widgets and storage dismissal. See the [alert failures](../diagnostics/alert.fpas). Typewriter glyph progress remains separate. |
| Audio, VoiceAi | Mixer checks drag, reset, pan, wheel, Home and navigation (Audio.201, .218, .250). Clip checks seeking, timer removal and late delivery. Conversation and the menu tests check draft and model choice. | Product. Audio samples advance on presentation. No signal service or reply handle exists. Voice has a simulated clock and no legacy orb. |
| Media, Capture, DrawingResources | Sale checks one increment while rendering images. Browse distinguishes file targets and checks synthetic cancellation and filename selection. | Browse injects external file hover and drops, filters Unicode paths and checks single delivery on both targets. Host. GPU resource counters, lifetime faults and disposal order require renderer instrumentation. |
| Reader, Display | Reader follows the outline and scrolls the nested reader back up. Palette checks that choosing a swatch leaves the application accent alone (Display.106). Charts changes and restores grayscale. | Reader checks the Install hit area, focus, selection and both scroll offsets. The invisible scroll anchor still lacks bounds. |
| DeveloperTools, SourceTools, EditingTools | Network selects a row. Expression edits and restores a regular expression. Source distinguishes good and broken JSON. Dialog submits a command (SourceTools.146). Playback rejects a tick after navigation. | Product. The sample terminal implements a fixed set of commands. Partial. Match counts, SQL token spans and track hit boxes are unavailable. |

## Window and boundary

Use [Chrome](../support/chrome.fpas), [page updates](../pageupdates.fpas) and [Journeys](../support/journeys.fpas).

| CLR group | Native check | Differences and follow-up |
| --- | --- | --- |
| Layout, NativeBox, ScrollOptions | Layout checks opposite row directions and hits (Layout.564, .568). Charts rejects a clipped target. Every scroll uses fresh geometry. Edit tests narrow layout. [Layout](../behavior/layout.fpas) checks pagination, stepper bounds and spacer geometry. | Partial. Boxes, fades, clip stacks and scrollbar paint need lower-level layout or image checks. |
| DesktopCommands, DesktopCommandMapping, DesktopExample | Commands checks an object, placement, unavailable clipboard, departure and late reply. DesktopConsumesWindowReplies checks synthetic clipboard success. | Host. No real clipboard reads, OS movement, process shutdown or external background services run in these cases. |
| DesktopChrome, TitleBar, DesktopFocus, DesktopScheduling | [TitleTools](../support/chrome.fpas) checks both segments and three tools at two widths. Edit checks resize and activation. | The [Windows probe](../win32.fpas) checks sidebar and caption clicks. Direct CUI input cannot prove system focus or wake source. |
| PublishedGallery reentry, ValidationBoundary, CuiCapabilities | Layout rejects an absent ID and a disabled release. It checks error messages for a meter, progress, skeleton, stepper, popover and calendar, then accepts input again. | Host. The native driver returns after a frame. There is no snapshot callback to reenter, CLR profile validator or dynamic capability negotiation. |

## Lower-level sources

The [264 methods](widgets.md) include platform window handling, native scopes, rendering resources and CLR packaging.
Keep handler ordering, focus, selection and invalid-input behavior observable through the public SDK in the page tests.
Binding guards, enum marshalling, internal buffer limits and process entry points require their own host tests.
The [163 adapter sites](adapter.md) identify symptoms to reproduce, not additional gallery passes.
Do not call private CUI APIs to recreate a missing observation.
