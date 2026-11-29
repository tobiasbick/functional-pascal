// [Documentation](../../../../docs/ui/gui/canvas-and-bars/board.md)
using System.Runtime.InteropServices;
using Fpas.Ui.Gui.Cui.Interop;
using Fpas.Ui.Gui.Cui.Widgets.Canvas;
using Fpas.Ui.Gui.Cui.Widgets.Charts;
using Fpas.Ui.Gui.Cui.Widgets.Editors;
using Fpas.Ui.Gui.Cui.Widgets.Overlays;

namespace Fpas.Ui.Gui.Cui;

public sealed partial class CuiWindow
{
    /// <summary>Opens a board, a canvas of items joined by lines. Read its events, draw its items and lines, then call <see cref="EndBoard"/>.</summary>
    /// <param name="id">Stable board identity.</param>
    /// <param name="view">Current pan and zoom.</param>
    /// <param name="widthKind">Encoded width kind.</param>
    /// <param name="width">Logical width or percentage.</param>
    /// <param name="heightKind">Encoded height kind.</param>
    /// <param name="height">Logical height or percentage.</param>
    /// <param name="minimumZoom">Smallest zoom, or zero for 0.1.</param>
    /// <param name="maximumZoom">Largest zoom, or zero for 4.</param>
    /// <param name="snap">Grid step moved and resized items land on, or zero.</param>
    /// <param name="flags">1 enabled, 2 hide grid, 4 minimap, 8 dragging selects, 16 read-only, 32 no connection handles.</param>
    /// <returns>Whether the board was built; boards do not nest.</returns>
    public bool BeginBoard(string id, CuiNodeView view, int widthKind, float width, int heightKind, float height,
        float minimumZoom, float maximumZoom, float snap, int flags)
    {
        CheckFrame();
        CheckExtent(widthKind, width, nameof(width));
        CheckExtent(heightKind, height, nameof(height));
        if (!float.IsFinite(view.X) || !float.IsFinite(view.Y) || !float.IsFinite(view.Zoom) || view.Zoom <= 0)
            throw new ArgumentOutOfRangeException(nameof(view));
        if (!float.IsFinite(minimumZoom) || minimumZoom < 0 || !float.IsFinite(maximumZoom) || maximumZoom < 0 ||
            !float.IsFinite(snap) || snap < 0)
            throw new ArgumentOutOfRangeException(nameof(snap));
        if (NativeMethods.BoardBegin(context, Stable(id), view, widthKind, width, heightKind, height,
                minimumZoom, maximumZoom, snap, flags, out nint handle) == 0)
            return false;
        layouts.Add(new(Layout.Board, Data: handle));
        return true;
    }

    /// <summary>Reads the next report of one kind; call it right after <see cref="BeginBoard"/>.</summary>
    /// <param name="kind">The kind of report.</param>
    /// <param name="value">The report, when there is one.</param>
    /// <returns>Whether a report was read.</returns>
    public bool BoardEvent(CuiBoardEventKind kind, out CuiBoardEvent value)
    {
        RequireLayout(Layout.Board);
        bool found = NativeMethods.BoardEvent(context, (int)kind, out int first, out int second,
            out float x, out float y, out nint text) != 0;
        value = new(first, second, x, y, Marshal.PtrToStringUTF8(text));
        return found;
    }

    /// <summary>Opens an item, moved and resized in place by the board.</summary>
    /// <param name="item">Stable item ID within the board.</param>
    /// <param name="rect">Rectangle in canvas points, updated when the item moves or is resized.</param>
    /// <param name="options">Appearance and constraints.</param>
    /// <returns>Whether the item is in view; build its content then and call <see cref="EndBoardItem"/>.</returns>
    public unsafe bool BeginBoardItem(int item, ref CuiBoardRect rect, CuiBoardItemOptions options)
    {
        RequireLayout(Layout.Board);
        ArgumentNullException.ThrowIfNull(options);
        if (!float.IsFinite(rect.X) || !float.IsFinite(rect.Y) || !float.IsFinite(rect.Width) || rect.Width < 0 ||
            !float.IsFinite(rect.Height) || rect.Height < 0)
            throw new ArgumentOutOfRangeException(nameof(rect));
        if (options.Tone is < 0 or > 8) throw new ArgumentOutOfRangeException(nameof(options));
        CheckBoardColor(options.Fill); CheckBoardColor(options.Border);
        foreach (float value in (ReadOnlySpan<float>)[options.BorderWidth, options.Radius, options.Padding,
                     options.MinimumWidth, options.MinimumHeight])
            if (!float.IsFinite(value)) throw new ArgumentOutOfRangeException(nameof(options));
        var native = new NativeBoardItem
        {
            Tone = options.Tone, FillPalette = options.Fill.Palette, FillRgba = options.Fill.Rgba,
            BorderPalette = options.Border.Palette, BorderRgba = options.Border.Rgba,
            BorderWidth = options.BorderWidth, Radius = options.Radius, Pad = options.Padding,
            MinWidth = options.MinimumWidth, MinHeight = options.MinimumHeight,
            Flags = (options.FixedSize ? 1 : 0) | (options.Locked ? 2 : 0)
        };
        float* bounds = stackalloc float[4] { rect.X, rect.Y, rect.Width, rect.Height };
        bool visible = NativeMethods.BoardItemBegin(context, item, bounds, native) != 0;
        rect = new(bounds[0], bounds[1], bounds[2], bounds[3]);
        if (visible) layouts.Add(new(Layout.BoardItem));
        return visible;
    }

    /// <summary>Closes the item opened by a visible <see cref="BeginBoardItem"/>.</summary>
    public void EndBoardItem()
    {
        RequireLayout(Layout.BoardItem);
        NativeMethods.BoardItemEnd(context);
        layouts.RemoveAt(layouts.Count - 1);
    }

    /// <summary>Reads whether an item is selected, inside the board.</summary>
    /// <param name="item">Stable item ID.</param>
    /// <returns>Whether the board's selection holds the item.</returns>
    public bool IsBoardItemSelected(int item)
    {
        RequireLayout(Layout.Board);
        return NativeMethods.BoardSelected(context, item) != 0;
    }

    /// <summary>Draws a line between two items, under them.</summary>
    /// <param name="id">Stable line ID within the board.</param>
    /// <param name="from">The item the line leaves.</param>
    /// <param name="to">The item the line enters.</param>
    /// <param name="options">Path, dash, caps, label and color.</param>
    /// <returns>Whether the line is selected.</returns>
    public bool BoardLink(int id, int from, int to, CuiBoardLinkOptions options)
    {
        RequireLayout(Layout.Board);
        ArgumentNullException.ThrowIfNull(options);
        if (options.Path is < 0 or > 2 || options.Dash is < 0 or > 2 || options.StartCap is < 0 or > 2 ||
            options.EndCap is < 0 or > 2 || options.Tone is < 0 or > 8 || !float.IsFinite(options.Width) || options.Width < 0)
            throw new ArgumentOutOfRangeException(nameof(options));
        CheckBoardColor(options.Color);
        if (options.Label is not null) Utf8.Validate(options.Label, nameof(options));
        if (options.EditableLabel &&
            (options.MaxLabelUtf8Bytes is < 1 or > 255 ||
             Utf8.Encoding.GetByteCount(options.Label ?? "") > options.MaxLabelUtf8Bytes))
            throw new ArgumentOutOfRangeException(nameof(options), "The editable label exceeds its UTF-8 capacity.");
        nint label = options.Label is null ? 0 : Marshal.StringToCoTaskMemUTF8(options.Label);
        try
        {
            var native = new NativeBoardLink
            {
                Path = options.Path, Dash = options.Dash, StartCap = options.StartCap, EndCap = options.EndCap,
                Tone = options.Tone, ColorPalette = options.Color.Palette, ColorRgba = options.Color.Rgba,
                Editable = options.EditableLabel ? 1 : 0, Width = options.Width,
                MaxLabelUtf8Bytes = options.MaxLabelUtf8Bytes, Label = label
            };
            return NativeMethods.BoardLink(context, id, from, to, native) != 0;
        }
        finally
        {
            if (label != 0) Marshal.FreeCoTaskMem(label);
        }
    }

    /// <summary>Closes the board and returns its view.</summary>
    /// <returns>The pan and zoom after this frame's input.</returns>
    public CuiNodeView EndBoard()
    {
        var scope = RequireLayout(Layout.Board);
        NativeMethods.BoardEnd(context, (nint)scope.Data!, out var view);
        layouts.RemoveAt(layouts.Count - 1);
        return view;
    }

    /// <summary>Offers a board's context menu after <see cref="EndBoard"/>; call it in every frame that offers one.</summary>
    /// <param name="id">The identity passed to <see cref="BeginBoard"/>.</param>
    /// <param name="enabled">Whether the menu may open and accept input. False closes an open menu.</param>
    /// <param name="target">What the open menu is for.</param>
    /// <returns>Whether the menu is open. Always close the scope with <see cref="EndBoardMenu"/>.</returns>
    public bool BeginBoardMenu(string id, bool enabled, out CuiBoardTarget target)
    {
        CheckFrame();
        ArgumentException.ThrowIfNullOrEmpty(id);
        bool visible = NativeMethods.BoardMenuBegin(context, Stable(id), enabled ? 1 : 0, out int item, out int line,
            out float x, out float y, out uint popup, out int anchor) != 0;
        target = new(item, line, x, y);
        layouts.Add(new(Layout.BoardMenu, anchor, (id, popup, visible)));
        return visible;
    }

    /// <summary>Fills the open board menu and closes its scope.</summary>
    /// <param name="entries">Commands, labels and separators; ignored while the menu is closed.</param>
    /// <param name="trackingIds">The menu, measured by its board, followed by one identity per entry, or null.</param>
    /// <returns>The chosen entry, visibility and highlight.</returns>
    public unsafe CuiMenuResult EndBoardMenu(CuiMenuEntry[] entries, string[]? trackingIds)
    {
        var scope = RequireLayout(Layout.BoardMenu);
        var (id, popup, visible) = ((string, uint, bool))scope.Data!;
        var (keys, labels, icons, shortcuts, rowOptions) = PackMenuEntries(entries, trackingIds);
        int[] nodes = new int[entries.Length + 1];
        int choice, open, highlighted;
        uint owner;
        fixed (NativeMenuRow* rows = rowOptions)
        fixed (int* parts = nodes)
            choice = NativeMethods.BoardMenuEnd(context, popup, scope.Node, visible ? 1 : 0, keys, labels, icons, shortcuts,
                rows, entries.Length, parts, out open, out highlighted, out owner);
        layouts.RemoveAt(layouts.Count - 1);
        TrackModal(id + "/menu", owner);
        if (trackingIds is not null)
            for (int i = 0; i < nodes.Length; i++)
                if (nodes[i] >= 0)
                {
                    if (i == 0) trackedNodes.Add(trackingIds[i], nodes[i]);
                    else TrackControl(trackingIds[i], nodes[i]);
                }
        return new CuiMenuResult(choice, open != 0, highlighted);
    }

    private static void CheckBoardColor(CuiChartColor color)
    {
        // Board colors come from the theme or RGBA; series slots belong to charts.
        if (!color.IsValid || color.Palette > 0) throw new ArgumentOutOfRangeException(nameof(color));
    }
}
