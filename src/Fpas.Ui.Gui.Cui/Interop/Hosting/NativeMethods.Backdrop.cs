// [Documentation](../../../../docs/ui/gui/app-chrome/window.md#backdrop)
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Fpas.Ui.Gui.Cui.Interop;

internal static partial class NativeMethods
{
    [LibraryImport(Library, EntryPoint = "cui_app_set_backdrop")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial byte SetBackdrop(nint app, int backdrop);

    [LibraryImport(Library, EntryPoint = "cui_app_backdrop")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial int Backdrop(nint app);

    [LibraryImport(Library, EntryPoint = "cui_app_set_backdrop_opacity")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial void SetBackdropOpacity(nint app, byte opacity);

    [LibraryImport(Library, EntryPoint = "cui_app_backdrop_opacity")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial byte BackdropOpacity(nint app);

    [LibraryImport(Library, EntryPoint = "cui_app_set_custom_title_bar")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial byte SetCustomTitleBar(nint app, byte custom);

    [LibraryImport(Library, EntryPoint = "cui_app_custom_title_bar")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial byte CustomTitleBar(nint app);
}
