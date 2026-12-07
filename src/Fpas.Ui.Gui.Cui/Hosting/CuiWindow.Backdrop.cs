// [Documentation](../../../docs/ui/gui/app-chrome/window.md#backdrop)
using Fpas.Ui.Gui.Cui.Interop;

namespace Fpas.Ui.Gui.Cui;

/// <summary>The material behind a native window.</summary>
/// <remarks>
/// Windows maps each role to a native material. Other backends keep the window opaque. The
/// background is transparent where the material shows; widgets stay opaque.
/// </remarks>
public enum CuiWindowBackdrop
{
    /// <summary>An opaque window.</summary>
    None,
    /// <summary>The desktop shows through the background, as much as the backdrop opacity allows.</summary>
    Translucent,
    /// <summary>A blur behind the window while it has focus.</summary>
    Blur,
    /// <summary>A blur behind the window that stays without focus.</summary>
    BlurAlways,
    /// <summary>The window material, Mica on Windows 11.</summary>
    Window,
    /// <summary>The sidebar or tabbed material, Mica Alt on Windows 11.</summary>
    Sidebar,
    /// <summary>The transient material, desktop Acrylic on Windows 11.</summary>
    Popover
}

public sealed partial class CuiWindow
{
    /// <summary>Gets the backdrop in use, after any platform fallback.</summary>
    /// <remarks>Read it after a presented frame: a blur can stay pending until the window is visible.</remarks>
    public CuiWindowBackdrop Backdrop { get { CheckOpen(); return (CuiWindowBackdrop)NativeMethods.Backdrop(app); } }

    /// <summary>Gets or sets the opacity of the translucent background, from 0 (transparent) to 255 (opaque).</summary>
    /// <remarks>The value also applies to a later change to <see cref="CuiWindowBackdrop.Translucent"/>.</remarks>
    public byte BackdropOpacity
    {
        get { CheckOpen(); return NativeMethods.BackdropOpacity(app); }
        set { CheckOpen(); NativeMethods.SetBackdropOpacity(app, value); }
    }

    /// <summary>Gets whether the application draws the title bar in place of the system caption.</summary>
    public bool CustomTitleBar { get { CheckOpen(); return NativeMethods.CustomTitleBar(app) != 0; } }

    /// <summary>Requests the material behind the window.</summary>
    /// <param name="backdrop">The requested material.</param>
    /// <returns>Whether the material is in use now; read <see cref="Backdrop"/> after the next frame for a pending blur.</returns>
    public bool SetBackdrop(CuiWindowBackdrop backdrop)
    {
        CheckOpen();
        if (!Enum.IsDefined(backdrop)) throw new ArgumentOutOfRangeException(nameof(backdrop));
        return NativeMethods.SetBackdrop(app, (int)backdrop) != 0;
    }

    /// <summary>Switches between the system caption and a title bar drawn by the application.</summary>
    /// <param name="custom">Whether the application draws the title bar with <see cref="BeginTitleBar"/>.</param>
    /// <returns>
    /// Whether the switch succeeded. Only Windows supports it, and a translucent or always-blurred
    /// window without composition has no system caption to return to.
    /// </returns>
    public bool SetCustomTitleBar(bool custom)
    {
        CheckOpen();
        return NativeMethods.SetCustomTitleBar(app, custom ? (byte)1 : (byte)0) != 0;
    }
}
