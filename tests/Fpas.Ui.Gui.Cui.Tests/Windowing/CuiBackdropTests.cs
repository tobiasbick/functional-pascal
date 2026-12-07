// [Documentation](../../../docs/ui/gui/app-chrome/window.md#backdrop)
namespace Fpas.Ui.Gui.Cui.Tests.Windowing;

/// <summary>Checks the material behind a native window.</summary>
public sealed class CuiBackdropTests
{
    /// <summary>Rejects an unknown material before creating or changing a window.</summary>
    [GuiFact]
    public void UnknownBackdropIsRejected()
    {
        Assert.Throws<ArgumentOutOfRangeException>(() => new CuiWindow("Backdrop", backdrop: (CuiWindowBackdrop)7));
        using var window = new CuiWindow("Backdrop", renderer: CuiRenderer.Software, continuous: true);
        Assert.Throws<ArgumentOutOfRangeException>(() => window.SetBackdrop((CuiWindowBackdrop)(-1)));
        Assert.Equal(CuiWindowBackdrop.None, window.Backdrop);
    }

    /// <summary>Keeps the creation opacity until the application changes it.</summary>
    [GuiFact]
    public void OpacityIsKeptAndChanged()
    {
        using var window = new CuiWindow("Backdrop opacity", renderer: CuiRenderer.Software, continuous: true,
            backdrop: CuiWindowBackdrop.None, backdropOpacity: 200);
        Assert.Equal(CuiWindowBackdrop.None, window.Backdrop);
        Assert.Equal(200, window.BackdropOpacity);
        window.BackdropOpacity = 40;
        Assert.Equal(40, window.BackdropOpacity);
        Assert.True(window.SetBackdrop(CuiWindowBackdrop.None));
    }

    /// <summary>A Windows window prepared at creation switches to a translucent background and back.</summary>
    [WindowsGuiFact]
    public void WindowsAppliesATranslucentBackground()
    {
        using var window = new CuiWindow("Backdrop switch", renderer: CuiRenderer.Software, continuous: true,
            backdrop: CuiWindowBackdrop.None, backdropOpacity: 128);
        Draw();
        Assert.True(window.SetBackdrop(CuiWindowBackdrop.Translucent));
        Draw();
        Assert.Equal(CuiWindowBackdrop.Translucent, window.Backdrop);
        Assert.True(window.SetBackdrop(CuiWindowBackdrop.None));
        Draw();
        Assert.Equal(CuiWindowBackdrop.None, window.Backdrop);

        void Draw()
        {
            Assert.True(window.NextFrame());
            window.Text("Backdrop");
            window.Present();
        }
    }
}
