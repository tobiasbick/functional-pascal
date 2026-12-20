# Charts

Import `Std.Ui.Gui.Charts` as `Charts`. Use the [view context](README.md#example-context).
Keep each chart ID stable across frames. Use finite values and nonnegative sizes.

See [More charts](visualization.md) for metric cards, heatmaps, flow diagrams, gauges and price charts.

## Series

Give [LineChart](widgets/linechart.md) and [BarChart](widgets/barchart.md) at least one
`Charts.Series`. Give each series the same positive number of points. Set `Color` to override
the palette. Leave `Style.Labels` empty or supply one label per point.
Use `Style.Stacked` for cumulative values. Set `Area`, `Smooth` and `Dither` for lines.
Choose `Whole`, `Thousands`, `DollarsThousands` or `Percent` from `Charts.ValueFormat`.
Supply the values in the displayed units. The suffix does not rescale them.

## Shares and levels

Use [DonutChart](widgets/donutchart.md) for named shares.
Use [PatternMeter](widgets/patternmeter.md) for amounts and remaining capacity.
Set `MeterStyle.Total` to zero to use the sum. CUI keeps the total at least as large as the sum.
Use [Gauge](widgets/gauge.md) for one fraction.

[Types](../../../../../src/fpas/std/ui/gui/charts.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/charts/native.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/charts/widgets.fpas) ·
[Focus and validation tests](../../../../../tests/native/gui/chartchecks.fpas)
