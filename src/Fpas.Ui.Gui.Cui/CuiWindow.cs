// [Documentation](../../docs/ui/gui/cui.md#window-ownership-and-frames)
using System.Runtime.InteropServices;
using System.Runtime.ExceptionServices;
using Fpas.Ui.Gui.Cui.Interop;

namespace Fpas.Ui.Gui.Cui;

/// <summary>Owns a low-level CUI window on its creating UI thread and accepts wake requests from workers.</summary>
public sealed partial class CuiWindow : IDisposable
{
    [ThreadStatic]
    private static bool openGlWindow;

    private enum Layout
    {
        Column, Row, Scroll, Sheet, Group, ButtonGroup, Popover, HoverCard, Dialog, Card, ActionFooter,
        Accordion, ExpandableCard, SwipeItem, Tree, VirtualList, VirtualRow, Reorder, ReorderItem,
        Table, TableRow, DataGrid, TreeTable, Spotlight, Kanban, KanbanColumn, KanbanCard, SkeletonGroup,
        Carousel, CarouselSlide, CardStack, CardStackItem, Reasoning, Toolbar, NodeEditor, Veil, FocusScope,
        TreeTableMenu, SplitFirst, SplitSecond, TitleBar, Board, BoardItem, BoardMenu
    }
    private readonly record struct LayoutScope(Layout Kind, int Node = -1, object? Data = null);

    private readonly int ownerThread = Environment.CurrentManagedThreadId;
    private readonly nint context;
    private readonly bool usesOpenGl;
    private readonly Lock wakeLock = new();
    private readonly List<LayoutScope> layouts = new();
    private nint app;
    private nint wakeTarget;
    private bool inFrame;
    private bool hasPresentedFrame;

    /// <summary>Creates a native window for a host adapter.</summary>
    /// <param name="title">UTF-8-compatible title, copied by the native application.</param>
    /// <param name="width">Positive logical width.</param>
    /// <param name="height">Positive logical height.</param>
    /// <param name="renderer">Requested rendering backend.</param>
    /// <param name="continuous">Whether to request frames while idle.</param>
    /// <param name="placement">
    /// A saved placement to open at, whose size replaces <paramref name="width"/> and <paramref name="height"/>;
    /// null lets the system choose the place.
    /// </param>
    /// <param name="minimumWidth">Minimum logical width, zero for CUI's default.</param>
    /// <param name="minimumHeight">Minimum logical height, zero for CUI's default.</param>
    /// <param name="fixedSize">Whether the native window is nonresizable.</param>
    /// <param name="appId">Linux desktop identity; empty uses CUI's default.</param>
    /// <param name="noVsync">Whether OpenGL presents without waiting for vertical sync.</param>
    /// <param name="hidden">Whether to create the window without showing it.</param>
    /// <param name="readingDirection">Inherit, left-to-right, right-to-left, or automatic, in native order.</param>
    /// <param name="customTitleBar">On Windows, remove the system caption so the app draws <see cref="BeginTitleBar"/>; other platforms keep theirs.</param>
    /// <param name="backdrop">
    /// The material requested before the window is shown; null creates an ordinary window. Any value, including
    /// <see cref="CuiWindowBackdrop.None"/>, prepares a Windows window for later backdrop changes.
    /// </param>
    /// <param name="backdropOpacity">Opacity of the translucent background, from 0 (transparent) to 255 (opaque).</param>
    public CuiWindow(string title, int width = 640, int height = 480,
        CuiRenderer renderer = CuiRenderer.Auto, bool continuous = false, CuiWindowPlacement? placement = null,
        int minimumWidth = 0, int minimumHeight = 0, bool fixedSize = false, string appId = "",
        bool noVsync = false, bool hidden = false, int readingDirection = 0, bool customTitleBar = false,
        CuiWindowBackdrop? backdrop = null, byte backdropOpacity = 0)
    {
        Utf8.Validate(title, nameof(title));
        Utf8.Validate(appId, nameof(appId));
        ArgumentOutOfRangeException.ThrowIfNegative(minimumWidth);
        ArgumentOutOfRangeException.ThrowIfNegative(minimumHeight);
        if (placement is { } saved)
        {
            if (!Enum.IsDefined(saved.State)) throw new ArgumentOutOfRangeException(nameof(placement));
            (width, height) = (saved.Width, saved.Height);
        }
        ArgumentOutOfRangeException.ThrowIfLessThan(width, 1);
        ArgumentOutOfRangeException.ThrowIfLessThan(height, 1);
        if (!Enum.IsDefined(renderer)) throw new ArgumentOutOfRangeException(nameof(renderer));
        if (readingDirection is < 0 or > 3) throw new ArgumentOutOfRangeException(nameof(readingDirection));
        if (backdrop is { } material && !Enum.IsDefined(material)) throw new ArgumentOutOfRangeException(nameof(backdrop));
        // CUI leaves the window's OpenGL context current on the creating thread.
        if (openGlWindow)
        {
            if (renderer == CuiRenderer.OpenGl)
                throw new InvalidOperationException("A CUI OpenGL window already owns this thread's OpenGL context.");
            renderer = CuiRenderer.Software;
        }
        var at = placement.GetValueOrDefault();
        app = NativeMethods.Create(title, width, height, (int)renderer, continuous ? 1 : 0,
            placement.HasValue ? 1 : 0, at.X, at.Y, at.HasPosition ? 1 : 0,
            at.State == CuiWindowState.Maximized ? 1 : 0,
            minimumWidth, minimumHeight, fixedSize ? 1 : 0, Optional(appId), noVsync ? 1 : 0, hidden ? 1 : 0,
            readingDirection, customTitleBar ? 1 : 0, backdrop.HasValue ? (int)backdrop.Value : -1, backdropOpacity);
        if (app == 0) throw new InvalidOperationException("CUI could not create a window. Check the native display connection.");
        wakeTarget = NativeMethods.OpenWakeTarget(app);
        if (wakeTarget == 0)
        {
            NativeMethods.Destroy(app);
            throw new InvalidOperationException("CUI could not open the window's platform wake target.");
        }
        context = NativeMethods.Context(app);
        usesOpenGl = NativeMethods.IsSoftware(app) == 0;
        if (usesOpenGl) openGlWindow = true;
    }

    /// <summary>Gets the actual native window backend.</summary>
    public string Backend { get { CheckOpen(); return Marshal.PtrToStringUTF8(NativeMethods.Backend(app)) ?? "unknown"; } }

    /// <summary>Reports the selected renderer, including fallback from OpenGL.</summary>
    public bool IsSoftware { get { CheckOpen(); return NativeMethods.IsSoftware(app) != 0; } }

    /// <summary>Gets the logical size most recently observed by the native event loop.</summary>
    public CuiSize Size { get { CheckOpen(); return NativeMethods.Size(app); } }

    /// <summary>Gets the drawable size in logical points stored in the CUI context.</summary>
    /// <remarks>The native frame pump refreshes this value when it begins each frame.</remarks>
    public CuiSize ViewportSize { get { CheckOpen(); return NativeMethods.ViewportSize(context); } }

    /// <summary>Gets the drawable pixels per logical unit at the last viewport update.</summary>
    public float DpiScale { get { CheckOpen(); return NativeMethods.DpiScale(context); } }

    /// <summary>Gets the current window focus state observed by CUI.</summary>
    public bool IsFocused { get { CheckOpen(); return NativeMethods.WindowFocused(context) != 0; } }

    /// <summary>Gets whether files are being dragged over the window. Requires platform drag hover support.</summary>
    public bool FileDragActive { get { CheckOpen(); return NativeMethods.FileDragActive(context) != 0; } }

    /// <summary>Gets the unclaimed file count in the open frame or the last presented frame.</summary>
    public int DroppedFileCount
    {
        get { CheckOpen(); return inFrame ? NativeMethods.DroppedFileCount(context) : lastDroppedFileCount; }
    }

    private int lastDroppedFileCount;

    /// <summary>Requests a new logical size; the native event loop applies the resize.</summary>
    /// <param name="width">Positive requested width.</param>
    /// <param name="height">Positive requested height.</param>
    public void Resize(int width, int height)
    {
        CheckOpen();
        ArgumentOutOfRangeException.ThrowIfLessThan(width, 1);
        ArgumentOutOfRangeException.ThrowIfLessThan(height, 1);
        NativeMethods.Resize(app, width, height);
    }

    /// <summary>Requests maximization on the current display.</summary>
    public void Maximize()
    {
        CheckOpen();
        NativeMethods.Maximize(app);
    }

    /// <summary>Presents the previous view and begins a frame, or returns false after close.</summary>
    /// <returns>Whether the host should construct another view.</returns>
    public bool NextFrame()
    {
        CheckOpen();
        CheckOutsideResizeRenderer();
        if (layouts.Count != 0) throw new InvalidOperationException("Close all layouts before beginning another frame.");
        bool presented = inFrame;
        if (presented) editorRequests.Clear();
        if (presented) SnapshotShortcutKeys();
        if (presented)
        {
            ResolveHostLayout();
            lastDroppedFileCount = NativeMethods.DroppedFileCount(context);
        }
        var retiredControls = presented ? controlKeys.Where(pair => !trackedNodes.ContainsKey(pair.Key)).ToArray() : null;
        var retiredModals = presented ? modalKeys.Where(pair => !usedModals.Contains(pair.Key)).ToArray() : null;
        int resizeVersion = resizeRenderVersion;
        int result;
        ExceptionDispatchInfo? callbackFailure;
        try { result = PumpCanvasInput(); }
        finally { callbackFailure = ReleaseFrameCallbacks(); }
        if (presented)
        {
            discardedGeometry = false;
            RetireMissingControls(retiredControls!, retiredModals!, resizeVersion != resizeRenderVersion);
        }
        CloseRequested |= result == 2;
        inFrame = result != 0;
        shortcutsRead = false;
        if (inFrame) shortcutOwners = NativeMethods.ShortcutOwners(context);
        hasPresentedFrame |= presented;
        if (inFrame)
        {
            trackedNodes.Clear();
            scrollRequests.Clear();
            scrollNodes.Clear();
            scrollMetricNodes.Clear();
            usedModals.Clear();
            moneyDrawn.Clear();
        }
        else { editorRequests.Clear(); moneyFields.Clear(); moneyDrawn.Clear(); CloseWakeTarget(); }
        if (resizeFailure is { } failure)
        {
            resizeFailure = null;
            SetResizeRenderer(null);
            failure.Throw();
        }
        callbackFailure?.Throw();
        return inFrame;
    }

    /// <summary>Posts a platform event so the UI thread can resume an idle frame loop.</summary>
    /// <returns>Whether the event was posted. Returns false after close or disposal.</returns>
    public bool TryWake()
    {
        lock (wakeLock)
            return wakeTarget != 0 && NativeMethods.PostWake(wakeTarget) != 0;
    }

    /// <summary>Presents the current view without waiting for native input and closes its frame.</summary>
    public void Present()
    {
        CheckFrame();
        CheckOutsideResizeRenderer();
        if (layouts.Count != 0) throw new InvalidOperationException("Close all layouts before presenting.");
        ResolveHostLayout();
        int dropped = NativeMethods.DroppedFileCount(context);
        int presented = 0;
        ExceptionDispatchInfo? callbackFailure;
        try { presented = NativeMethods.Present(app); }
        finally { callbackFailure = CompleteRenderedFrame(presented != 0, dropped); }
        if (presented == 0) throw new InvalidOperationException("CUI could not present the current view.");
        callbackFailure?.Throw();
    }

    private ExceptionDispatchInfo? CompleteRenderedFrame(bool succeeded, int dropped)
    {
        // Capture can fail before its native screenshot starts rendering.
        NativeMethods.FinishFrameForDestroy(app);
        SnapshotShortcutKeys();
        inFrame = false;
        editorRequests.Clear();
        var callbackFailure = ReleaseFrameCallbacks();
        discardedGeometry = !succeeded;
        if (succeeded)
        {
            lastDroppedFileCount = dropped;
            hasPresentedFrame = true;
            RetireMissingControls(
                controlKeys.Where(pair => !trackedNodes.ContainsKey(pair.Key)).ToArray(),
                modalKeys.Where(pair => !usedModals.Contains(pair.Key)).ToArray(), false);
        }
        return callbackFailure;
    }

    private void RetireMissingControls(KeyValuePair<string, uint>[] controls, KeyValuePair<string, uint>[] modals,
        bool renderedDuringPump)
    {
        foreach (var (id, key) in controls)
            if ((!renderedDuringPump || !trackedNodes.ContainsKey(id)) && controlKeys.TryGetValue(id, out uint current) && current == key)
                ForgetControl(id);
        foreach (var (id, key) in modals)
            if ((!renderedDuringPump || !usedModals.Contains(id)) && modalKeys.TryGetValue(id, out uint current) && current == key)
            { NativeMethods.Forget(context, key); modalKeys.Remove(id); }
        RetireMoneyFields();
    }

    /// <summary>Enables or disables CUI motion reduction.</summary>
    /// <param name="enabled">Whether animations should snap to their targets.</param>
    public void SetReducedMotion(bool enabled)
    {
        CheckOpen();
        NativeMethods.ReducedMotion(context, enabled ? (byte)1 : (byte)0);
    }

    /// <summary>Opens a padded full-width column in the current frame.</summary>
    /// <param name="padding">Nonnegative logical padding.</param>
    /// <param name="gap">Nonnegative logical child spacing.</param>
    public void BeginColumn(float padding = 24, float gap = 12)
    {
        CheckLayoutOptions(padding, gap);
        RegisterBox(Layout.Column, NativeMethods.BeginColumn(context, padding, gap));
    }

    /// <summary>Closes the innermost column and makes it the last widget.</summary>
    public void EndColumn() => EndLayout(Layout.Column);

    /// <summary>Opens a padded full-width horizontal row in the current frame.</summary>
    /// <param name="padding">Nonnegative logical padding.</param>
    /// <param name="gap">Nonnegative logical spacing between children.</param>
    public void BeginRow(float padding = 24, float gap = 12)
    {
        CheckLayoutOptions(padding, gap);
        RegisterBox(Layout.Row, NativeMethods.BeginRow(context, padding, gap));
    }

    /// <summary>Closes the innermost row and makes it the last widget.</summary>
    public void EndRow() => EndLayout(Layout.Row);

    /// <summary>Opens a full-width scroll container in the current frame.</summary>
    /// <param name="id">Nonempty stable identity unique in the current CUI ID scope.</param>
    /// <param name="height">Positive height in logical units, or zero to fill the available height.</param>
    /// <param name="horizontal">Whether overflowing content may also scroll horizontally.</param>
    public void BeginScroll(string id, float height = 0, bool horizontal = false)
    {
        CheckFrame();
        Utf8.Validate(id, nameof(id));
        ArgumentException.ThrowIfNullOrEmpty(id);
        if (!float.IsFinite(height) || height < 0) throw new ArgumentOutOfRangeException(nameof(height));
        int node = NativeMethods.BeginScroll(context, Stable(id), height, horizontal ? 1 : 0);
        RegisterBox(Layout.Scroll, node, scrolling: true);
    }

    /// <summary>Closes the innermost scroll container and makes it the last widget.</summary>
    public void EndScroll() => EndLayout(Layout.Scroll);

    /// <summary>Requests a vertical scroll offset before drawing a previously laid out container.</summary>
    /// <param name="id">The identity passed to <see cref="BeginScroll"/>, in the same CUI ID scope.</param>
    /// <param name="offset">Nonnegative finite offset in logical units from the top. CUI clamps it to the content.</param>
    public void ScrollTo(string id, float offset)
    {
        CheckFrame();
        Utf8.Validate(id, nameof(id));
        ArgumentException.ThrowIfNullOrEmpty(id);
        if (!float.IsFinite(offset) || offset < 0) throw new ArgumentOutOfRangeException(nameof(offset));
        NativeMethods.ScrollTo(context, Stable(id), offset);
    }

    /// <summary>Scrolls a container the least that shows a control from the previous layout.</summary>
    /// <param name="id">The identity passed to <see cref="BeginScroll"/> or <see cref="BeginViewport(string, bool, bool)"/>, in the same CUI ID scope.</param>
    /// <param name="controlId">A control tracked in an earlier frame inside that container.</param>
    /// <remarks>Nothing moves while the control is wholly visible. A control taller than the view gets its top at the top.</remarks>
    public void ScrollReveal(string id, string controlId)
    {
        CheckFrame();
        Utf8.Validate(id, nameof(id));
        ArgumentException.ThrowIfNullOrEmpty(id);
        ArgumentException.ThrowIfNullOrEmpty(controlId);
        if (!controlKeys.TryGetValue(controlId, out uint key))
            throw new ArgumentException("Track the control in an earlier frame.", nameof(controlId));
        NativeMethods.ScrollReveal(context, Stable(id), key);
    }

    /// <summary>Requests focus for a control when CUI next draws it as focusable.</summary>
    /// <param name="id">Nonempty stable control identity.</param>
    public void RequestFocus(string id)
    {
        CheckFrame();
        NativeMethods.RequestFocus(context, Stable(id));
    }

    /// <summary>Adds a heading to the current frame.</summary>
    /// <param name="text">Valid Unicode heading text.</param>
    public void Heading(string text) { CheckFrame(); Utf8.Validate(text, nameof(text)); NativeMethods.Heading(context, text, 2); }

    /// <summary>Adds text to the current frame.</summary>
    /// <param name="text">Valid Unicode display text.</param>
    public void Text(string text) { CheckFrame(); Utf8.Validate(text, nameof(text)); NativeMethods.Text(context, text, 0); }

    /// <summary>Reads the last emitted widget's rectangle from the previous native layout.</summary>
    /// <remarks>Returns a zero rectangle when the widget has no previous layout.</remarks>
    public CuiRectangle LastRectangle { get { CheckFrame(); return NativeMethods.LastRectangle(context); } }

    /// <summary>Renders the current completed view into a PNG after a frame has been presented.</summary>
    /// <param name="path">Unicode output filename in an existing directory.</param>
    /// <remarks>An active frame is completed and its deferred callback failures are propagated, as with Present.</remarks>
    public void CapturePng(string path)
    {
        CheckOpen();
        CheckOutsideResizeRenderer();
        Utf8.Validate(path, nameof(path));
        ArgumentException.ThrowIfNullOrEmpty(path);
        if (layouts.Count != 0 || !hasPresentedFrame)
            throw new InvalidOperationException("Capture needs closed layouts and a previously presented frame.");
        bool rendering = inFrame;
        if (rendering) ResolveHostLayout();
        int dropped = rendering ? NativeMethods.DroppedFileCount(context) : 0;
        int captured = 0;
        ExceptionDispatchInfo? callbackFailure = null;
        try { captured = NativeMethods.Capture(app, path); }
        finally { if (rendering) callbackFailure = CompleteRenderedFrame(captured != 0, dropped); }
        if (captured == 0) throw new IOException("CUI could not capture the current view.");
        callbackFailure?.Throw();
    }

    /// <summary>Destroys all window/context resources on the creating UI thread.</summary>
    public void Dispose()
    {
        if (app == 0) return;
        CheckOpen();
        CheckOutsideResizeRenderer();
        CloseWakeTarget();
        SetResizeRenderer(null);
        trackedNodes.Clear();
        scrollMetricNodes.Clear();
        controlKeys.Clear();
        modalKeys.Clear();
        editorRequests.Clear();
        NativeMethods.FinishFrameForDestroy(app);
        moneyFields.Clear(); moneyDrawn.Clear();
        DiscardCanvasInput();
        ReleaseOwnedStrings();
        NativeMethods.Destroy(app);
        ReleaseFrameCallbacks();
        if (usesOpenGl) openGlWindow = false;
        app = 0;
        inFrame = false;
    }

    private void CloseWakeTarget()
    {
        lock (wakeLock)
        {
            if (wakeTarget == 0) return;
            NativeMethods.CloseWakeTarget(wakeTarget);
            wakeTarget = 0;
        }
    }

    private void CheckOpen()
    {
        ObjectDisposedException.ThrowIf(app == 0, this);
        if (ownerThread != Environment.CurrentManagedThreadId)
            throw new InvalidOperationException("CUI must be accessed and disposed on its creating UI thread.");
        if (formattingAxisLabel)
            throw new InvalidOperationException("Axis label callbacks cannot reenter the native window.");
        if (deliveringCanvasInput) throw new InvalidOperationException("Canvas input callbacks cannot reenter the window.");
        if (paintingCanvas)
            throw new InvalidOperationException("Canvas paint callbacks cannot reenter the native window.");
    }

    private void CheckFrame()
    {
        CheckOpen();
        if (!inFrame) throw new InvalidOperationException("Begin a native frame before constructing a view or injecting input.");
    }

    private void CheckLayoutOptions(float padding, float gap)
    {
        CheckFrame();
        if (!float.IsFinite(padding) || padding < 0) throw new ArgumentOutOfRangeException(nameof(padding));
        if (!float.IsFinite(gap) || gap < 0) throw new ArgumentOutOfRangeException(nameof(gap));
    }

    private void RegisterBox(Layout kind, int node, bool scrolling = false)
    {
        if (node < 0) throw new InvalidOperationException("The native CUI box nesting limit was reached.");
        layouts.Add(new(kind, Node: node));
        if (scrolling) scrollMetricNodes.Add(node);
    }

    private void EndLayout(Layout expected)
    {
        var scope = RequireLayout(expected);
        if (NativeMethods.GroupEnd(context, scope.Node) == 0)
            throw new InvalidOperationException("The innermost native box does not match the layout being closed.");
        layouts.RemoveAt(layouts.Count - 1);
    }

    private LayoutScope RequireLayout(Layout expected)
    {
        CheckFrame();
        if (layouts.Count == 0 || layouts[^1].Kind != expected)
            throw new InvalidOperationException($"The innermost layout must be {expected}.");
        return layouts[^1];
    }
}
