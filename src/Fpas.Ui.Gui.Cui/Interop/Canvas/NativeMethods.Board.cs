// [Documentation](../../../../docs/ui/gui/canvas-and-bars/board.md)
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.Marshalling;
using Fpas.Ui.Gui.Cui.Widgets.Editors;

namespace Fpas.Ui.Gui.Cui.Interop;

[StructLayout(LayoutKind.Sequential)]
internal struct NativeBoardItem
{
    public int Tone, FillPalette, BorderPalette;
    public uint FillRgba, BorderRgba;
    public float BorderWidth, Radius, Pad, MinWidth, MinHeight;
    public int Flags;
}

[StructLayout(LayoutKind.Sequential)]
internal struct NativeBoardLink
{
    public int Path, Dash, StartCap, EndCap, Tone, ColorPalette, Editable;
    public uint ColorRgba;
    public float Width;
    public int MaxLabelUtf8Bytes;
    public nint Label;
}

internal static partial class NativeMethods
{
    [LibraryImport(Library, EntryPoint = "fpas_cui_board_begin", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial int BoardBegin(nint ui, string id, CuiNodeView view, int widthKind, float width,
        int heightKind, float height, float minimum, float maximum, float snap, int flags, out nint handle);

    [LibraryImport(Library, EntryPoint = "fpas_cui_board_end")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial void BoardEnd(nint ui, nint handle, out CuiNodeView result);

    [LibraryImport(Library, EntryPoint = "fpas_cui_board_event")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial int BoardEvent(nint ui, int kind, out int first, out int second, out float x, out float y,
        out nint text);

    [LibraryImport(Library, EntryPoint = "fpas_cui_board_item_begin")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static unsafe partial int BoardItemBegin(nint ui, int item, float* rect, in NativeBoardItem options);

    [LibraryImport(Library, EntryPoint = "fpas_cui_board_item_end")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial void BoardItemEnd(nint ui);

    [LibraryImport(Library, EntryPoint = "fpas_cui_board_selected")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial int BoardSelected(nint ui, int item);

    [LibraryImport(Library, EntryPoint = "fpas_cui_board_link")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial int BoardLink(nint ui, int link, int from, int to, in NativeBoardLink options);

    [LibraryImport(Library, EntryPoint = "fpas_cui_board_menu_begin", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial int BoardMenuBegin(nint ui, string id, int enabled, out int item, out int line,
        out float x, out float y, out uint popup, out int anchor);

    [LibraryImport(Library, EntryPoint = "fpas_cui_board_menu_end", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static unsafe partial int BoardMenuEnd(nint ui, uint popup, int anchor, int visible,
        [MarshalUsing(typeof(Utf8StringMarshaller), ElementIndirectionDepth = 1)] string[] keys,
        [MarshalUsing(typeof(Utf8StringMarshaller), ElementIndirectionDepth = 1)] string[] labels,
        [MarshalUsing(typeof(Utf8StringMarshaller), ElementIndirectionDepth = 1)] string[] icons,
        [MarshalUsing(typeof(Utf8StringMarshaller), ElementIndirectionDepth = 1)] string[] shortcuts,
        NativeMenuRow* rows, int count, int* nodes, out int open, out int highlighted, out uint owner);
}
