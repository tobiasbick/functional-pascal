// [Documentation](../../../../docs/ui/gui/canvas-and-bars/board.md)
using Fpas.Ui.Gui.Cui.Widgets.Charts;

namespace Fpas.Ui.Gui.Cui.Widgets.Canvas;

/// <summary>A board item's rectangle in canvas points.</summary>
/// <param name="X">Left edge.</param>
/// <param name="Y">Top edge.</param>
/// <param name="Width">Width; zero is 160.</param>
/// <param name="Height">Height; zero follows the content.</param>
public readonly record struct CuiBoardRect(float X, float Y, float Width, float Height);

/// <summary>How a board item is drawn and may change.</summary>
/// <param name="Tone">Native tone ordinal; the background is a light tint of it when <paramref name="Fill"/> is automatic.</param>
/// <param name="Fill">Background from the theme or RGBA; automatic uses the tone.</param>
/// <param name="Border">Border from the theme or RGBA; automatic follows the fill's tone.</param>
/// <param name="BorderWidth">Zero for one point, negative for none.</param>
/// <param name="Radius">Zero for the theme's control radius, negative for a pill.</param>
/// <param name="Padding">Space around the content; zero for 12.</param>
/// <param name="MinimumWidth">Resizing stops here; zero for 64.</param>
/// <param name="MinimumHeight">Resizing stops here; zero for 32.</param>
/// <param name="FixedSize">Whether the edges do not resize it.</param>
/// <param name="Locked">Whether it cannot be moved, resized or deleted.</param>
public sealed record CuiBoardItemOptions(int Tone = 0, CuiChartColor Fill = default, CuiChartColor Border = default,
    float BorderWidth = 0, float Radius = 0, float Padding = 0, float MinimumWidth = 0, float MinimumHeight = 0,
    bool FixedSize = false, bool Locked = false);

/// <summary>How a board line is drawn.</summary>
/// <param name="Path">Curve, straight or elbow, in native order.</param>
/// <param name="Dash">Solid, dashed or dotted, in native order.</param>
/// <param name="StartCap">None, arrow or dot at the from item.</param>
/// <param name="EndCap">None, arrow or dot at the to item.</param>
/// <param name="Label">Text in a pill halfway along the line, or null.</param>
/// <param name="EditableLabel">Whether a click edits the label in place.</param>
/// <param name="Width">Points at 100%; zero for 1.5.</param>
/// <param name="Color">Line color from the theme or RGBA; automatic uses the tone.</param>
/// <param name="Tone">Native tone ordinal; neutral uses the strong border color.</param>
/// <param name="MaxLabelUtf8Bytes">Maximum editable label length, from one through 255 UTF-8 bytes.</param>
public sealed record CuiBoardLinkOptions(int Path = 0, int Dash = 0, int StartCap = 0, int EndCap = 0,
    string? Label = null, bool EditableLabel = false, float Width = 0, CuiChartColor Color = default, int Tone = 0,
    int MaxLabelUtf8Bytes = 255);

/// <summary>What a board reports; read each kind right after <see cref="CuiWindow.BeginBoard"/>.</summary>
public enum CuiBoardEventKind
{
    /// <summary>An item was deleted, with its lines.</summary>
    ItemDeleted,
    /// <summary>A line was removed.</summary>
    LinkRemoved,
    /// <summary>An editable label was changed and kept.</summary>
    LabelChanged,
    /// <summary>A line was pulled from one item onto another.</summary>
    LinkCreated,
    /// <summary>A line was dropped on the empty canvas.</summary>
    LinkDropped,
    /// <summary>An item or the empty canvas was double-clicked, or an item given Enter.</summary>
    Activated
}

/// <summary>One board report.</summary>
/// <param name="First">The item or line, or the item a line came from; minus one for the empty canvas.</param>
/// <param name="Second">The item a created line goes to, otherwise minus one.</param>
/// <param name="X">Canvas point of a drop or activation.</param>
/// <param name="Y">Canvas point of a drop or activation.</param>
/// <param name="Text">The kept label, for <see cref="CuiBoardEventKind.LabelChanged"/>.</param>
public readonly record struct CuiBoardEvent(int First, int Second, float X, float Y, string? Text);

/// <summary>What an open board menu is for.</summary>
/// <param name="Item">The item, or minus one.</param>
/// <param name="Link">The line, or minus one; both are minus one on the empty canvas.</param>
/// <param name="X">Canvas point.</param>
/// <param name="Y">Canvas point.</param>
public readonly record struct CuiBoardTarget(int Item, int Link, float X, float Y);
