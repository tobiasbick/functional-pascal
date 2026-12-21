# Native user interfaces

Build a desktop window or a terminal application with a shared [Model–View–Update session](mvu.md).
Start with the same two-state example on both hosts. Select a host to see its complete program.
For an application that owns its event loop, use [`Std.Ui.Window`](window.md).
The [Vulkan example](../graphics/vulkan/example.md) shows how to present a frame after an input event.

| Task | Desktop | Terminal |
| --- | --- | --- |
| Start an application | [First window](gui/first-app.md) | [First terminal](tui/first-app.md) |
| Browse controls | [GUI handbook](gui/README.md) | [TUI handbook](tui/README.md) |
| Arrange children | [Logical points and split panes](gui/layout.md) | [Display cells and boxes](tui/layout.md) |
| Adapt to resizing | [Responsive branches](gui/widgets/responsive.md) | [Use the terminal dimensions](tui/first-app.md) |
| Scroll content | [Scroll areas and requests](gui/layout.md#scroll-areas-and-cards) | [Panels and scrollbars](tui/compositions.md#panels-and-navigation) |
| Handle input | [Window events](gui/subscriptions.md) | [Keys and focus](tui/host.md#input-and-focus) |
| Edit a text field | [Desktop inputs](gui/inputs.md) | [Terminal editor](tui/editor.md) |
| Verify output | [Native rendering](gui/host.md#verification) | [Inspect a frame](tui/frames.md#inspect-a-frame) |

Check the [widget inventory](inventory.md) before you choose a control.
Use the [behavior matrix](behavior.md) to find tests and terminal adaptations.
For a yes or no choice, use a desktop [Checkbox](gui/widgets/checkbox.md).
In a terminal, pass the caption from [`Views.Check`](tui/compositions.md#forms-and-tables) to a [Link](tui/widgets/link.md).

## Plan the layout

Keep the selected item in the shared model. Let each view decide how much fits.

| Decision | Desktop | Terminal |
| --- | --- | --- |
| Divide spare space | Set [`Extent.Grow`](gui/layout.md#sizes) on the width or height. | Set [`BoxOptions.Grow`](tui/layout.md#boxes) along the parent stack axis. |
| Fit a narrow viewport | Use a wrapping row or set [`MinColumnWidth`](gui/layout.md#containers) on a grid. | Use `Size.Columns` to choose a column instead of a row. Measure text in [display cells](tui.md#cell-width). |
| Keep the selection visible | Send a [`Reveal` request](gui/layout.md#scroll-areas-and-cards) with the scoped IDs of the scroll area and target. | Update the first visible index in the model. Build the visible rows and pass the index to `ScrollPanel`. |

## Share application logic

1. Put user choices and data in the model. Keep the current value separate from keyboard focus.
2. Define messages for changes. Make the update return a transition with the new model.
3. Build a view for each host. A terminal view also receives the current row and column counts.
4. Send long operations to the [runner](mvu/runner.md). Apply the replies in the update.
5. Test the update separately. Verify layout, focus and input on each host that the application supports.

The hosts share the MVU contract. Each has its own view type, measurement units and input behavior.
Use [composition](mvu/composition.md) to connect child models and scope their requests.

## Example layouts

![Desktop workspace with two resizable panes](gui/images/controls.png)

![Terminal with a scrolling build list and a detail panel](tui/images/layout.png)
