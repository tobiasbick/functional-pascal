// [Documentation](../../../docs/ui/gui/overview/metric.md)
using Fpas.Tests.Support;
using Fpas.Ui.Gui.Cui.Widgets.Charts;

namespace Fpas.Ui.Gui.Cui.Tests.Display;

/// <summary>Checks the metric's value color, the JSON viewer's selection and the title bar.</summary>
public sealed class CuiPinAdditionsTests
{
    /// <summary>A theme color changes the value's pixels; the automatic color keeps the text color.</summary>
    [GuiFact]
    public void MetricColorsItsValue()
    {
        using var directory = new TemporaryDirectory();
        const int width = 360, height = 200;
        using var window = new CuiWindow("Metric color", width, height, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        uint[] plain = Draw(default);
        Assert.Equal(plain, Draw(default));
        Assert.NotEqual(plain, Draw(CuiChartColor.Theme(4)));
        Assert.Throws<ArgumentOutOfRangeException>(() =>
        {
            Assert.True(window.NextFrame());
            try { window.Metric("Bad", "1", 0, "", [], "", 2, 300, false, new CuiChartColor(99)); }
            finally { window.Present(); }
        });

        uint[] Draw(CuiChartColor color)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(-1, -1);
            window.BeginColumn();
            window.Metric("Failing checks", "3", 0, "", [], "", 2, 300, false, color);
            window.EndColumn();
            window.Present();
            string path = directory.File("metric.png");
            window.CapturePng(path);
            return PngAssertions.ReadPixels(path, width, height);
        }
    }

    /// <summary>A click on a row selects its value and reports its path and text once.</summary>
    [GuiFact]
    public void JsonViewReportsTheSelectedValue()
    {
        using var window = new CuiWindow("JSON selection", 480, 320, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        const string json = """{"name": "Ada", "age": 36}""";
        Assert.Null(Draw(-1, -1, false).Path);
        var view = window.GetControlRectangle("json");
        var seen = new HashSet<(string?, string?)>();
        for (float y = view.Y + 2; y < view.Y + Math.Min(view.Height, 90); y += 4)
        {
            Draw(view.X + 40, y, false);
            Draw(view.X + 40, y, true);
            var released = Draw(view.X + 40, y, false);
            var after = Draw(view.X + 40, y, false);
            Assert.False(after.Changed);
            if (released.Path is not null) seen.Add((released.Path, released.Value));
        }
        Assert.Contains(("name", "Ada"), seen);
        Assert.Contains(("age", "36"), seen);

        Widgets.Developer.CuiJsonViewResult Draw(float x, float y, bool down)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(x, y);
            window.SetLeftButton(down);
            window.BeginColumn();
            var result = window.JsonView("json", json, 0, 0, true);
            window.TrackLastControl("json");
            window.EndColumn();
            window.Present();
            return result;
        }
    }

    /// <summary>The title bar is 40 points high and closes its scope.</summary>
    [GuiFact]
    public void TitleBarHasItsNativeHeight()
    {
        using var window = new CuiWindow("Title bar", 480, 240, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        for (int frame = 0; frame < 2; frame++)
        {
            Assert.True(window.NextFrame());
            window.BeginColumn();
            window.BeginTitleBar("bar", "", "Notes", border: true, windowButtons: true);
            window.Button("Settings");
            window.EndTitleBar();
            window.TrackLastControl("bar");
            window.EndColumn();
            window.Present();
        }
        Assert.Equal(40f, window.GetControlRectangle("bar").Height);
        Assert.True(window.NextFrame());
        Assert.Throws<InvalidOperationException>(() => window.EndTitleBar());
        window.Present();
    }
}
