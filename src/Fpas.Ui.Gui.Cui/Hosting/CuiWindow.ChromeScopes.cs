// [Documentation](../../../docs/ui/gui/app-chrome/README.md)
using Fpas.Ui.Gui.Cui.Interop;

namespace Fpas.Ui.Gui.Cui;

public sealed partial class CuiWindow
{
    private const int ClickOnPressCapacity = 32;
    private int disabledScopeDepth;
    private int clickOnPressDepth;

    /// <summary>Draws a subtree inside an inherited native input scope.</summary>
    /// <param name="disabled">True to disable the subtree. False inherits the enclosing state.</param>
    /// <param name="draw">Synchronous drawing callback for the current frame.</param>
    public void DisabledScope(bool disabled, Action draw)
    {
        CheckFrame();
        ArgumentNullException.ThrowIfNull(draw);
        disabledScopeDepth++;
        if (disabled) NativeMethods.DisabledScope(context, 1);
        try { draw(); }
        finally
        {
            if (disabled) NativeMethods.DisabledScope(context, 0);
            disabledScopeDepth--;
        }
    }

    /// <summary>Draws a subtree whose controls activate on pointer press or on release.</summary>
    /// <param name="onPress">True activates on press. False restores activation on release.</param>
    /// <param name="draw">Synchronous drawing callback for the current frame.</param>
    public void ClickOnPressScope(bool onPress, Action draw)
    {
        CheckFrame();
        ArgumentNullException.ThrowIfNull(draw);
        // CUI-180 (docs/future/cui-upstream-bugs.md#cui-180): CUI ignores a push past its
        // capacity but still pops, so a full stack would end an enclosing scope early.
        if (clickOnPressDepth == ClickOnPressCapacity)
            throw new InvalidOperationException("CUI's click-on-press stack is full.");
        clickOnPressDepth++;
        NativeMethods.PushClickOnPress(context, onPress ? (byte)1 : (byte)0);
        try { draw(); }
        finally
        {
            NativeMethods.PopClickOnPress(context);
            clickOnPressDepth--;
        }
    }

    // Composed bodies carry their own input permission. Restrict only the
    // container's native chrome so an admitted nested modal can receive input.
    private bool ContainerInput(Layout kind)
    {
        for (int index = layouts.Count - 1; index >= 0; index--)
            if (layouts[index].Kind == kind) return layouts[index].Data is true;
        throw new InvalidOperationException("The native container is not open.");
    }

    private ChromeInputScope RestrictChrome(Layout kind)
    {
        RestoreContainerInput(kind);
        return new(context);
    }

    // Native End consumes the scope originally established by Native Begin.
    // Managed Begin lifted that one scope before presenting composed bodies.
    private void RestoreContainerInput(Layout kind) =>
        NativeMethods.PushDisabled(context, ContainerInput(kind) ? (byte)0 : (byte)1);

    private readonly record struct ChromeInputScope(nint Context) : IDisposable
    {
        public void Dispose() => NativeMethods.PopDisabled(Context);
    }
}
