# `Std.Ui.Gui.Views`

A `View of [TMsg]` describes a desktop screen from the committed
[MVU model](../mvu.md). Build a new view when the model changes. The view is
plain FPAS data and can be created and inspected without a native window.
See the [constructor index](README.md#find-a-view) for an example of each node.
The table below compares common payloads.

| Node | Payload |
| --- | --- |
| `Alert`, `EmptyState` | [Feedback](feedback.md) styles and action messages. |
| `Progress`, `ProgressRing`, `Meter` | A fraction or a quantity with a limit. |
| `Spinner`, `StatusSpinner` | An animation style or a job ID and status. |
| `Skeleton`, `SkeletonGroup` | A placeholder or a child with shared animation. |
| `TimelineItem`, `StyledBadge`, `Avatar`, `AvatarGroup` | Activity, label or team details. |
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
