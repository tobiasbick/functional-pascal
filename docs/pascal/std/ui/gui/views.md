# `Std.Ui.Gui.Views`

See the [desktop handbook](README.md) for individual examples and the
[navigation reference](navigation.md) for the other view constructors.

A `View of TMsg` describes a desktop screen from the committed
[MVU model](../mvu.md). Build a new view when the model changes. The view is
plain FPAS data and can be created and inspected without a native window.

| Node | Payload |
| --- | --- |
| `Alert`, `EmptyState` | [Feedback](feedback.md) styles and action messages. |
| `Progress`, `ProgressRing`, `Meter` | A fraction or a quantity with a limit. |
| `Spinner`, `StatusSpinner` | An animation style or a job ID and status. |
| `Skeleton`, `SkeletonGroup` | A placeholder or a child with shared animation. |
| `TimelineItem`, `StyledBadge`, `Avatar`, `AvatarGroup` | Activity, label or team details. |
| `Planning` | [Plan work and events](widgets/planning.md). |
| `Visualization` | [Inspect chart data](widgets/visualization.md). |
| `Ai` | [Compose a message and inspect an answer](widgets/ai.md). |
| `Desktop` | [Arrange documents and dock panels](widgets/desktop.md). |
| `Creative` | [Edit ratios, colors and generation settings](widgets/creative.md). |
| `Instrument` | [Show readings, plot samples and edit timelines](widgets/instrument.md). |
| `Developer` | [Inspect traces and edit developer data](widgets/developer.md). |
| `Files` | [Browse folders and edit a project tree](widgets/files.md). |
| `Audio` | [Adjust mixer levels and inspect peaks](widgets/audio.md). |
| `Motion` | [Control playback and quick settings](widgets/motion.md). |
| `Social` | [Show conversations and media](widgets/social.md). |
| `CodeBlock` | [Show source code](widgets/codeblock.md). |
| `JsonView` | [Inspect a JSON tree](widgets/jsonview.md). |
| `FilterBar` | [Collect search text and filters](widgets/filterbar.md). |
| `DataGrid` | [Sort and select virtual rows](widgets/datagrid.md). |
| `GridEdit` | [Edit a grid cell](widgets/gridedit.md). |
| `TreeCell` | [Expand a folder in a table](widgets/treecell.md). |
| `Toc` | [Navigate a document](widgets/toc.md). |
| `TocAnchor` | [Mark a heading](widgets/tocanchor.md). |
| `Banner` | [Show an announcement](widgets/banner.md). |
| `Link` | [Activate a text link](widgets/link.md). |
| `HoverCard` | [Inspect the previous control](widgets/hovercard.md). |
| `ConfirmPopover` | [Confirm an anchored action](widgets/confirmpopover.md). |
| `ExpandableText` | [Expand a text excerpt](widgets/expandabletext.md). |
| `ExpandableCard` | [Expand a card](widgets/expandablecard.md). |
| `Countdown` | [Count down from a duration](widgets/countdown.md). |
| `Checklist` | [Complete onboarding steps](widgets/checklist.md). |
| `Veil` | [Reveal covered content](widgets/veil.md). |
| `Image` | [Display raw RGBA pixels or an encoded image](widgets/image.md). |
| `Dropzone` | [Accept files](widgets/dropzone.md). |
| `AvatarUpload` | [Replace a profile photo](widgets/avatarupload.md). |
| `SignaturePad` | [Draw freehand strokes](widgets/signaturepad.md). |
| `MultiSelect` | [Choose several items with chips and checkboxes](widgets/multiselect.md). |
| `DateRangePicker` | [Choose an inclusive date range in a popup](widgets/daterangepicker.md). |
| `RangeCalendar` | [Select dates in an inline calendar](widgets/rangecalendar.md). |
| `TimePicker` | [Choose hours and minutes in a popup](widgets/timepicker.md). |
| `WheelPicker` | [Select an item on a wheel](widgets/wheelpicker.md). |
| `TimeDial` | [Set hours and minutes on a clock face](widgets/timedial.md). |
| `RulerSlider` | [Measure a value on a graduated scale](widgets/rulerslider.md). |
| `HistogramSlider` | [Filter a distribution with two handles](widgets/histogramslider.md). |
| `InlineEdit` | [Edit text in place](widgets/inlineedit.md). |
| `Scrub` | [Adjust a number by dragging](widgets/scrub.md). |
| `MoneyInput` | [Edit a currency amount](widgets/moneyinput.md). |
| `ShortcutRecorder` | [Record a keyboard shortcut](widgets/shortcutrecorder.md). |
| `EmojiPicker` | [Search and select an emoji](widgets/emojipicker.md). |
| `SplitButton` | [Choose a primary or related command](widgets/splitbutton.md). |
| `ToggleGroup` | [Toggle text styles or select alignment](widgets/togglegroup.md). |
| `ConfirmButton` | [Confirm a destructive action](widgets/confirmbutton.md). |
| `StatusButton` | [Show the result of a command](widgets/statusbutton.md). |
| `Reactions` | [Toggle reactions and counts](widgets/reactions.md). |
| `ThemeSwitcher` | [Select light, dark or system mode](widgets/themeswitcher.md). |
| `ThemeToggle` | [Switch between light and dark](widgets/themetoggle.md). |
| `UserMenu` | [Open an account menu](widgets/usermenu.md). |
| `SwipeItem` | [Reveal row commands with a drag](widgets/swipeitem.md). |
| `SpeedDial` | [Expand a group of creation commands](widgets/speeddial.md). |
| `LineChart` | [Inspect a line or filled area](widgets/linechart.md). |
| `BarChart` | [Compare grouped or stacked bars](widgets/barchart.md). |
| `DonutChart` | [Read the shares of a total](widgets/donutchart.md). |
| `PatternMeter` | [Inspect used and free space](widgets/patternmeter.md). |
| `Gauge` | [Read a fraction as a percentage](widgets/gauge.md). |
| `Table` | [Data columns](data.md), sort and selection handlers, rows and current indices. |
| `TreeNode`, `TreeLeaf` | Folder state, children and a file action. |
| `StyledListItem`, `ReorderList` | Row details or source items with a permutation. |
| `Accordion`, `VirtualList` | A body with open state or a row builder with viewport dimensions. |
| `Column`, `Row` | Ordered child views on the vertical or horizontal axis. |
| `Box` | One child. |
| `Scroll` | A local ID and scrollable child. |
| `Card` | A title and child. |
| `Container` | CUI box options and an array of children. |
| `ScrollArea` | Scroll options and an array of children. |
| `CardSurface` | Card options, an array of children, and an optional click message. |
| `Split` | A local ID, split options, a ratio, a ratio handler, and an array of children per pane. |
| `Spacer`, `Gap`, `Separator` | Flexible space, fixed space in points, or a divider. |
| `Dialog` | A local ID, title, open state, child, and native dismissal message. |
| `StyledDialog` | Dialog with a description and width. `Modal` is an alias for `Nav.DialogStyle`. |
| `DialogFooter`, `ButtonGroup` | Ordered child controls. |
| `StyledButton`, `HoldButton` | A local ID, caption, style and activation message. |
| `CopyButton` | A local ID, clipboard text and activation message. |
| `Menu` | A local ID, caption, icon, icon-only flag, entries and selection handler. |
| `Text` | Text content. |
| `Button` | A local ID, caption, activation message, and enabled state. |
| `Checkbox`, `Switch` | A local ID, caption, current value, and handler for the new boolean value. |
| `CheckRow`, `Chip` | An ID, caption, state and boolean handler. CheckRow also takes a style. |
| `Radio`, `RadioCards`, `Rating` | An ID, choices or star count, current selection and int32 handler. |
| `ValueSlider`, `RangeSlider` | Bounds and a handler for a number or an interval. See [selection controls](selection.md). |
| `Slider` | A local ID, range, current value, and handler for the new `float64` value. |
| `TextInput`, `TextArea`, `SearchInput` | A local ID, current text, and handler for the new string value. |
| [Field](widgets/field.md), [TagInput](widgets/taginput.md), [CodeInput](widgets/codeinput.md) | A local ID, text, editor options and a string handler. |
| [PasswordStrength](widgets/passwordstrength.md) | A string for the native meter. |
| [Select](widgets/select.md) | An ID, choices, current index, style and index handler. |
| [DatePicker](widgets/datepicker.md), [NumberInput](widgets/numberinput.md), [ColorPicker](widgets/colorpicker.md) | An ID, current value and typed handler. See [input options](inputs.md). |
| `PillTabs`, `Breadcrumb`, `Pagination` | Choices or page count and an index handler. See [page navigation](navigation.md#page-navigation). |
| `Stepper` | Step labels and a zero-based current index. |
| `Tabs` | A local ID, labels, selected zero-based index, selection handler, and the active tab's content. |
| `Scope` | An ID segment and child. |
| `Empty` | A branch with no visible content. |

Use [`Std.Ui.Gui.Layout`](layout.md) to configure boxes, cards, scroll areas, and splits.
The `Row` and `Column` nodes use an 8-point gap.
See [desktop navigation](navigation.md) for responsive branches, navigation
items, sheets, command palettes, and appearance controls.

## Embed a child view

Import `Std.Ui.Gui.Mapping` as `Mapping`.
`Mapping.MapView(Child, LiftMsg, Scope)` embeds a child view in a parent and
translates its activation messages and control handlers. A nonempty scope
wraps the child in a `Scope` node. An empty scope uses the parent's current
scope. Nested scope nodes and local IDs are preserved. Use distinct scope
paths for sibling slices. Pass the same scope to
[`MapTransition`](../mvu/composition.md) so focus requests address the embedded
controls. Choose a child view with `case` when the model switches screens.

## Render a view

Pass the view to the [desktop host](host.md) to draw it. A local ID must be
nonempty and must contain neither a slash nor a NUL. Give controls distinct
IDs within each scope. Use NUL-free labels and values. CUI displays button,
checkbox, and switch captions up to the first `##`.

`TextInput` and `SearchInput` send the current value on Enter. `TextArea`
allows newlines. Slider controls use `float32` precision and send a
`float64` within the declared range. Tabs require at least one label and a
valid selection.

Keep a `Dialog` in the view and set `Open` from the model. CUI restores focus
when the dialog closes. The dialog ID adds a scope for its controls. An
Escape, outside click, or dialog close button can emit `Dismiss`. Set
`Open` to false in the update that handles that message.
See [Confirm a close](subscriptions.md#confirm-a-close).

When adding a view, update the public enum, the message mapping and the
[draw dispatch](../../../../../src/fpas/std/ui/gui/rendering/dispatch.fpas) together.
Both switches cover every constructor. Keep the rendering logic in the matching widget directory.

[Source](../../../../../src/fpas/std/ui/gui/views.fpas) ·
[Mapping](../../../../../src/fpas/std/ui/gui/mapping.fpas) ·
[Scene mapping](../../../../../src/fpas/std/ui/gui/mapping/scenes.fpas) ·
[Message handlers](../../../../../src/fpas/std/ui/gui/mapping/handlers.fpas) ·
[Headless view tests](../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
