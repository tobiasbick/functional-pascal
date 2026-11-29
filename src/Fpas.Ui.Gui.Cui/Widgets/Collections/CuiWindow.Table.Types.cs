// [Documentation](../../../../docs/ui/gui/data-display/table.md)
using Fpas.Ui.Gui.Cui.Interop;

namespace Fpas.Ui.Gui.Cui.Widgets.Collections;

/// <summary>A native column descriptor.</summary>
/// <param name="Title">Literal heading.</param>
/// <param name="Kind">Encoded extent kind.</param>
/// <param name="Width">Extent value or grow weight.</param>
/// <param name="Align">Native text alignment: start, center, right, left, or end, in that order.</param>
/// <param name="Sortable">Whether the header can be sorted.</param>
/// <param name="DescendingFirst">Whether the first click on the header sorts high to low.</param>
public readonly record struct CuiTableColumn(string Title, int Kind, float Width, int Align, bool Sortable,
    bool DescendingFirst = false);

/// <summary>The sort proposed by the native header.</summary>
/// <param name="Column">Zero-based column, minus one for unsorted, or minus two for no sorting.</param>
/// <param name="Descending">Whether the order is descending.</param>
public readonly record struct CuiTableSort(int Column, bool Descending);
