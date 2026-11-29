// [Documentation](../../../../docs/ui/gui/app-chrome/title-bar.md)
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Fpas.Ui.Gui.Cui.Interop;

internal static partial class NativeMethods
{
    [LibraryImport(Library, EntryPoint = "fpas_cui_title_bar_begin", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial int TitleBarBegin(nint ui, string id, string? icon, string? title, int flags);

    [LibraryImport(Library, EntryPoint = "fpas_cui_title_bar_end")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial void TitleBarEnd(nint ui, int node);
}
