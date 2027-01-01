# Canvas and bars

Use `Std.Ui.Gui.Canvas` with [Creative](widgets/creative.md) for a node graph, a freeform board or their controls.
Precise pointer positions and drag handles make the board a desktop task.

![Toolbars, live pointers, the trip board, result card and selected files](images/canvas.png)

## Example

[View context](README.md#example-context)

```pascal fragment=gui-view
  const Sample: View := View.Creative(
    Art.Scene(
      Id := 'format',
      Label := 'Text format',
      Content := Art.Item.Canvas(Board.Item.Formatting(Board.Format())),
      Changed := function(Value: Art.Event): string;
      begin
        return 'format action';
      end function
    )
  );
```

Give each control a stable ID. Match `Art.Event.Canvas` in your update and apply the enclosed
`Board.Event` to your model. One frame can produce several edits. Apply them in order.
Live resize draws the committed values without sending messages.

## Toolbars

`Toolbar(Groups, Floating)` takes nonempty groups of buttons, dividers, modes and cycles.
Set Floating to false for raised groups. Put a primary button in its own group.
Use Tab to move focus. Activate a button with Enter or a click. Narrow bars move trailing items to the overflow menu.
Shortcut strings are hints. Bind the commands separately.

`Action(Group, Index, Value)` uses zero-based positions. A toggle proposes 1 for on and 0 for off.
Supply one label per mode icon and a valid selected index. A cycle advances through its labels.

`Formatting(Value)` uses the four standard text styles. It sends `Formatted(Value, Flags)`.
Bit 1 indicates an edit. Bit 2 requests a link change. Bit 4 reports confirmed deletion. Bit 8 requests more actions.
The example toggles the link and counts deletions.

## Editors

Set the height in points. Each editor has its own `Camera`. Store `Moved` after panning or zooming.
Click the percentage to reset zoom. Fit frames the content. Use stable nonnegative IDs for cards and links.

- `Graph` shows draggable nodes, fixed wires, a grid switch, a layers switch and optional collaborators.
  Each pin needs a unique ID. Store `Positioned` and `Options`. The layers switch changes its indicator.
  The example supplies simulated pointer coordinates and chat messages from elapsed seconds.
- `Board` supports moving and resizing cards. Click a title or a line label to edit it.
  Escape restores the original text. Store `Edited` and `Named`. Supply one checked flag per task.
  Drag from a handle to connect cards. Drop on empty space to create a connected card.
  Double-click empty space to create a separate card. The application assigns the new IDs.
- Shift-drag selects several cards. Alt and the arrow keys follow connections. Delete removes the selection.
  Remove incident lines when you process a card deletion. Right-click a card, line or empty space for the context menu.

The trip example allocates up to 16 card numbers and 32 line numbers per run, as in CUI.
**Start over** restores the original cards and lines. It retains the camera and packing choices.

## Output

`Result` loads RGBA pixels once per scoped ID. Supply the pixel dimensions, title, caption and badge.
An activation sends `Open`. The example shows a bookmark, scale and file format below the image.
`Files` shows checkboxes and anchors a selection bar to the rows. Escape clears the selection.
`Selected` returns the flags and a command index for Move, Copy or Delete. Negative indices issue no command.
The example demonstrates the controls without modifying files or generating images.

## Source and verification

- [Public data](../../../../../src/fpas/std/ui/gui/canvas.fpas) and [creative renderer](../../../../../src/fpas/std/ui/gui/creative/widgets.fpas)
- [Canvas validation](../../../../../src/fpas/std/ui/gui/canvas/validation.fpas)
- [Graph and board](../../../../../src/fpas/std/ui/gui/canvas/widgets.fpas) and [CUI declarations](../../../../../src/fpas/std/ui/gui/canvas/native.fpas)
- [Bars and file rows](../../../../../src/fpas/std/ui/gui/canvas/bars/widgets.fpas) and [CUI declarations](../../../../../src/fpas/std/ui/gui/canvas/bars/native.fpas)
- [Native tests](../../../../../tests/native/gui/devchecks.fpas)
