# Audio

Adjust mixer levels and inspect peaks.

![Audio mixer](../images/audio.png)

## Example

[View context](../README.md#example-context) · [Mixer controls and tour](../audio.md) · [Voice](../voice.md)

```pascal fragment=gui-view
  const Sample: View := View.Audio(
    Au.Scene(
      Id := 'master',
      Content := Au.Item.LevelMeter(Au.Meter(Levels := [0.25, 0.75], Horizontal := true))
    )
  );
```

## Interaction and focus

Focus a knob or fader and use the arrow keys to adjust its value.
Press Delete to reset it. Click a clip light to clear it.
Start the tour to inspect each control. Press Escape to close the tour.

[Source](../../../../../../src/fpas/std/ui/gui/audio/widgets.fpas)
