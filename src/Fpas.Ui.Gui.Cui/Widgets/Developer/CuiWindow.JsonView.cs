// [Documentation](../../../../docs/ui/gui/code/json-viewer.md)
using System.Runtime.InteropServices;
using Fpas.Ui.Gui.Cui.Interop;
using Fpas.Ui.Gui.Cui.Widgets.Developer;

namespace Fpas.Ui.Gui.Cui;

public sealed partial class CuiWindow
{
    /// <summary>Draws the native JSON viewer.</summary>
    /// <param name="id">Stable widget identity.</param>
    /// <param name="json">Literal JSON or a parse-error example.</param>
    /// <param name="depth">Initial expansion depth.</param>
    /// <param name="height">Maximum viewport height, or zero.</param>
    /// <param name="enabled">Whether folding, selection and scrolling accept input.</param>
    /// <param name="maxNodes">Most values before the document shows as too large, or zero for CUI's 4096.</param>
    /// <param name="plain">Whether to omit the viewer's background, border and rounded corners.</param>
    /// <returns>Whether native CUI parsed the JSON, and the selected value's path and text.</returns>
    public CuiJsonViewResult JsonView(string id, string json, int depth, float height, bool enabled, int maxNodes = 0, bool plain = false)
    {
        CheckFrame();
        Utf8.Validate(json, nameof(json));
        CheckFeedbackNumber(height, nameof(height));
        ArgumentOutOfRangeException.ThrowIfNegative(depth);
        ArgumentOutOfRangeException.ThrowIfNegative(maxNodes);
        bool valid = NativeMethods.JsonView(context, Stable(id), json, depth, height, maxNodes, enabled ? 1 : 0, plain ? 1 : 0,
            out nint path, out nint value, out int changed) != 0;
        return new(valid, Marshal.PtrToStringUTF8(path), Marshal.PtrToStringUTF8(value), changed != 0);
    }
}
