# Terminal handbook

[Build a first terminal app](first-app.md) with `Std.Ui.Tui.Host`.
Use the dimensions passed to the view to adjust the layout. Start at 80 columns and 25 rows.
Test the full workflow with the keyboard before adding mouse actions.

![A scrolling list of build steps and a detail panel](images/layout.png)

## Example context

The [checked fragments](../../../program-structure/build/documentation-examples.md) import `Std.Ui.Tui` as `Tui` and `Std.Ui.Tui.Views` as `Views`.
The test declares `type View = Views.View of [string];`. Return `Sample` from a terminal view that sends string messages.
Use the message type of your application for the final view.

| Task | Reference |
| --- | --- |
| Show a label, heading or status | [Text](widgets/text.md) |
| Trigger an action | [Button](widgets/button.md) · [Link](widgets/link.md) |
| Arrange controls | [Row](widgets/row.md) · [Column](widgets/column.md) · [Box](widgets/box.md) |
| Edit single-line or multiline text | [Text editor](editor.md) |
| Build a panel, menu, tab, status bar, table or chart | [View helpers](compositions.md) |

## Build a keyboard workflow

1. Give each visible action a distinct ID. Tab and Shift+Tab follow visible enabled controls.
2. Keep the selected destination separate from focus. Enter or Space activates the focused control.
3. For custom keys, return a message from [RunWithInput](host.md#input-and-focus). Return None for the host defaults.
4. Use [display width](../tui.md#cell-width) for clipping and [layout](layout.md) for sizing.
5. Check the [rendered frame](frames.md) and drive a [headless session](host.md#headless-sessions).
6. Send keys and resize the executable with [Std.Test.Terminal](../../../program-structure/cli/terminal-testing.md).

![Selected text in the name field](images/inputs.png)

Pass editor events to [Editor.Apply](editor.md#edit-a-draft) before processing shortcuts.
See [terminal adaptations](../inventory.md#choose-a-terminal-adaptation) before you choose a desktop interaction for a terminal.

[UI handbook](../README.md) · [Compare hosts](../inventory.md) · [Desktop handbook](../gui/README.md)
