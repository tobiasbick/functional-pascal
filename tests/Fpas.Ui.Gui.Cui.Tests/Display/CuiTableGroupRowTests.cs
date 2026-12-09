// [Documentation](../../../docs/ui/gui/data-display/table.md#group-rows)
using Fpas.Ui.Gui.Cui.Widgets.Collections;

namespace Fpas.Ui.Gui.Cui.Tests.Display;

/// <summary>Checks table group header rows that fold the rows under them.</summary>
public sealed class CuiTableGroupRowTests
{
    private const int Enter = 2, Space = 6, Left = 7, Right = 8;

    private static readonly CuiTableColumn[] Columns = [new("Name", 1, 1, 0, false), new("Size", 1, 1, 2, false)];

    /// <summary>A click folds and unfolds the group, and the group's rows follow its model state.</summary>
    [GuiFact]
    public void ClickFoldsTheGroup()
    {
        using var window = new CuiWindow("Table groups", 480, 360, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        bool open = true;
        Draw(window, ref open, -1, -1, false);
        Draw(window, ref open, -1, -1, false);
        float below = window.GetControlRectangle("other").Y;
        Assert.True(below > window.GetControlRectangle("fruit-pear").Y);

        Click();
        Assert.False(open);
        Draw(window, ref open, -1, -1, false);
        Assert.True(window.GetControlRectangle("other").Y < below);

        Click();
        Assert.True(open);

        void Click()
        {
            var box = window.GetControlRectangle("fruit");
            float x = box.X + box.Width / 2, y = box.Y + box.Height / 2;
            Draw(window, ref open, x, y, false);
            Draw(window, ref open, x, y, true);
            Draw(window, ref open, x, y, false);
        }
    }

    /// <summary>Enter and Space toggle a focused group header, Left closes and Right opens it.</summary>
    [GuiFact]
    public void KeysFoldTheFocusedGroup()
    {
        using var window = new CuiWindow("Table group keys", 480, 360, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        bool open = true;
        Draw(window, ref open, -1, -1, false, focus: true);
        Draw(window, ref open, -1, -1, false);
        Assert.True(window.ControlFocused("fruit"));

        Press(Left);
        Assert.False(open);
        Press(Left);
        Assert.False(open);
        Press(Right);
        Assert.True(open);
        Press(Enter);
        Assert.False(open);
        Press(Space);
        Assert.True(open);
        Assert.True(window.ControlFocused("fruit"));

        void Press(int key) => Draw(window, ref open, -1, -1, false, key: key);
    }

    /// <summary>A disabled group header ignores the pointer and takes no keyboard focus.</summary>
    [GuiFact]
    public void DisabledGroupKeepsItsState()
    {
        using var window = new CuiWindow("Table group disabled", 480, 360, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        bool open = true;
        Draw(window, ref open, -1, -1, false, enabled: false, focus: true);
        Draw(window, ref open, -1, -1, false, enabled: false);
        var box = window.GetControlRectangle("fruit");
        float x = box.X + box.Width / 2, y = box.Y + box.Height / 2;
        Draw(window, ref open, x, y, true, enabled: false);
        Draw(window, ref open, x, y, false, enabled: false, key: Enter);
        Assert.True(open);
        Assert.False(window.ControlFocused("fruit"));
    }

    private static void Draw(CuiWindow window, ref bool open, float x, float y, bool down,
        bool enabled = true, bool focus = false, int key = 0)
    {
        Assert.True(window.NextFrame());
        window.MovePointer(x, y);
        window.SetLeftButton(down);
        if (key != 0)
        {
            window.SetKey(key, true);
            window.SetKey(key, false);
        }
        window.BeginColumn();
        window.BeginTable("files", Columns, 0, 0, true, false, false, true, -2, false, -1, null);
        open = window.BeginTableGroupRow("fruit", open, enabled, focus, true);
        window.TableCell("Fruit");
        window.TableCell("2");
        window.EndTableRow();
        if (open)
        {
            Row("fruit-apple", "Apple");
            Row("fruit-pear", "Pear");
        }
        Row("other", "Other");
        window.EndTable();
        window.EndColumn();
        window.Present();

        void Row(string id, string name)
        {
            window.BeginTableRow(id, false, true, false, true);
            window.TableCell(name);
            window.TableCell("1");
            window.EndTableRow();
        }
    }
}
