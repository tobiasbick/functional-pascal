# DonutChart

Read the shares of a total.

![Charts with DonutChart](../images/charts.png)

## Example

[View context](../README.md#example-context) · [Charts](../charts.md)

```pascal fragment=gui-view
  const Sample: View := View.DonutChart(
    'platforms',
    [46.0, 27.0, 17.0, 10.0],
    ['Windows', 'macOS', 'Linux', 'Other'],
    180.0,
    Charts.ValueFormat.Percent
  );
```

## Interaction and focus

Supply one label per nonnegative value and a height in points. Move the pointer over a sector to inspect it.
Use `Percent` when the values already represent percentages. The chart does not take keyboard focus.

[Source](../../../../../../src/fpas/std/ui/gui/charts/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/chartchecks.fpas)
