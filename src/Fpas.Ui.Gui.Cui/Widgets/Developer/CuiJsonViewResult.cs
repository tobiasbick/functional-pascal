// [Documentation](../../../../docs/ui/gui/code/json-viewer.md)
namespace Fpas.Ui.Gui.Cui.Widgets.Developer;

/// <summary>What a native JSON viewer reported in one frame.</summary>
/// <param name="Valid">Whether CUI parsed the document.</param>
/// <param name="Path">The selected value's path, such as <c>items[2].name</c>; empty for the document; null before a selection.</param>
/// <param name="Value">The selected value's text: a string without quotes, a literal as written, or the JSON of a container.</param>
/// <param name="Changed">Whether the selection differs from the previous frame.</param>
public sealed record CuiJsonViewResult(bool Valid, string? Path, string? Value, bool Changed);
