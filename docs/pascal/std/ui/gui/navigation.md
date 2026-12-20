# Desktop navigation

Build navigation with [`Std.Ui.Gui.Views`](views.md). Keep the selected
destination, open overlays, theme, and accent in the MVU model. Import
`Std.Ui.Gui.Navigation` for control options and `Std.Ui.Gui.Icons` for
glyphs from the bundled icon font.
Use `Nav.TocItem` to link a [table of contents](reader.md) to document headings.

| View | Purpose |
| --- | --- |
| [TitleBar](widgets/titlebar.md) | Draw a caption and controls with TitleBarStyle. Windows can replace the system caption. |
| `Group` | Submit child views without adding a layout container. |
| `Responsive` | Draw the narrow branch below a width in logical points and the wide branch at or above it. |
| `Appearance` | Apply a theme and accent to the window and draw the child. |
| `StyledText`, `Heading`, `Badge` | Draw styled text, a heading at level 1–4, or a badge. |
| `NavSection`, `NavItem` | Draw a section heading or an item with selection and an optional icon. A shared highlight ID animates selection within the same container. |
| `IconButton` | Draw an icon button with an optional tooltip. |
| [StyledButton](widgets/styledbutton.md), [ButtonGroup](widgets/buttongroup.md) | Set button styles and join adjacent controls. |
| [CopyButton](widgets/copybutton.md), [HoldButton](widgets/holdbutton.md) | Copy text or require a sustained press. |
| [Icon](widgets/icon.md), [ListItem](widgets/listitem.md) | Draw a glyph or show an activity with a subtitle and avatar. |
| [Popover](widgets/popover.md), [ContextMenu](widgets/contextmenu.md) | Attach a panel or secondary-click menu to the preceding anchor. |
| [Menu](widgets/menu.md) | Send the selected row index from a dropdown. |
| [StyledDialog](widgets/styleddialog.md), [DialogFooter](widgets/dialogfooter.md) | Describe a choice and align the actions. |
| `Segmented`, `AccentSwatch` | Select a zero-based option or an accent. |
| `Sheet` | Open an overlay from a window edge. Use `SheetStyle` to set its size and header subtitle. |
| `CommandPalette` | Filter and select from at least one command. Return the selected zero-based index to the model. |

Keep the sheet and palette nodes in the view while they close so the
host can draw their exit animations. Set `Open` to false after a dismiss
message. Set it to false after choosing a palette command if the palette
should close. `Nav.Command.Hint` displays shortcut text. Register the
actual shortcut in [window subscriptions](subscriptions.md).

Use `View.Responsive` for layout and `ViewportChanged` to update model
state after a resize. For example, an application can close the drawer when the
wide branch takes over. A live resize selects the current branch without
dispatching messages.

## Page navigation

Use [Tabs](widgets/tabs.md) with content or [PillTabs](widgets/pilltabs.md) with optional icons.
Keep each index in a separate model field.
Use [Breadcrumb](widgets/breadcrumb.md) for ancestor links and [Pagination](widgets/pagination.md) for page numbers.
Use [Stepper](widgets/stepper.md) to show progress. Set `Nav.Notice.Success` for the final button.
The danger tone takes priority if you also set `Danger`.

[Pagination adapter](../../../../../src/fpas/std/ui/gui/navigation/paths.fpas) ·
[Interaction tests](../../../../../tests/native/gui/inputchecks.fpas)

## Implementation

The native GUI test checks both responsive branches without opening a
window. It also checks keyboard selection, sheet dismissal, and palette search.
[Headless driver](../../../../../tests/native/gui/renderer.fpas)

[Navigation options](../../../../../src/fpas/std/ui/gui/navigation.fpas) ·
[Icons](../../../../../src/fpas/std/ui/gui/icons.fpas) ·
[Widget adapter](../../../../../src/fpas/std/ui/gui/navigation/widgets.fpas) ·
[Native bindings](../../../../../src/fpas/std/ui/gui/navigation/native.fpas)
