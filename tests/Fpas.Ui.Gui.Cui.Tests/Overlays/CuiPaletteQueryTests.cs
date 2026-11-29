// [Documentation](../../../docs/ui/gui/overlays/command-palette.md)
using Fpas.Ui.Gui.Cui.Widgets.Overlays;

namespace Fpas.Ui.Gui.Cui.Tests.Overlays;

/// <summary>Checks the search text the native palette reports.</summary>
public sealed class CuiPaletteQueryTests
{
    /// <summary>Typed text comes back in the same frame, and a closed palette reports none.</summary>
    [GuiFact]
    public void PaletteReportsItsSearchText()
    {
        using var window = new CuiWindow("Palette query", 640, 480, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        CuiPaletteCommand[] commands = [new("Open project", null, null, null), new("Close window", null, null, null)];
        Assert.Equal("", Draw(open: true).Query);
        Assert.Equal("", Draw(open: true).Query);

        Assert.True(window.NextFrame());
        window.InputText("https://example.org/a");
        var typed = window.CommandPalette("palette", open: true, enabled: true, commands, "query", i => "command" + i);
        window.Present();
        Assert.Equal("https://example.org/a", typed.Query);
        Assert.Equal("https://example.org/a", Draw(open: true).Query);
        Assert.Equal("", Draw(open: false).Query);

        CuiPaletteResult Draw(bool open)
        {
            Assert.True(window.NextFrame());
            var result = window.CommandPalette("palette", open, enabled: true, commands, "query", i => "command" + i);
            window.Present();
            return result;
        }
    }
}
