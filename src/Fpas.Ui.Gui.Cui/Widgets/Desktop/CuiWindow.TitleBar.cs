// [Documentation](../../../../docs/ui/gui/app-chrome/title-bar.md)
using Fpas.Ui.Gui.Cui.Interop;

namespace Fpas.Ui.Gui.Cui;

public sealed partial class CuiWindow
{
    /// <summary>Opens CUI's title bar, closed by <see cref="EndTitleBar"/> after the app's controls.</summary>
    /// <param name="id">Stable bar identity; each segment of one frame has its own.</param>
    /// <param name="icon">Optional glyph before the title, in the accent color.</param>
    /// <param name="title">Optional app or document name.</param>
    /// <param name="border">Whether to draw the hairline under the bar.</param>
    /// <param name="windowButtons">Whether this segment shows the window buttons of a custom title bar.</param>
    public void BeginTitleBar(string id, string? icon, string? title, bool border, bool windowButtons)
    {
        CheckFrame();
        if (icon is not null) Utf8.Validate(icon, nameof(icon));
        if (title is not null) Utf8.Validate(title, nameof(title));
        int node = NativeMethods.TitleBarBegin(context, Stable(id), icon, title, (border ? 0 : 1) | (windowButtons ? 0 : 2));
        layouts.Add(new(Layout.TitleBar, node));
    }

    /// <summary>Closes the innermost title bar and makes it the last widget for tracking.</summary>
    public void EndTitleBar()
    {
        var scope = RequireLayout(Layout.TitleBar);
        NativeMethods.TitleBarEnd(context, scope.Node);
        layouts.RemoveAt(layouts.Count - 1);
    }
}
