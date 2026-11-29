// [Documentation](../../../docs/ui/gui/canvas-and-bars/board.md)
using Fpas.Ui.Gui.Cui.Widgets.Canvas;
using Fpas.Ui.Gui.Cui.Widgets.Editors;
using Fpas.Ui.Gui.Cui.Widgets.Overlays;

namespace Fpas.Ui.Gui.Cui.Tests.Editors;

/// <summary>Checks native board interaction and event payloads through the binding.</summary>
public sealed class CuiBoardTests
{
    /// <summary>Delete reports the selected item and its line in the next frame.</summary>
    [GuiFact]
    public void DeleteReportsItemAndLine()
    {
        using var board = new Board();
        board.Click(90, 70);
        Assert.Equal([1], board.SelectedItems);
        Assert.Null(board.SelectedLink);

        board.Key(5); // Delete
        Assert.Empty(board.Events);
        board.Draw();
        Assert.Collection(board.Events,
            report => Assert.Equal((CuiBoardEventKind.ItemDeleted, 1), (report.Kind, report.Value.First)),
            report => Assert.Equal((CuiBoardEventKind.LinkRemoved, 7), (report.Kind, report.Value.First)));
        board.Draw();
        Assert.Empty(board.Events);
    }

    /// <summary>Right click distinguishes all menu targets and preserves canvas coordinates.</summary>
    [GuiTheory]
    [InlineData(70, 60, 1, -1)]
    [InlineData(210, 70, -1, 7)]
    [InlineData(520, 300, -1, -1)]
    public void ContextMenuTargetsItemLineOrCanvas(float x, float y, int item, int link)
    {
        using var board = new Board();
        board.RightClick(x, y);
        Assert.True(board.MenuOpen);
        Assert.Equal(new CuiBoardTarget(item, link, x, y), board.Target);
        Assert.Equal(item < 0 ? [] : [item], board.SelectedItems);
        Assert.Equal(link < 0 ? null : (int?)link, board.SelectedLink);

        board.Key(10); // Down
        board.Key(2); // Enter
        Assert.Equal(0, board.MenuResult.Choice);
        Assert.False(board.MenuResult.Open);
    }

    /// <summary>Reports snapped rectangles and the view transform, and preserves locked geometry.</summary>
    [GuiFact]
    public void DragResizePanAndZoomReturnUpdates()
    {
        using var board = new Board { Snap = 10 };
        board.Drag(90, 70, 127, 104);
        Assert.Equal(new CuiBoardRect(80, 70, 100, 60), board.First);

        board.Drag(178, 95, 207, 95);
        Assert.Equal(new CuiBoardRect(80, 70, 130, 60), board.First);

        board.FirstOptions = new(Locked: true);
        board.Draw();
        board.Drag(140, 95, 180, 115);
        Assert.Equal(new CuiBoardRect(80, 70, 130, 60), board.First);
        Assert.Equal([1], board.SelectedItems);

        board.Drag(280, 250, 315, 280);
        Assert.Equal(new CuiNodeView(35, 30, 1), board.View);

        board.MaximumZoom = 1.25f;
        board.MoveTo(315, 280);
        board.Draw(window => window.Wheel(4));
        Assert.Equal(1.25f, board.View.Zoom);
        Assert.Equal(280, (315 - board.View.X) / board.View.Zoom, 2);
        Assert.Equal(250, (280 - board.View.Y) / board.View.Zoom, 2);
    }

    /// <summary>Reports both ends of a connection, its drop point, and activation on the next frame.</summary>
    [GuiFact]
    public void ReportsConnectDropAndActivation()
    {
        using var board = new Board();
        board.MoveTo(90, 70);
        var join = Assert.Single(board.Drag(90, 112, 95, 270));
        Assert.Equal((CuiBoardEventKind.LinkCreated, 1, 3), (join.Kind, join.Value.First, join.Value.Second));
        Assert.Empty(board.Events);

        board.MoveTo(90, 70);
        var drop = Assert.Single(board.Drag(152, 70, 300, 250));
        Assert.Equal((CuiBoardEventKind.LinkDropped, 1, 300f, 250f),
            (drop.Kind, drop.Value.First, drop.Value.X, drop.Value.Y));
        Assert.Empty(board.Events);

        board.Click(90, 270);
        board.Key(2); // Enter
        board.Draw();
        var activation = Assert.Single(board.Events);
        Assert.Equal((CuiBoardEventKind.Activated, 3), (activation.Kind, activation.Value.First));
        board.Draw();
        Assert.Empty(board.Events);
    }

    /// <summary>Keeps one UTF-8 label change, and discards a cancelled draft.</summary>
    [GuiFact]
    public void RelabelCommitsUtf8AtCapacityAndCancels()
    {
        using var board = new Board
        {
            Link = new(Path: 1, Label: "join", EditableLabel: true, MaxLabelUtf8Bytes: 5)
        };
        board.Draw();
        board.Click(270, 70);
        board.Draw(window => window.InputText("ééa"));
        board.Draw(window => window.InputText("b"));
        board.Key(2); // Enter
        Assert.Empty(board.Events);
        board.Draw();
        var change = Assert.Single(board.Events);
        Assert.Equal((CuiBoardEventKind.LabelChanged, 7, "ééa"),
            (change.Kind, change.Value.First, change.Value.Text));

        board.Link = board.Link with { Label = change.Value.Text };
        board.Draw();
        board.Click(270, 70);
        board.Draw(window => window.InputText("draft"));
        board.Key(3); // Escape
        board.Draw();
        Assert.Empty(board.Events);
    }

    private sealed class Board : IDisposable
    {
        private readonly CuiWindow window = new("Board binding", 640, 480, CuiRenderer.Software, continuous: true);
        private CuiRectangle bounds;
        private float x = -1;
        private float y = -1;

        internal CuiNodeView View { get; private set; } = new(0, 0, 1);
        internal CuiBoardRect First = new(40, 40, 100, 60);
        private CuiBoardRect second = new(400, 40, 100, 60);
        private CuiBoardRect third = new(40, 240, 100, 60);
        internal CuiBoardItemOptions FirstOptions { get; set; } = new();
        internal CuiBoardLinkOptions Link { get; set; } = new(Path: 1, EndCap: 1);
        internal float Snap { get; init; }
        internal float MaximumZoom { get; set; }
        internal int[] SelectedItems { get; private set; } = [];
        internal int? SelectedLink { get; private set; }
        internal List<(CuiBoardEventKind Kind, CuiBoardEvent Value)> Events { get; } = [];
        internal bool MenuOpen { get; private set; }
        internal CuiBoardTarget Target { get; private set; }
        internal CuiMenuResult MenuResult { get; private set; }

        internal Board()
        {
            window.SetReducedMotion(true);
            Draw();
            Draw();
        }

        internal void Draw(Action<CuiWindow>? input = null)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(bounds.X + x, bounds.Y + y);
            input?.Invoke(window);
            window.BeginColumn();
            Assert.True(window.BeginBoard("board", View, 1, 0, 2, 360, 0, MaximumZoom, Snap, 1));
            Events.Clear();
            foreach (var kind in Enum.GetValues<CuiBoardEventKind>())
                while (window.BoardEvent(kind, out var report))
                    Events.Add((kind, report));
            Item(1, ref First, FirstOptions);
            Item(2, ref second, new());
            Item(3, ref third, new());
            SelectedLink = window.BoardLink(7, 1, 2, Link) ? 7 : null;
            SelectedItems = new[] { 1, 2, 3 }.Where(window.IsBoardItemSelected).ToArray();
            View = window.EndBoard();
            window.TrackLastControl("board");
            MenuOpen = window.BeginBoardMenu("board", true, out var target);
            Target = target;
            MenuResult = window.EndBoardMenu([new(CuiMenuEntryKind.Action, "action", "Board action")], null);
            window.EndColumn();
            window.Present();
            bounds = window.GetControlRectangle("board");
        }

        private void Item(int id, ref CuiBoardRect rect, CuiBoardItemOptions options)
        {
            if (window.BeginBoardItem(id, ref rect, options))
            {
                window.Text($"Item {id}");
                window.EndBoardItem();
            }
        }

        internal void MoveTo(float toX, float toY)
        {
            (x, y) = (toX, toY);
            Draw();
            Draw();
        }

        internal void Click(float atX, float atY) => Drag(atX, atY, atX, atY);

        internal void RightClick(float atX, float atY)
        {
            MoveTo(atX, atY);
            Draw(w => w.SetRightButton(true));
            Draw(w => w.SetRightButton(false));
            Draw();
        }

        internal (CuiBoardEventKind Kind, CuiBoardEvent Value)[] Drag(
            float fromX, float fromY, float toX, float toY)
        {
            MoveTo(fromX, fromY);
            Draw(w => w.SetLeftButton(true));
            for (int step = 1; step <= 6; step++)
            {
                x = fromX + (toX - fromX) * step / 6;
                y = fromY + (toY - fromY) * step / 6;
                Draw();
            }
            Draw(w => w.SetLeftButton(false));
            var released = Events.ToArray();
            Draw();
            return released;
        }

        internal void Key(int key) => Draw(w =>
        {
            w.SetKey(key, true);
            w.SetKey(key, false);
        });

        public void Dispose() => window.Dispose();
    }
}
