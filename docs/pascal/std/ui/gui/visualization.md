# More charts

Import `Std.Ui.Gui.Charts` as `Charts`. Pass a `Charts.Figure` to
[Visualization](widgets/visualization.md). Keep its `Id` stable between frames.
Choose a `Charts.Plot` and supply the corresponding record. Use finite numbers.
For simple series, give each `Mark` a label, a nonnegative value and an optional color.

## Metric cards

Use `Charts.Plot.MetricCard` with a `Charts.Metric`. Set `Label` and `Value` to display strings.
A nonzero `Delta` shows a trend arrow and percentage. `DeltaLabel` replaces the percentage.
Set `LowerIsBetter` for a duration or error count. Supply at least two finite values in `Spark` for a sparkline.
Use `Icon`, `Width` and `Color` to set the glyph, card width and value color. The card sends no hit event.

## Plot data

| Plot | Record | Data |
| --- | --- | --- |
| MetricCard | Metric | Show a formatted value and an optional trend. |
| Heatmap | Matrix | Supply one value per cell in row order. Match optional labels to the row and column counts. |
| CalendarHeatmap | Calendar | Set the first date and supply one value per day. |
| Treemap | Tree | Supply marks for the tiles. Set `Selected` to control the selection. |
| Radar | Web | Supply at least three axes and one value per axis in each series. |
| Funnel | Stages | List marks in stage order. |
| SplitBar | Split | Supply the parts of a total as marks. |
| Waffle | Squares | Supply marks for each category. |
| Sankey | Flow | Give each link a source index, a target index and a value. Both indices refer to the node list. |
| BarList | Ranking | Give each row a stable label. Set `KeepOrder` to preserve the input order. |
| ActivityRings | Rings | Supply a fraction of a turn per mark. Values above one continue around the ring. |
| Scatter | ScatterPlot | Supply points for each cloud. Leave sizes empty or give one size per point. |
| RadialGauge | Dial | Set a value and a range. Add bands, ticks or a target as needed. |
| Candlestick | Prices | Supply candles in time order. Give each of up to four overlays one value per candle. |

## Input

The [browser adapter](../../../program-structure/compiler/web-widgets.md#operate-specialized-controls) exposes data labels and values.
If the chart accepts a hit callback, the adapter also exposes actions for selectable data.

Set `Hit` to map a zero-based CUI index to a message. Leave it empty for native feedback alone.
Heatmap cells use row order. Radar reports the axis. The bar list reports the input row,
even when the chart sorts the rows. Scatter counts points across all series in input order.
A Sankey node uses its input index. A link uses the node count plus its input index.
The gauge only displays a value. The price chart reports the candle under the crosshair
while the pointer or keyboard controls it. The same index can repeat across frames.

[Chart types](../../../../../src/fpas/std/ui/gui/charts.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/charts/visualization/widgets.fpas) ·
[Series](../../../../../src/fpas/std/ui/gui/charts/visualization/series.fpas) ·
[CUI bindings](../../../../../src/fpas/std/ui/gui/charts/visualization/native.fpas) ·
[Interaction tests](../../../../../tests/native/gui/vizchecks.fpas)
