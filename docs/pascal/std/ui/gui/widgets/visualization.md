# Visualization

Inspect chart data.

![More charts](../images/visualization.png)

## Example

[View context](../README.md#example-context) · [Plot settings](../visualization.md)

```pascal fragment=gui-view
  const Sample: View := View.Visualization(
    Charts.Figure(
      Id := 'traffic',
      Plot := Charts.Plot.Heatmap(
        Charts.Matrix(Rows := 2, Columns := 2, Values := [2.0, 5.0, 3.0, 8.0])
      )
    )
  );
```

## Interaction and focus

Point to a heatmap cell to see its value. Click a cell to send its index to the optional handler.
On a price chart, drag to pan and use the wheel to zoom. Click to give the chart focus.
Use Left and Right to move the crosshair. Home and End select the first and last candles.

[Source](../../../../../../src/fpas/std/ui/gui/charts/visualization/widgets.fpas)
