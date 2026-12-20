# BarChart

Compare grouped or stacked bars.

![Charts with BarChart](../images/charts.png)

## Example

[View context](../README.md#example-context) · [Charts](../charts.md)

```pascal fragment=gui-view
  const Sample: View := View.BarChart(
    'visits',
    [
      Charts.Series(Name := 'Desktop', Values := [42.0, 51.0]),
      Charts.Series(Name := 'Mobile', Values := [28.0, 33.0])
    ],
    Charts.Style(Labels := ['Jan', 'Feb'])
  );
```

## Interaction and focus

Move the pointer over a group to inspect the values. Set `Stacked` to combine the series in each column.
The chart does not take keyboard focus.

[Source](../../../../../../src/fpas/std/ui/gui/charts/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/chartchecks.fpas)
