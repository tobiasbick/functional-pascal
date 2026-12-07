// [Documentation](../../../../docs/ui/gui/editing-tools/flame-graph.md)
using Fpas.Ui.Gui.Cui.Widgets.Editors;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Fpas.Ui.Gui.Cui.Interop;

internal static partial class NativeMethods
{
    [LibraryImport(Library, EntryPoint = "fpas_cui_flame_graph", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static unsafe partial int FlameGraph(nint context, string id, NativeFlameSpan* spans, int count, ref NativeFlameRange view, double minimum, float height, float rowHeight, int widthKind, float width, int flags,
        int* palettes, uint* rgba, int colorCount);

    [LibraryImport(Library, EntryPoint = "fpas_cui_flame_span_rect", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial CuiRectangle FlameSpanRectangle(nint context, string id, double start, double end, int depth);
}
