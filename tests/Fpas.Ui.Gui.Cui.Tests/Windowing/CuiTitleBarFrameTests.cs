// [Documentation](../../../docs/ui/gui/app-chrome/title-bar.md)
using System.Runtime.InteropServices;

namespace Fpas.Ui.Gui.Cui.Tests.Windowing;

/// <summary>Checks the Windows frame of a window that draws its title bar through the binding.</summary>
public sealed partial class CuiTitleBarFrameTests
{
    private const int HtClient = 1, HtCaption = 2, HtMaxButton = 9, CaptionHeight = 4;
    private const uint NcHitTest = 0x0084, NcLeftDoubleClick = 0x00A3;

    /// <summary>
    /// Replaces the system caption: the bar's segments move the window, a double click maximizes and
    /// restores it, the maximize button is the snap layouts' target and a control in the bar stays content.
    /// </summary>
    [WindowsGuiFact]
    public void CustomTitleBarIsTheCaption()
    {
        using var window = new CuiWindow("Title bar frame", 560, 320, CuiRenderer.Software,
            continuous: true, customTitleBar: true);
        window.SetReducedMotion(true);
        var tool = Settle(window);
        nint handle = window.NativeWindow;
        Assert.True(GetWindowRect(handle, out var outer));
        Assert.Equal(outer.Top, Client(handle).Top);

        Assert.Equal(HtCaption, Hit(window, 70, 20));
        Assert.Equal(HtCaption, Hit(window, 300, 20));
        Assert.Equal(HtClient, Hit(window, tool.X + tool.Width / 2, tool.Y + tool.Height / 2));
        Assert.Equal(HtClient, Hit(window, 300, 80));
        Assert.True(FindsMaximizeButton(window));

        DoubleClickCaption(window, 300, 20);
        Assert.Equal(CuiWindowState.Maximized, window.State);
        DoubleClickCaption(window, 70, 20);
        Assert.Equal(CuiWindowState.Normal, window.State);
    }

    /// <summary>Keeps the system caption without the option; the same bar is then ordinary content.</summary>
    [WindowsGuiFact]
    public void SystemTitleBarStaysWithoutTheOption()
    {
        using var window = new CuiWindow("Title bar frame", 560, 320, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        Settle(window);
        nint handle = window.NativeWindow;
        Assert.True(GetWindowRect(handle, out var outer));
        Assert.True(Client(handle).Top - outer.Top >= GetSystemMetrics(CaptionHeight));
        Assert.Equal(HtClient, Hit(window, 300, 20));
        Assert.False(FindsMaximizeButton(window));
    }

    /// <summary>Switches an open window between the system caption and the drawn title bar.</summary>
    [WindowsGuiFact]
    public void TitleBarSwitchesAtRuntime()
    {
        using var window = new CuiWindow("Title bar switch", 560, 320, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        Settle(window);
        nint handle = window.NativeWindow;
        Assert.False(window.CustomTitleBar);

        Assert.True(window.SetCustomTitleBar(true));
        Settle(window);
        Assert.True(window.CustomTitleBar);
        Assert.True(GetWindowRect(handle, out var outer));
        Assert.Equal(outer.Top, Client(handle).Top);
        Assert.Equal(HtCaption, Hit(window, 300, 20));

        Assert.True(window.SetCustomTitleBar(false));
        Settle(window);
        Assert.False(window.CustomTitleBar);
        Assert.True(GetWindowRect(handle, out outer));
        Assert.True(Client(handle).Top - outer.Top >= GetSystemMetrics(CaptionHeight));
        Assert.Equal(HtClient, Hit(window, 300, 20));
    }

    /// <summary>Draws a segment over a 140-point sidebar and the main segment with a small control.</summary>
    private static CuiRectangle Draw(CuiWindow window)
    {
        Assert.True(window.NextFrame());
        window.BeginRow(0, 0);
        window.BeginColumn(0, 0);
        window.BeginTitleBar("side", null, null, border: true, windowButtons: false);
        window.EndTitleBar();
        window.EndColumn();
        window.SizeLast(true, 2, 140, 0, -1, 0, 0);
        window.BeginColumn(0, 0);
        window.BeginTitleBar("main", null, "Title bar test", border: true, windowButtons: true);
        window.Spacer();
        window.Button("Tool");
        var tool = window.LastRectangle;
        window.EndTitleBar();
        window.EndColumn();
        window.SizeLast(true, 1, 0, 0, -1, 1, 0);
        window.EndRow();
        window.Present();
        return tool;
    }

    private static CuiRectangle Settle(CuiWindow window)
    {
        var tool = default(CuiRectangle);
        for (int frame = 0; frame < 4; frame++) tool = Draw(window);
        return tool;
    }

    private static Rect Client(nint handle)
    {
        Assert.True(GetClientRect(handle, out var client));
        var corner = new Point(0, 0);
        Assert.True(ClientToScreen(handle, ref corner));
        return new Rect(corner.X, corner.Y, corner.X + client.Right, corner.Y + client.Bottom);
    }

    /// <summary>Converts a point in logical units to the screen.</summary>
    private static Point Screen(CuiWindow window, float x, float y)
    {
        var point = new Point((int)MathF.Round(x * window.DpiScale), (int)MathF.Round(y * window.DpiScale));
        Assert.True(ClientToScreen(window.NativeWindow, ref point));
        return point;
    }

    private static int Hit(CuiWindow window, float x, float y) => Hit(window.NativeWindow, Screen(window, x, y));

    private static int Hit(nint handle, Point at) => (int)SendMessage(handle, NcHitTest, 0, Pack(at));

    /// <summary>Searches the bar's row from the right edge as Windows does for snap layouts.</summary>
    private static bool FindsMaximizeButton(CuiWindow window)
    {
        var row = Screen(window, 0, 20);
        var client = Client(window.NativeWindow);
        for (int x = client.Right - 1; x >= client.Left; x--)
            if (Hit(window.NativeWindow, new Point(x, row.Y)) == HtMaxButton) return true;
        return false;
    }

    private static void DoubleClickCaption(CuiWindow window, float x, float y)
    {
        var at = Screen(window, x, y);
        Assert.Equal(HtCaption, Hit(window.NativeWindow, at));
        SendMessage(window.NativeWindow, NcLeftDoubleClick, HtCaption, Pack(at));
        Settle(window);
    }

    private static nint Pack(Point at) => (nint)(((at.Y & 0xFFFF) << 16) | (at.X & 0xFFFF));

    [StructLayout(LayoutKind.Sequential)]
    private record struct Point(int X, int Y);

    [StructLayout(LayoutKind.Sequential)]
    private record struct Rect(int Left, int Top, int Right, int Bottom);

    [LibraryImport("user32", EntryPoint = "SendMessageW")]
    private static partial nint SendMessage(nint window, uint message, nuint wParam, nint lParam);

    [LibraryImport("user32")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool GetWindowRect(nint window, out Rect rectangle);

    [LibraryImport("user32")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool GetClientRect(nint window, out Rect rectangle);

    [LibraryImport("user32")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool ClientToScreen(nint window, ref Point point);

    [LibraryImport("user32")]
    private static partial int GetSystemMetrics(int index);
}
