# Gauge

Read a fraction as a percentage.

![Charts with Gauge](../images/charts.png)

## Example

[View context](../README.md#example-context) · [Charts](../charts.md)

```pascal fragment=gui-view
  const Sample: View := View.Gauge('CPU', 0.42, 130.0);
```

## Interaction and focus

Pass a fraction from zero to one and a nonnegative size in points.
The gauge shows the caption and percentage. It has no pointer action or keyboard focus.

[Source](../../../../../../src/fpas/std/ui/gui/charts/widgets.fpas) ·
[Native tests](../../../../../../tests/native/gui/chartchecks.fpas)
