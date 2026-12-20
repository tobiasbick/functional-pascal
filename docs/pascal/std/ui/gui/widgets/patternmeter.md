# PatternMeter

Inspect used and free space.

![Charts with PatternMeter](../images/charts.png)

## Example

[View context](../README.md#example-context) · [Charts](../charts.md)

```pascal fragment=gui-view
  const Sample: View := View.PatternMeter(
    'storage',
    [Charts.Part(Name := 'Photos', Value := 81.0), Charts.Part(Name := 'Video', Value := 58.0)],
    Charts.MeterStyle(Total := 256.0, Label := 'Storage', Units := 'GB')
  );
```

## Interaction and focus

Supply one to 32 parts. Set `Total` above the sum to leave space for unused capacity.
Move the pointer over a segment or its legend entry. Focus the bar with Tab.
Use Left and Right to inspect parts, Home and End to jump and Escape to clear the readout.
Set `Grayscale` to use density without color. Inspection stays in CUI and sends no application message.

[Source](../../../../../../src/fpas/std/ui/gui/charts/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/chartchecks.fpas)
