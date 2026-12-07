// [Documentation](../../../docs/ui/gui/layout/reading-direction.md)
using Fpas.Tests.Support;
using Fpas.Ui.Gui.Cui.Resources;
using Fpas.Ui.Gui.Cui.Widgets.Inputs;

namespace Fpas.Ui.Gui.Cui.Tests.Inputs;

/// <summary>Checks where a single-line field puts its text.</summary>
public sealed class CuiTextFieldDirectionTests
{
    /// <summary>
    /// Hebrew text starts at the field's right edge and Latin text at its left edge, in either window direction.
    /// </summary>
    /// <remarks>The built-in faces have no Hebrew glyphs, so the body role uses Segoe UI.</remarks>
    [WindowsGuiFact]
    public void SingleLineFieldAlignsTextByItsOwnDirection()
    {
        byte[] font = File.ReadAllBytes(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Fonts), "segoeui.ttf"));
        foreach (int direction in new[] { 1, 2 })
        {
            Assert.True(StartsRight(direction, "שלום", font));
            Assert.False(StartsRight(direction, "abc", font));
        }
    }

    private static bool StartsRight(int readingDirection, string text, byte[] font)
    {
        using var directory = new TemporaryDirectory();
        const int width = 400, height = 120;
        using var window = new CuiWindow("Field direction", width, height, CuiRenderer.Software, continuous: true,
            readingDirection: readingDirection);
        window.SetReducedMotion(true);
        window.SetFontRole(0, Assert.IsType<CuiFontFace>(window.LoadFont(font)));
        uint[] empty = Draw("");
        var field = window.GetControlRectangle("field");
        uint[] filled = Draw(text);

        long sum = 0, count = 0;
        for (int i = 0; i < empty.Length; i++)
        {
            if (empty[i] == filled[i]) continue;
            sum += i % width;
            count++;
        }
        Assert.True(count > 0);
        return sum / (float)count > field.X + field.Width / 2;

        uint[] Draw(string value)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(-1, -1);
            window.BeginColumn();
            window.TextField("field", value,
                new CuiTextFieldOptions("", "", "", "", "", "", "", 1, false, false, false, 255, 2, 300),
                enabled: true, focus: false, track: true, clearControl: "field/clear", revealControl: "field/reveal");
            window.EndColumn();
            window.Present();
            string path = directory.File("field.png");
            window.CapturePng(path);
            return PngAssertions.ReadPixels(path, width, height);
        }
    }
}
