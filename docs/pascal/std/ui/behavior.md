# Widget behavior matrix

Use the [inventory](inventory.md) to find the public API. Keep one row per host and constructor.
The [coverage test](../../../../tests/fpas/compiler/conformance/documentation/widgets.fpas)
checks the names, decisions and linked procedure names. Run the linked suites to check behavior.
Each row names one primary check. It does not certify every option or platform.

## Desktop tests

For new or changed controls, replay the same input against direct CUI and the FPAS view.
Compare messages, committed state and the next frame. Include repeated activation,
focus, disabled states, cancellation and boundaries when applicable.
For layout and display, check geometry, clipping or visible output.

- [Compare](../../../../tests/native/gui/parity.fpas) checks two clicks in separate CUI contexts.
  One uses direct calls. The other renders mapped FPAS views.
- [Workflows](../../../../tests/native/gui/workflows.fpas) and the other native checks
  drive the FPAS renderer with CUI events or check layout and validation against expected results.
  Run the native test DrawsAndEditsWithCuiWithoutAWindow.

[OverlayActions](../../../../tests/native/gui/workflows.fpas) opens a test dialog and sheet.
The [dialog fixture](../../../../tests/native/gui/dialogs.fpas) checks dialog movement, resizing, shared preferences, filter actions and the four toast triggers.

## Browser checks

The [browser host tests](../../program-structure/compiler/web.md#test-the-browser-host) use the same FPAS update functions as the native CUI driver.
Run `Trace` in [Controls](../../../../tests/fpas/compiler/wasm/interaction.fpas) for buttons, overlays, switches, checkboxes and sliders.
Run `Trace` in [Collections](../../../../tests/fpas/compiler/wasm/collections.fpas) for select and number input, tree nodes and leaves, accordion, link, list item, tabs, table, grid, navigation, breadcrumb, radio cards, toggle group, range slider and status button.
The browser runner checks those changes through [interactions](../../../../tests/native/wasm/interaction.mjs) and [navigation](../../../../tests/native/wasm/navigation.mjs).

## Terminal tests

Decide separately for each task and option. **Support** uses a terminal constructor.
**Adapt** keeps a useful task with different controls or fewer options.
**Omit** leaves a feature or a whole widget out. Record why. Do not add a port to fill a row.
For each supported or adapted behavior, check the result, focus, keyboard access,
mouse targets where applicable, cell styles and clipping. Test complete graphemes.
Run the terminal frame and headless tests.
Exercise changed workflows at 80 × 25 and 56 × 25 cells. Check resize and return to the page.
Compare against terminal cells and task results. Desktop pixel geometry does not apply.

## Checks by constructor

The desktop links identify the native test suite for each family.
Terminal tests cover the underlying layout, focus, [editor](tui/editor.md) or [view helper](tui/compositions.md).
An application must test its own mapping from these operations to domain actions.

| Host | Constructor | Primary check | Desktop test | Terminal | Terminal primitive test | Terminal scope |
| --- | --- | --- | --- | --- | --- | --- |
| gui | Column | Vertical order and child activation | [Stepper](../../../../tests/native/gui/workflows.fpas) | Support | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Stack rows |
| gui | Row | Separate scroll targets | [ScrollTargets](../../../../tests/native/gui/layoutchecks.fpas) | Support | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Align cells horizontally |
| gui | Box | Reach a nested action | [Controls](../../../../tests/native/gui/workflows.fpas) | Support | [ClipsFixedRootAndItsPadding](../../../../tests/fpas/std/ui/tui/frames.fpas) | Clip the child to its padded box |
| gui | Scroll | Reach a child in a viewport | [Controls](../../../../tests/native/gui/workflows.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Move the cursor by row or page and pass the visible rows to ScrollPanel |
| gui | Card | Reach a titled child | [Controls](../../../../tests/native/gui/workflows.fpas) | Omit | — | Use a titled panel to group related fields |
| gui | Container | Bounds and direction | [BoundsAndDirection](../../../../tests/native/gui/layoutchecks.fpas) | Adapt | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Use Box and Flow |
| gui | ScrollArea | Target one scoped viewport | [ScrollTargets](../../../../tests/native/gui/layoutchecks.fpas) | Omit | — | The application controls the visible range of a list |
| gui | CardSurface | Card geometry | [CardLayout](../../../../tests/native/gui/layoutchecks.fpas) | Omit | — | Surface options need pixel geometry |
| gui | Split | Drag the divider | [DragDivider](../../../../tests/native/gui/layoutchecks.fpas) | Omit | — | Reflow panes when the terminal width changes |
| gui | Spacer | Allocate spare width | [Spacing](../../../../tests/native/gui/layoutchecks.fpas) | Adapt | [DistributesSpareCellsByWeightAndSharesBoxColors](../../../../tests/fpas/std/ui/tui/frames.fpas) | Use weighted boxes |
| gui | Gap | Reserve fixed space | [Spacing](../../../../tests/native/gui/layoutchecks.fpas) | Adapt | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Count the gap in cells |
| gui | Separator | Separate adjacent items | [Spacing](../../../../tests/native/gui/layoutchecks.fpas) | Adapt | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Draw a line with glyphs |
| gui | Dialog | Dismiss once on Escape | [CheckDialog](../../../../tests/native/gui/renderer.fpas) | Adapt | [ResolvesRequestedFocusAgainstResizedFrames](../../../../tests/fpas/std/ui/tui/headless.fpas) | Replace the page and restore focus to the trigger on close |
| gui | StyledDialog | Confirm or dismiss | [Controls](../../../../tests/native/gui/workflows.fpas) | Adapt | [ResolvesRequestedFocusAgainstResizedFrames](../../../../tests/fpas/std/ui/tui/headless.fpas) | Show a short prompt |
| gui | Text | Render the label | [Controls](../../../../tests/native/gui/workflows.fpas) | Support | [KeepsVisibleGraphemesAndClipsWideGlyphsWhole](../../../../tests/fpas/std/ui/tui/frames.fpas) | Clip whole graphemes |
| gui | Button | Activate twice | [Compare](../../../../tests/native/gui/parity.fpas) | Support | [RoutesKeyboardAndMouseThroughTheSameFocus](../../../../tests/fpas/std/ui/tui/headless.fpas) | Use keyboard or mouse |
| gui | StyledButton | Ignore busy and disabled actions | [CheckButtons](../../../../tests/native/gui/renderer.fpas) | Omit | — | A labeled button covers the action without size or style variants |
| gui | ButtonGroup | Reach the active member | [CheckButtons](../../../../tests/native/gui/renderer.fpas) | Adapt | [RoutesKeyboardAndMouseThroughTheSameFocus](../../../../tests/fpas/std/ui/tui/headless.fpas) | Place related buttons in a row |
| gui | CopyButton | Deliver the copy action | [CheckButtons](../../../../tests/native/gui/renderer.fpas) | Omit | — | A remote terminal can use a different clipboard |
| gui | HoldButton | Complete a sustained press | [CheckButtons](../../../../tests/native/gui/renderer.fpas) | Adapt | [ResolvesRequestedFocusAgainstResizedFrames](../../../../tests/fpas/std/ui/tui/headless.fpas) | Ask for confirmation to avoid accidental key repeats |
| gui | Menu | Skip labels and choose an action | [CheckButtons](../../../../tests/native/gui/renderer.fpas) | Adapt | [ResolvesRequestedFocusAgainstResizedFrames](../../../../tests/fpas/std/ui/tui/headless.fpas) | Choose a command with the arrow keys and Enter |
| gui | Popover | Toggle and close with Apply | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | Use a field in the current view for filters |
| gui | ContextMenu | Right-click and choose or dismiss | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | A secondary click requires a pointer |
| gui | Icon | Compare the centered ellipsis | [Controls](../../../../tests/native/gui/workflows.fpas) | Omit | — | Use readable labels |
| gui | ListItem | Activate the activity row | [Compare](../../../../tests/native/gui/parity.fpas) | Adapt | [PanelKeepsSelectionAndAction](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Use arrows to highlight a row and Enter to open it |
| gui | DialogFooter | Route a scoped confirmation | [Controls](../../../../tests/native/gui/workflows.fpas) | Adapt | [ResolvesRequestedFocusAgainstResizedFrames](../../../../tests/fpas/std/ui/tui/headless.fpas) | Offer Cancel and Reset with focus on Cancel |
| gui | Checkbox | Toggle twice | [Compare](../../../../tests/native/gui/parity.fpas) | Adapt | [CheckLinkTogglesOncePerActivation](../../../../tests/fpas/std/ui/tui/controls.fpas) | Show a check mark and toggle it with Space |
| gui | Switch | Toggle twice | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | Use the same checkbox for all binary choices |
| gui | Slider | Move with the arrow key | [Controls](../../../../tests/native/gui/workflows.fpas) | Omit | — | Enter a number directly for precise control |
| gui | CheckRow | Toggle enabled rows only | [Run](../../../../tests/native/gui/inputchecks.fpas) | Adapt | [LinkActivationCommitsAndReflows](../../../../tests/fpas/std/ui/tui/headless.fpas) | Pair the checkbox with a label |
| gui | Radio | Select once and suppress repeats | [Compare](../../../../tests/native/gui/parity.fpas) | Adapt | [LinkActivationCommitsAndReflows](../../../../tests/fpas/std/ui/tui/headless.fpas) | Move between exclusive options with the arrow keys |
| gui | RadioCards | Select a card | [Run](../../../../tests/native/gui/inputchecks.fpas) | Omit | — | A radio group needs less space |
| gui | ValueSlider | Change the labeled value | [Run](../../../../tests/native/gui/inputchecks.fpas) | Omit | — | Use a labeled number field |
| gui | RangeSlider | Move each handle | [Run](../../../../tests/native/gui/inputchecks.fpas) | Omit | — | Two drag targets need precise pointing |
| gui | Chip | Toggle twice | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | Use a checklist for multiple choices |
| gui | Rating | Choose and clear a star | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | The terminal has no star targets |
| gui | TextInput | Type into one line | [EditorsAcceptInput](../../../../tests/native/gui/workflows.fpas) | Adapt | [EditsWholeGraphemes](../../../../tests/fpas/std/ui/tui/editor.fpas) | Move, select and replace whole graphemes on one line |
| gui | TextArea | Type into the editor | [EditorsAcceptInput](../../../../tests/native/gui/workflows.fpas) | Adapt | [MovesAcrossLines](../../../../tests/fpas/std/ui/tui/editor.fpas) | Insert line breaks and move between lines |
| gui | SearchInput | Type a query | [EditorsAcceptInput](../../../../tests/native/gui/workflows.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Filter a list as the query changes |
| gui | Field | Edit one scoped field | [Run](../../../../tests/native/gui/inputchecks.fpas) | Adapt | [KeepsSelectionVisible](../../../../tests/fpas/std/ui/tui/editor.fpas) | Show a label, the caret and the visible selection |
| gui | TagInput | Add and remove a topic | [Run](../../../../tests/native/gui/inputchecks.fpas) | Omit | — | Token rules belong to the application |
| gui | CodeInput | Edit a partial and full code | [Run](../../../../tests/native/gui/inputchecks.fpas) | Omit | — | Use a single field for a code |
| gui | PasswordStrength | Reject embedded NUL | [Invalid](../../../../tests/native/gui/inputchecks.fpas) | Omit | — | The terminal editor displays its input |
| gui | Select | Choose the next item | [Run](../../../../tests/native/gui/inputchecks.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Filter the list, move with the arrow keys and choose with Enter |
| gui | DatePicker | Open the calendar and pick a day | [Run](../../../../tests/native/gui/inputchecks.fpas) | Omit | — | A calendar grid consumes several rows |
| gui | NumberInput | Increment and stop at maximum | [Run](../../../../tests/native/gui/inputchecks.fpas) | Adapt | [EditsWholeGraphemes](../../../../tests/fpas/std/ui/tui/editor.fpas) | Type a bounded integer or step by one or ten with the arrow keys |
| gui | ColorPicker | Choose a popup color | [Run](../../../../tests/native/gui/inputchecks.fpas) | Omit | — | The color surface requires pointer coordinates |
| gui | PillTabs | Select the second tab once | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | Use one tab style with a visible selection marker |
| gui | Breadcrumb | Activate the ancestor twice | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | Use Backspace to reach a parent directory |
| gui | Pagination | Choose another page once | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | Page Up and Page Down move through lists directly |
| gui | Alert | Display a notice with an optional dismiss button | [Click](../../../../tests/native/gui/feedbackchecks.fpas) | Adapt | [LinkActivationCommitsAndReflows](../../../../tests/fpas/std/ui/tui/headless.fpas) | Dismiss or restore a warning with a link |
| gui | Progress | Show how much work is complete | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Show a bar and a percentage |
| gui | Meter | Compare usage with a limit | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Show the current count and capacity beside a bar |
| gui | Spinner | Indicate work in progress | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Adapt | [ProcessesDeferredCompletionThroughTheMailbox](../../../../tests/fpas/std/ui/tui/headless.fpas) | Advance one glyph on each progress message |
| gui | Skeleton | Reserve space while content loads | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Omit | — | Show a loading message |
| gui | SkeletonGroup | Synchronize loading placeholders | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Omit | — | One job indicator covers the whole operation |
| gui | StatusSpinner | Show the state of a job | [Upload](../../../../tests/native/gui/feedbackchecks.fpas) | Adapt | [ProcessesDeferredCompletionThroughTheMailbox](../../../../tests/fpas/std/ui/tui/headless.fpas) | Combine the activity glyph with the job state and count |
| gui | TimelineItem | Show an event in an activity list | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Omit | — | The application controls the event log |
| gui | ProgressRing | Display a goal as a circular percentage | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Omit | — | Use the percentage on the progress bar |
| gui | StyledBadge | Label a state with a semantic color | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Adapt | [NestedFillsInheritTheirOwnParentColors](../../../../tests/fpas/std/ui/tui/frames.fpas) | Emphasize a status label with a cell style |
| gui | Avatar | Display initials and presence | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Omit | — | Text identifies the user |
| gui | AvatarGroup | Show a team in a row of avatars | [Run](../../../../tests/native/gui/feedbackchecks.fpas) | Omit | — | Overlapping portraits need graphical layout |
| gui | EmptyState | Offer an action when a collection is empty | [Click](../../../../tests/native/gui/feedbackchecks.fpas) | Adapt | [LinkActivationCommitsAndReflows](../../../../tests/fpas/std/ui/tui/headless.fpas) | Show an empty result and keep the search field available |
| gui | Planning | Plan work and events | [Run](../../../../tests/native/gui/planningchecks.fpas) | Omit | — | Scheduling rules belong to the application |
| gui | Visualization | Inspect chart data | [Run](../../../../tests/native/gui/vizchecks.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Inspect daily values with bars, a sparkline and shaded cells |
| gui | Ai | Compose a message and inspect an answer | [Run](../../../../tests/native/gui/aichecks.fpas) | Omit | — | Conversation state and model actions belong to the application |
| gui | Desktop | Select document tabs, dock panels and activate commands. | [Desktop](../../../../tests/native/gui/devchecks.fpas) | Omit | — | Native window management and dock targets require a desktop. |
| gui | Creative | Dismiss tags, edit sliders, lock swatches, shuffle, choose a shape and format, trigger tools and roll or lock a seed. | [Run](../../../../tests/native/gui/devchecks.fpas) | Omit | — | Image editing needs a pixel preview |
| gui | Instrument | Show measurements, a stacked chart, a timeline and a dot display. Add, drag and remove events. | [Run](../../../../tests/native/gui/devchecks.fpas) | Omit | — | Measurement scales and event editing depend on the application |
| gui | Developer | Inspect traces, requests, dependencies, commits, jobs and problems. Edit headers, rules and schedules. Inspect shortcuts, tests, frames, commits and coverage. Edit patterns and requests. Explore endpoints and flags. Inspect daily uptime and select time buckets. | [Run](../../../../tests/native/gui/devchecks.fpas) | Omit | — | Each tool defines its own data and commands |
| gui | Files | Browse folders, choose paths, move rows and run sample commands | [Run](../../../../tests/native/gui/filechecks.fpas) | Adapt | [ProcessesDeferredCompletionThroughTheMailbox](../../../../tests/fpas/std/ui/tui/headless.fpas) | Read a directory in a background job and choose a file or folder |
| gui | Audio | Adjust mixer levels and inspect peaks | [Run](../../../../tests/native/gui/audiochecks.fpas) | Omit | — | Mixer controls need an audio source |
| gui | Motion | Control playback and quick settings | [Run](../../../../tests/native/gui/motionchecks.fpas) | Omit | — | Decorative animation requires repeated redraws |
| gui | Social | Show conversations and media | [Run](../../../../tests/native/gui/socialchecks.fpas) | Omit | — | Conversations and reactions depend on the application |
| gui | CodeBlock | Show source code | [Run](../../../../tests/native/gui/codechecks.fpas) | Omit | — | Use text for source lines |
| gui | JsonView | Inspect a JSON tree | [Run](../../../../tests/native/gui/codechecks.fpas) | Omit | — | The application can map parsed data to a tree |
| gui | FilterBar | Collect search text and filters | [Run](../../../../tests/native/gui/gridchecks.fpas) | Adapt | [EditsWholeGraphemes](../../../../tests/fpas/std/ui/tui/editor.fpas) | Edit a filter to narrow the visible rows by name or team |
| gui | DataGrid | Sort and select virtual rows | [Run](../../../../tests/native/gui/gridchecks.fpas) | Adapt | [BuildsLongListsAndRowsInOrder](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Build the visible rows and track selection by record ID |
| gui | GridEdit | Edit a grid cell | [Run](../../../../tests/native/gui/gridchecks.fpas) | Adapt | [EditsWholeGraphemes](../../../../tests/fpas/std/ui/tui/editor.fpas) | Edit a name in place and cancel with Escape |
| gui | TreeCell | Expand a folder in a table | [Run](../../../../tests/native/gui/gridchecks.fpas) | Adapt | [LinkActivationCommitsAndReflows](../../../../tests/fpas/std/ui/tui/headless.fpas) | Indent children and toggle the current folder with Enter |
| gui | Toc | Navigate a document | [Run](../../../../tests/native/gui/readerchecks.fpas) | Omit | — | Section navigation belongs to the document reader |
| gui | TocAnchor | Mark a heading | [Run](../../../../tests/native/gui/readerchecks.fpas) | Omit | — | The reader tracks its current section |
| gui | Banner | Show an announcement | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | Use one dismissible warning |
| gui | Link | Activate a text link | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Support | [LinkActivationCommitsAndReflows](../../../../tests/fpas/std/ui/tui/headless.fpas) | Activate a text action with Enter or Space |
| gui | HoverCard | Inspect the previous control | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | Keyboard focus cannot supply a pointer hover |
| gui | ConfirmPopover | Confirm an anchored action | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | Use a confirmation dialog with focus on Cancel |
| gui | ExpandableText | Expand a text excerpt | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | Wrap the text at the available width |
| gui | ExpandableCard | Expand a card | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | Use a tree for expandable content |
| gui | Countdown | Count down from a duration | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | A ticking clock requires periodic redraws |
| gui | Checklist | Complete onboarding steps | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | The application tracks task completion |
| gui | Veil | Reveal covered content | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | The terminal has no cover layer |
| gui | Image | Display an RGBA image | [Run](../../../../tests/native/gui/disclosurechecks.fpas) | Omit | — | The terminal host has no RGBA image surface |
| gui | Dropzone | Accept files | [Run](../../../../tests/native/gui/capturechecks.fpas) | Omit | — | Desktop file drops require a graphical surface |
| gui | AvatarUpload | Replace a profile photo | [Run](../../../../tests/native/gui/capturechecks.fpas) | Omit | — | Image preview requires a graphical surface |
| gui | SignaturePad | Draw freehand strokes | [Run](../../../../tests/native/gui/capturechecks.fpas) | Omit | — | Freehand input requires a graphical surface |
| gui | MultiSelect | Choose several items with chips and checkboxes | [Run](../../../../tests/native/gui/pickerchecks.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Filter choices, toggle with Space and save the set with Enter |
| gui | DateRangePicker | Choose an inclusive date range in a popup | [Run](../../../../tests/native/gui/pickerchecks.fpas) | Omit | — | The application validates date ranges |
| gui | RangeCalendar | Select dates in an inline calendar | [Run](../../../../tests/native/gui/pickerchecks.fpas) | Omit | — | The range grid needs several rows |
| gui | TimePicker | Choose hours and minutes in a popup | [Run](../../../../tests/native/gui/pickerchecks.fpas) | Omit | — | The application parses time values |
| gui | WheelPicker | Select an item on a wheel | [Run](../../../../tests/native/gui/pickerchecks.fpas) | Omit | — | Use a searchable list for long sets of choices |
| gui | TimeDial | Set hours and minutes on a clock face | [Run](../../../../tests/native/gui/pickerchecks.fpas) | Omit | — | A clock face requires angular positioning |
| gui | RulerSlider | Measure a value on a graduated scale | [Run](../../../../tests/native/gui/pickerchecks.fpas) | Omit | — | Enter the measurement directly in a number field |
| gui | HistogramSlider | Filter a distribution with two handles | [Run](../../../../tests/native/gui/pickerchecks.fpas) | Omit | — | Two handles and a distribution plot need precise pointing |
| gui | InlineEdit | Edit text in place | [Run](../../../../tests/native/gui/smartchecks.fpas) | Adapt | [EditsWholeGraphemes](../../../../tests/fpas/std/ui/tui/editor.fpas) | Use Enter to commit the draft or Escape to cancel |
| gui | Scrub | Adjust a number by dragging | [Run](../../../../tests/native/gui/smartchecks.fpas) | Omit | — | The number field already supports step keys |
| gui | MoneyInput | Edit a currency amount | [Run](../../../../tests/native/gui/smartchecks.fpas) | Omit | — | Currency formatting belongs to the application |
| gui | ShortcutRecorder | Record a keyboard shortcut | [Run](../../../../tests/native/gui/smartchecks.fpas) | Omit | — | The terminal can intercept keys before they reach the host |
| gui | EmojiPicker | Search and select an emoji | [Run](../../../../tests/native/gui/smartchecks.fpas) | Omit | — | Emoji widths vary between terminals |
| gui | SplitButton | Choose a primary or related command | [Run](../../../../tests/native/gui/actionchecks.fpas) | Omit | — | Use a button and a separate menu |
| gui | ToggleGroup | Toggle text styles or select alignment | [Run](../../../../tests/native/gui/actionchecks.fpas) | Omit | — | Use a radio group or a checklist |
| gui | ConfirmButton | Confirm a destructive action | [Run](../../../../tests/native/gui/actionchecks.fpas) | Adapt | [ResolvesRequestedFocusAgainstResizedFrames](../../../../tests/fpas/std/ui/tui/headless.fpas) | Open a confirmation dialog before resetting a value |
| gui | StatusButton | Show the result of a command | [Run](../../../../tests/native/gui/actionchecks.fpas) | Adapt | [RoutesKeyboardAndMouseThroughTheSameFocus](../../../../tests/fpas/std/ui/tui/headless.fpas) | Show the result below the command buttons |
| gui | Reactions | Toggle reactions and counts | [Run](../../../../tests/native/gui/actionchecks.fpas) | Omit | — | The application defines reactions and counts |
| gui | ThemeSwitcher | Select light, dark or system mode | [Run](../../../../tests/native/gui/actionchecks.fpas) | Omit | — | The terminal host has no system theme selector |
| gui | ThemeToggle | Switch between light and dark | [Run](../../../../tests/native/gui/actionchecks.fpas) | Adapt | [NestedFillsInheritTheirOwnParentColors](../../../../tests/fpas/std/ui/tui/frames.fpas) | Switch between light and dark cell colors |
| gui | UserMenu | Open an account menu | [Run](../../../../tests/native/gui/actionchecks.fpas) | Omit | — | Account commands belong to the application |
| gui | SwipeItem | Reveal row commands with a drag | [Run](../../../../tests/native/gui/actionchecks.fpas) | Omit | — | Swipe gestures require pointer movement |
| gui | SpeedDial | Expand a group of creation commands | [Run](../../../../tests/native/gui/actionchecks.fpas) | Omit | — | A command menu keeps actions reachable by keyboard |
| gui | LineChart | Inspect a line or filled area | [Run](../../../../tests/native/gui/chartchecks.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Show one sparkline and its peak |
| gui | BarChart | Compare grouped or stacked bars | [Run](../../../../tests/native/gui/chartchecks.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Compare labeled horizontal bars on the same scale |
| gui | DonutChart | Read the shares of a total | [Run](../../../../tests/native/gui/chartchecks.fpas) | Omit | — | Circular sectors need a graphical surface |
| gui | PatternMeter | Inspect used and free space | [Run](../../../../tests/native/gui/chartchecks.fpas) | Omit | — | Use a bar and a numeric readout |
| gui | Gauge | Read a fraction as a percentage | [Run](../../../../tests/native/gui/chartchecks.fpas) | Omit | — | Use a percentage for an exact reading |
| gui | Table | Sort columns and select a row | [Compare](../../../../tests/native/gui/datachecks.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Sort columns and mark the selected rows |
| gui | TreeNode | Expand a tree branch | [Compare](../../../../tests/native/gui/datachecks.fpas) | Adapt | [LinkActivationCommitsAndReflows](../../../../tests/fpas/std/ui/tui/headless.fpas) | Expand or collapse the current branch with Enter |
| gui | TreeLeaf | Choose a file in a tree | [Compare](../../../../tests/native/gui/datachecks.fpas) | Adapt | [LinkActivationCommitsAndReflows](../../../../tests/fpas/std/ui/tui/headless.fpas) | Open the selected leaf to read its path |
| gui | StyledListItem | Show a list row with a time and selection | [Compare](../../../../tests/native/gui/datachecks.fpas) | Adapt | [PanelKeepsSelectionAndAction](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Mark the current row and show details beside the list |
| gui | ReorderList | Reorder items by dragging | [Compare](../../../../tests/native/gui/datachecks.fpas) | Omit | — | Drag handles require a pointer |
| gui | Accordion | Expand an answer | [Compare](../../../../tests/native/gui/datachecks.fpas) | Omit | — | A tree already supports expanding a branch |
| gui | VirtualList | Build only the rows near the viewport | [VirtualRows](../../../../tests/native/gui/datachecks.fpas) | Adapt | [BuildsLongListsAndRowsInOrder](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Build only the rows in the current window |
| gui | Stepper | Check Back and advance to Finish | [Stepper](../../../../tests/native/gui/workflows.fpas) | Omit | — | The application decides how a task advances |
| gui | Tabs | Change the active tab once | [Compare](../../../../tests/native/gui/parity.fpas) | Adapt | [MenuAndTabKeepSelectionSeparateFromFocus](../../../../tests/fpas/std/ui/tui/controls.fpas) | Mark the active tab independently of keyboard focus |
| gui | Scope | Distinguish repeated local IDs | [Exercise](../../../../tests/native/gui/renderer.fpas) | Omit | — | The application supplies unique IDs |
| gui | Empty | Remove the editor | [EditorsAcceptInput](../../../../tests/native/gui/workflows.fpas) | Omit | — | Leave the child out of the list |
| gui | Group | Route actions through sibling nodes | [Stepper](../../../../tests/native/gui/workflows.fpas) | Omit | — | Append siblings to the parent list |
| gui | Responsive | Switch at 760 pixels | [CheckNavigation](../../../../tests/native/gui/renderer.fpas) | Adapt | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Choose layout by column count |
| gui | Appearance | Render light and dark scenes | [Controls](../../../../tests/native/gui/workflows.fpas) | Adapt | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Change cell colors |
| gui | TitleBar | Route a scoped caption action | [CheckTitleBar](../../../../tests/native/gui/renderer.fpas) | Omit | — | The terminal owns its window |
| gui | StyledText | Render styled labels | [Controls](../../../../tests/native/gui/workflows.fpas) | Support | [DistributesSpareCellsByWeightAndSharesBoxColors](../../../../tests/fpas/std/ui/tui/frames.fpas) | Apply cell styles |
| gui | Heading | Render a heading | [Controls](../../../../tests/native/gui/workflows.fpas) | Adapt | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Use a text heading |
| gui | Badge | Render the version | [Controls](../../../../tests/native/gui/workflows.fpas) | Omit | — | Use a short status label |
| gui | NavSection | Render section labels | [Controls](../../../../tests/native/gui/workflows.fpas) | Adapt | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Use a section heading |
| gui | NavItem | Activate the destination | [CheckNavigation](../../../../tests/native/gui/renderer.fpas) | Adapt | [PanelKeepsSelectionAndAction](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Mark the active destination with a menu link |
| gui | IconButton | Activate with Enter | [Controls](../../../../tests/native/gui/workflows.fpas) | Omit | — | Use a labeled button |
| gui | Segmented | Select one segment once | [Compare](../../../../tests/native/gui/parity.fpas) | Omit | — | Use radio options for values and tabs for pages |
| gui | AccentSwatch | Click an accent | [Controls](../../../../tests/native/gui/workflows.fpas) | Adapt | [NestedFillsInheritTheirOwnParentColors](../../../../tests/fpas/std/ui/tui/frames.fpas) | Cycle the accent with a labeled button |
| gui | Sheet | Dismiss on Escape | [CheckNavigation](../../../../tests/native/gui/renderer.fpas) | Omit | — | A dialog can take the full width of the terminal |
| gui | CommandPalette | Filter and choose or dismiss | [CheckPalette](../../../../tests/native/gui/renderer.fpas) | Adapt | [ClampsAndFilters](../../../../tests/fpas/std/ui/tui/compositions.fpas) | Filter page names and open a match with Enter |
| tui | Row | Align siblings | — | Support | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Horizontal flow |
| tui | Column | Stack siblings | — | Support | [LaysOutRowsColumnsAndAlignment](../../../../tests/fpas/std/ui/tui/frames.fpas) | Vertical flow |
| tui | Box | Clip padded content | — | Support | [ClipsFixedRootAndItsPadding](../../../../tests/fpas/std/ui/tui/frames.fpas) | Fixed bounds |
| tui | Text | Keep whole graphemes | — | Support | [KeepsVisibleGraphemesAndClipsWideGlyphsWhole](../../../../tests/fpas/std/ui/tui/frames.fpas) | Wide text |
| tui | Button | Release focus when disabled | — | Support | [DisabledButtonReleasesFocusAndRejectsInput](../../../../tests/fpas/std/ui/tui/controls.fpas) | Skip disabled buttons with the keyboard and mouse |
| tui | Link | Activate once per click or key | — | Support | [CheckLinkTogglesOncePerActivation](../../../../tests/fpas/std/ui/tui/controls.fpas) | Keep focus after resize and restrict clicks to visible cells |
