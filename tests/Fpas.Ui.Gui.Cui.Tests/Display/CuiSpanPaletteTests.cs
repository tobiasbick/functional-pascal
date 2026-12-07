// [Documentation](../../../docs/ui/gui/editing-tools/flame-graph.md#span-colors)
using Fpas.Tests.Support;
using Fpas.Ui.Gui.Cui.Widgets.Charts;
using Fpas.Ui.Gui.Cui.Widgets.Developer;
using Fpas.Ui.Gui.Cui.Widgets.Editors;

namespace Fpas.Ui.Gui.Cui.Tests.Display;

/// <summary>Checks the span colors of the flame graph and the trace viewer.</summary>
public sealed class CuiSpanPaletteTests
{
    private const int Width = 480, Height = 260;
    private static readonly CuiChartColor Red = new(-1, 0xFF2020E0), Blue = new(-1, 0xFFE02020);

    /// <summary>A palette recolors the spans, and an automatic entry is rejected.</summary>
    /// <param name="trace">Whether to draw the trace viewer instead of the flame graph.</param>
    [GuiTheory]
    [InlineData(false)]
    [InlineData(true)]
    public void PaletteColorsTheSpans(bool trace)
    {
        using var directory = new TemporaryDirectory();
        using var window = new CuiWindow("Span palette", Width, Height, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        uint[] series = Draw(null);
        Assert.Equal(series, Draw([]));
        uint[] red = Draw([Red]);
        Assert.NotEqual(series, red);
        Assert.Equal(red, Draw([Red]));
        Assert.NotEqual(red, Draw([Blue]));
        Assert.Throws<ArgumentOutOfRangeException>(() =>
        {
            Assert.True(window.NextFrame());
            try { Widget([Red, default]); }
            finally { window.Present(); }
        });

        uint[] Draw(CuiChartColor[]? colors)
        {
            for (int frame = 0; frame < 2; frame++)
            {
                Assert.True(window.NextFrame());
                window.MovePointer(-1, -1);
                window.BeginColumn(8, 0);
                Widget(colors);
                window.EndColumn();
                window.Present();
            }
            string path = directory.File("palette.png");
            window.CapturePng(path);
            return PngAssertions.ReadPixels(path, Width, Height);
        }

        void Widget(CuiChartColor[]? colors)
        {
            if (trace)
                window.TraceViewer("trace", [new("Main", false)], [new("Load", 0, 4, 0, 0, 1), new("Parse", 1, 3, 0, 1, 2)],
                    [], 0, 5, 0, 0, 0, -1, 200, 26, 1, 0, true, Colors: colors);
            else
                window.FlameGraph("flame", [new("root", 0, 10, 0, 1), new("child", 2, 6, 1, 2)], new(0, 10, 0, -1),
                    .01, 200, 22, 1, 0, 1, colors);
        }
    }
}
