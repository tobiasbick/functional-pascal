// [Documentation](../../../docs/ui/gui/layout/container-options.md#click-on-press-subtrees)
namespace Fpas.Ui.Gui.Cui.Tests.Actions;

/// <summary>Checks the scope that makes CUI controls activate when the button goes down.</summary>
public sealed class CuiClickOnPressTests
{
    /// <summary>
    /// A button activates on the press only inside an on-press scope. An inner scope with false
    /// restores activation on release, as a button outside any scope has it.
    /// </summary>
    /// <param name="scopes">Scope flags from the outermost to the innermost.</param>
    /// <param name="activates">Whether the press activates the button.</param>
    [GuiTheory]
    [InlineData(new bool[0], false)]
    [InlineData(new[] { true }, true)]
    [InlineData(new[] { true, false }, false)]
    [InlineData(new[] { false, true }, true)]
    public void InnermostScopeChoosesPressActivation(bool[] scopes, bool activates)
    {
        using var window = new CuiWindow("Click on press", 360, 200, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        var button = Draw(-1, -1, false, out _);
        float x = button.X + button.Width / 2, y = button.Y + button.Height / 2;
        Draw(x, y, false, out _);
        Draw(x, y, true, out bool pressed);
        Assert.Equal(activates, pressed);

        CuiRectangle Draw(float px, float py, bool down, out bool clicked)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(px, py);
            window.SetLeftButton(down);
            bool result = false;
            var rectangle = default(CuiRectangle);
            Nest(0);
            window.Present();
            clicked = result;
            return rectangle;

            void Nest(int depth)
            {
                if (depth < scopes.Length) window.ClickOnPressScope(scopes[depth], () => Nest(depth + 1));
                else { result = window.Button("Press"); rectangle = window.LastRectangle; }
            }
        }
    }

    /// <summary>The scope rejects frame changes inside it.</summary>
    [GuiFact]
    public void ScopeGuardsTheFrame()
    {
        using var window = new CuiWindow("Click on press frame", 360, 200, CuiRenderer.Software, continuous: true);
        Assert.True(window.NextFrame());
        window.ClickOnPressScope(true, () => Assert.Throws<InvalidOperationException>(window.Present));
        window.Present();
    }

    /// <summary>Nested scopes past CUI's 32 overrides end without ending the scope around them.</summary>
    [GuiFact]
    public void DeepScopesKeepTheEnclosingMode()
    {
        using var window = new CuiWindow("Click on press stack", 360, 200, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        var button = Draw(-1, -1, false, out _);
        float x = button.X + button.Width / 2, y = button.Y + button.Height / 2;
        Draw(x, y, false, out _);
        Draw(x, y, true, out bool pressed);
        Assert.True(pressed);

        CuiRectangle Draw(float px, float py, bool down, out bool clicked)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(px, py);
            window.SetLeftButton(down);
            bool result = false;
            var rectangle = default(CuiRectangle);
            window.ClickOnPressScope(true, () =>
            {
                Nest(33);
                result = window.Button("Press");
                rectangle = window.LastRectangle;
            });
            window.Present();
            clicked = result;
            return rectangle;
        }

        void Nest(int depth)
        {
            if (depth > 0) window.ClickOnPressScope(false, () => Nest(depth - 1));
        }
    }
}
