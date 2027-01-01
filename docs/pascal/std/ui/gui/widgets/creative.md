# Creative

Compose status tags, sliders, color palettes and output settings with `View.Creative`.
Give each scene a stable ID and a visible label. Store the proposed value in the model
to retain it across redraws. Live resize sends no messages.

![Creative controls with status tags, sliders, five colors and output options](../images/creative.png)

## Example

[View context](../README.md#example-context)

```pascal fragment=gui-view
  const Sample: View := View.Creative(
    Art.Scene(
      Id := 'variations',
      Label := 'Variations',
      Content := Art.Item.Steps(3, 1, 4, Art.Tool()),
      Changed := function(Value: Art.Event): string;
      begin
        return 'variation changed';
      end function
    )
  );
```

Use `Item.Canvas` for [toolbars, node graphs, boards and result cards](../canvas.md).

## Tags and sliders

- `Tag(State, Small, Removable)` shows one of seven statuses. A removable tag sends
  `Removed` on click, Enter, Delete or Backspace. Remove it from the view in your update.
- `Ratio(Second, Share, Tone)` divides the bar between the scene label and Second.
  Share ranges from 0 to 1. Drag the divider or use the arrow keys to change the share
  by one percent. Hold Shift for ten percent.
- `Gradient(Kind, Value, Low, High, Step, Color, Swatch, Action)` uses a hue,
  temperature or opacity track. Color sets the opacity tint. Swatch shows the thumb
  color. Use a zero step for continuous dragging or a positive step to snap.
- `Steps(Value, Low, High, Action)` selects an integer stop. Use the arrows, Home
  or End. Both slider types require increasing bounds and a value inside them.

Ratio and gradient controls send `Adjusted(Value, Action)`. Steps sends
`Chosen(Value, Action)`. An empty `Tool()` keeps the standard value caption
and hides the action. Supply an icon and hint for a button. Active shows its
pressed state. A nonempty caption overrides the displayed value. The event's
Action flag distinguishes a button press from a slider edit.

## Colors and output

- `Strip(Value, Caption)` takes 1 to 16 colors and one lock per color.
  Select a swatch with the arrows and press Space or Enter to lock it.
  Clicking a swatch also toggles its lock. Shuffle preserves locked colors.
  Keep the entire `Recolored(Value, Shuffled)` proposal, including its next seed.
- `Aspect(Index, Custom)` offers 1:1, 4:5, 3:2, 16:9, 9:16 and 21:9.
  Custom adds a seventh choice. It does not open an editor.
- `Options(Labels, Index, Action)` combines a selection with a separate button.
  Both selectors use zero-based indices and send `Chosen(Value, Action)`.
- `Seed(Value, Locked, Caption)` shows an unsigned 32-bit value. Use the dice
  button to roll or the lock button to prevent rolls. Store the new value and
  lock from `Seeded(Value, Locked, Rolled)`.

Use Tab to reach individual native controls. The desktop host uses CUI's built-in
tracks and aspect ratios. Custom gradient stops, custom ratio lists and native
format strings are outside this interface.

[Types](../../../../../../src/fpas/std/ui/gui/creative.fpas) ·
[Renderer](../../../../../../src/fpas/std/ui/gui/creative/widgets.fpas) ·
[Bindings](../../../../../../src/fpas/std/ui/gui/creative/native.fpas) ·
[Native checks](../../../../../../tests/native/gui/devchecks.fpas)
