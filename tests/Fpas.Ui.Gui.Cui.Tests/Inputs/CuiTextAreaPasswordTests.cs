// [Documentation](../../../docs/ui/gui/inputs/text-area.md)
using Fpas.Tests.Support;
using Fpas.Ui.Gui.Cui.Widgets.Inputs;

namespace Fpas.Ui.Gui.Cui.Tests.Inputs;

/// <summary>Checks the masked multiline editor and its native reveal button.</summary>
public sealed class CuiTextAreaPasswordTests
{
    /// <summary>A masked area paints the same bullets for texts of the same length, and the reveal button shows them.</summary>
    [GuiFact]
    public void PasswordTextAreaHidesWordsUntilRevealed()
    {
        using var directory = new TemporaryDirectory();
        const int width = 360, height = 200;
        using var window = new CuiWindow("Masked text area", width, height, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        const string first = "short words here and there, then a long run of letters";
        const string second = "averyveryverylongwordthatwrapsfirst and then short one";
        Assert.Equal(first.Length, second.Length);

        uint[] maskedFirst = Draw(first, true, out var result);
        Assert.True(result.RevealVisible);
        Assert.False(result.Revealed);
        Assert.Equal(maskedFirst, Draw(second, true, out _));
        var reveal = window.GetControlRectangle("secret/reveal");
        Assert.NotEqual(Draw(first, false, out _), Draw(second, false, out _));

        Assert.True(window.NextFrame());
        window.MovePointer(reveal.X + reveal.Width / 2, reveal.Y + reveal.Height / 2);
        Area(first, true);
        window.Present();
        Assert.True(window.NextFrame());
        window.SetLeftButton(true);
        Area(first, true);
        window.Present();
        Assert.True(window.NextFrame());
        window.SetLeftButton(false);
        Area(first, true);
        window.Present();
        Assert.True(Draw(first, true, out result).Length > 0);
        Assert.True(result.Revealed);

        uint[] Draw(string text, bool password, out CuiTextFieldResult drawn)
        {
            drawn = null!;
            // The second frame wraps at the width laid out in the first.
            for (int frame = 0; frame < 2; frame++)
            {
                Assert.True(window.NextFrame());
                window.MovePointer(-1, -1);
                drawn = Area(text, password);
                window.Present();
            }
            string path = directory.File("area.png");
            window.CapturePng(path);
            return PngAssertions.ReadPixels(path, width, height);
        }

        CuiTextFieldResult Area(string text, bool password)
        {
            window.BeginColumn();
            var drawn = window.TextArea("secret", text,
                new CuiEditorOptions("", "", "", "", "", "", "", 1, false, 255, 2, 300),
                96, clearable: false, enabled: true, focus: false, track: true, clearControl: "secret/clear",
                password: password, revealControl: "secret/reveal");
            window.EndColumn();
            return drawn;
        }
    }
}
