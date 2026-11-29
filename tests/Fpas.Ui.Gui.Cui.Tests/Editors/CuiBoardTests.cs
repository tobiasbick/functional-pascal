// [Documentation](../../../docs/ui/gui/canvas-and-bars/board.md)
using Fpas.Ui.Gui.Cui.Widgets.Canvas;
using Fpas.Ui.Gui.Cui.Widgets.Editors;
using Fpas.Ui.Gui.Cui.Widgets.Overlays;

namespace Fpas.Ui.Gui.Cui.Tests.Editors;

/// <summary>Checks the native board's items, lines, events and menu through the binding.</summary>
public sealed class CuiBoardTests
{
    /// <summary>Delete on a selected item reports the item and its line in the next frame.</summary>
    [GuiFact]
    public void DeleteReportsItemAndLine()
    {
        using var window = new CuiWindow("Board delete", 640, 480, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        var view = new CuiNodeView(0, 0, 1);
        Draw(-1, -1, false, 0);
        Draw(-1, -1, false, 0);
        var item = window.GetControlRectangle("first");
        float x = item.X + item.Width / 2, y = item.Y + item.Height / 2;
        Draw(x, y, false, 0);
        Draw(x, y, true, 0);
        var clicked = Draw(x, y, false, 0);
        Assert.Empty(clicked.Events);
        Assert.True(Draw(x, y, false, 0).Selected);
        Draw(x, y, false, 5);
        var reported = Draw(x, y, false, 0);
        Assert.Contains((CuiBoardEventKind.ItemDeleted, 1), reported.Events);
        Assert.Contains((CuiBoardEventKind.LinkRemoved, 7), reported.Events);

        (List<(CuiBoardEventKind, int)> Events, bool Selected) Draw(float px, float py, bool down, int key)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(px, py);
            window.SetLeftButton(down);
            if (key != 0) { window.SetKey(key, true); window.SetKey(key, false); }
            window.BeginColumn();
            var events = new List<(CuiBoardEventKind, int)>();
            bool selected = false;
            Assert.True(window.BeginBoard("board", view, 1, 0, 2, 360, 0, 0, 0, 1));
            foreach (var kind in Enum.GetValues<CuiBoardEventKind>())
                while (window.BoardEvent(kind, out var value)) events.Add((kind, value.First));
            var first = new CuiBoardRect(40, 40, 160, 0);
            if (window.BeginBoardItem(1, ref first, new CuiBoardItemOptions(Tone: 8)))
            {
                window.Text("First");
                window.TrackLastControl("first");
                window.EndBoardItem();
            }
            var second = new CuiBoardRect(320, 200, 160, 0);
            if (window.BeginBoardItem(2, ref second, new CuiBoardItemOptions(Radius: -1)))
            {
                window.Text("Second");
                window.EndBoardItem();
            }
            window.BoardLink(7, 1, 2, new CuiBoardLinkOptions(EndCap: 1, Label: "joined", EditableLabel: true));
            selected = window.IsBoardItemSelected(1);
            view = window.EndBoard();
            window.EndColumn();
            window.Present();
            return (events, selected);
        }
    }

    /// <summary>A right click opens the caller's menu for the item under the pointer.</summary>
    [GuiFact]
    public void ContextMenuTargetsTheItem()
    {
        using var window = new CuiWindow("Board menu", 640, 480, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        var view = new CuiNodeView(0, 0, 1);
        Draw(-1, -1, false);
        Draw(-1, -1, false);
        var item = window.GetControlRectangle("first");
        float x = item.X + item.Width / 2, y = item.Y + item.Height / 2;
        Draw(x, y, false);
        Draw(x, y, true);
        Draw(x, y, false);
        var (open, target) = Draw(x, y, false);
        Assert.True(open);
        Assert.Equal(1, target.Item);
        Assert.Equal(-1, target.Link);

        (bool, CuiBoardTarget) Draw(float px, float py, bool right)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(px, py);
            window.SetRightButton(right);
            window.BeginColumn();
            Assert.True(window.BeginBoard("board", view, 1, 0, 2, 360, 0, 0, 0, 1));
            var first = new CuiBoardRect(40, 40, 160, 0);
            if (window.BeginBoardItem(1, ref first, new CuiBoardItemOptions()))
            {
                window.Text("First");
                window.TrackLastControl("first");
                window.EndBoardItem();
            }
            view = window.EndBoard();
            bool open = window.BeginBoardMenu("board", true, out var target);
            window.EndBoardMenu([new CuiMenuEntry(CuiMenuEntryKind.Action, "delete", "Delete idea")], null);
            window.EndColumn();
            window.Present();
            return (open, target);
        }
    }
}
