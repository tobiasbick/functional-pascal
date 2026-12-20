# Motion

Control playback and quick settings.

![Motion](../images/motion.png)

## Example

[View context](../README.md#example-context) · [Controls and effects](../motion.md)

```pascal fragment=gui-view
  const Sample: View := View.Motion(
    Mo.Scene(
      Id := 'pending',
      Content := Mo.Item.Loader(Mo.Shape.Dots, 22.0, Layout.Color.Default)
    )
  );
```

## Interaction and focus

Click a tile or activate it with the keyboard. Click a tab and use Left or Right to change tabs.
Drag the player scrubber to seek. Click a waveform with a progress value to focus it.
Use Left or Right to move five percentage points. Loaders and text effects do not take focus.

[Source](../../../../../../src/fpas/std/ui/gui/motion/widgets.fpas)
