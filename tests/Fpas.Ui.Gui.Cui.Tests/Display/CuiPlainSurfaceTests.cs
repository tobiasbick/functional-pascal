// [Documentation](../../../docs/ui/widgets.md#plain-surfaces)
using Fpas.Tests.Support;
using Fpas.Ui.Gui.Cui.Widgets.Collections;
using Fpas.Ui.Gui.Cui.Widgets.Developer;
using Fpas.Ui.Gui.Cui.Widgets.Editors;
using Fpas.Ui.Gui.Cui.Widgets.Planning;

namespace Fpas.Ui.Gui.Cui.Tests.Display;

/// <summary>Checks that the plain option removes a widget's own surface.</summary>
public sealed class CuiPlainSurfaceTests
{
    private const int Width = 480, Height = 300;

    /// <summary>A plain widget paints differently from its framed form and the same on each frame.</summary>
    /// <param name="widget">Widget to draw.</param>
    [GuiTheory]
    [InlineData("table")]
    [InlineData("json")]
    [InlineData("week")]
    [InlineData("gantt")]
    [InlineData("nodes")]
    [InlineData("graph")]
    [InlineData("coverage")]
    public void PlainOmitsTheSurface(string widget)
    {
        using var directory = new TemporaryDirectory();
        using var window = new CuiWindow("Plain " + widget, Width, Height, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        uint[] framed = Draw(false);
        uint[] plain = Draw(true);
        Assert.NotEqual(framed, plain);
        Assert.Equal(plain, Draw(true));

        uint[] Draw(bool flat)
        {
            for (int frame = 0; frame < 2; frame++)
            {
                Assert.True(window.NextFrame());
                window.MovePointer(-1, -1);
                window.BeginColumn(8, 0);
                Widget(window, widget, flat);
                window.EndColumn();
                window.Present();
            }
            string path = directory.File("plain.png");
            window.CapturePng(path);
            return PngAssertions.ReadPixels(path, Width, Height);
        }
    }

    private static void Widget(CuiWindow window, string widget, bool plain)
    {
        int day = new DateOnly(2026, 12, 7).DayNumber;
        switch (widget)
        {
            case "table":
                window.BeginTable("table", [new("Name", 1, 1, 0, false)], 0, 0, false, false, false, true, -1, false,
                    -1, null, plain: plain);
                window.BeginTableRow("ada", false, true, false, false);
                window.TableCell("Ada");
                window.EndTableRow();
                window.EndTable();
                break;
            case "json":
                window.JsonView("json", """{"name": "Ada"}""", 0, 0, true, plain: plain);
                break;
            case "week":
                window.WeekCalendar("week", day, [new("Review", null, 0, 9, 10, 0)], 8, 12, 0, 2, 220,
                    plain ? 4 : 0, -1, null);
                break;
            case "gantt":
                window.Gantt("gantt", day, 10, [new("Build", null, 0, 3, .5f, 0, -1, false, 0)], 0, 0, 0, 2, 160,
                    plain ? 4 : 0, -1, null);
                break;
            case "nodes":
                window.BeginNodeEditor("nodes", new CuiNodeView(0, 0, 1), 1, 0, 2, 200, .25f, 4, plain ? 8 : 0);
                window.EndNodeEditor();
                break;
            case "graph":
                window.DependencyGraph("graph", [new("App", null, 0), new("Core", null, 0)], [new(0, 1)], null, 200,
                    false, 1, 0, true, Plain: plain);
                break;
            case "coverage":
                window.Coverage("coverage", [new("src/app.c", 10, 6, 0, 0, 2, 1)], 0, 50, 80, 1, 0, true, Plain: plain);
                break;
            default:
                throw new ArgumentOutOfRangeException(nameof(widget));
        }
    }
}
