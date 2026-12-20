# LineChart

Inspect a line or filled area.

![Charts with LineChart](../images/charts.png)

## Example

[View context](../README.md#example-context) · [Charts](../charts.md)

```pascal fragment=gui-view
  const Sample: View := View.LineChart(
    'sales',
    [Charts.Series(Name := 'Sales', Values := [18.0, 22.0, 21.0])],
    Charts.Style(Labels := ['Jan', 'Feb', 'Mar'], Area := true, Smooth := true)
  );
```

## Interaction and focus

Move the pointer across the plot. The crosshair follows the nearest sample.
Set `Area` for a fill and `Smooth` for curves. Set `Dither` for dots and `Stacked` for bands.
CUI handles the tooltip. The plot does not take keyboard focus.

[Source](../../../../../../src/fpas/std/ui/gui/charts/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/chartchecks.fpas)
