// [Documentation](../../../docs/ui/gui/data-display/table.md)
using Fpas.Ui.Gui.Cui.Widgets.Collections;

namespace Fpas.Ui.Gui.Cui.Tests.Display;

/// <summary>Checks the table's descending-first headings and row reveal.</summary>
public sealed class CuiTableOrderTests
{
    /// <summary>The first click on a descending-first heading proposes high to low; another heading proposes low to high.</summary>
    [GuiFact]
    public void DescendingFirstHeadingStartsHighToLow()
    {
        using var window = new CuiWindow("Table order", 480, 320, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        CuiTableColumn[] columns = [new("Name", 1, 1, 0, true), new("Count", 1, 1, 2, true, DescendingFirst: true)];
        Draw(-1, false, -1, -1, false);
        Draw(-1, false, -1, -1, false);

        Assert.Equal(new CuiTableSort(1, true), Click("head-1"));
        Assert.Equal(new CuiTableSort(0, false), Click("head-0"));

        CuiTableSort Click(string heading)
        {
            var box = window.GetControlRectangle(heading);
            float x = box.X + box.Width / 2, y = box.Y + box.Height / 2;
            Draw(-1, false, x, y, false);
            Draw(-1, false, x, y, true);
            return Draw(-1, false, x, y, false);
        }

        CuiTableSort Draw(int sort, bool descending, float x, float y, bool down)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(x, y);
            window.SetLeftButton(down);
            window.BeginColumn();
            var proposed = window.BeginTable("people", columns, 0, 0, false, false, false, true, sort, descending, -1,
                index => "head-" + index);
            Row("ada", "Ada", "3");
            Row("bob", "Bob", "7");
            window.EndTable();
            window.EndColumn();
            window.Present();
            return proposed;
        }

        void Row(string id, string name, string count)
        {
            window.BeginTableRow(id, false, true, false, false);
            window.TableCell(name);
            window.TableCell(count);
            window.EndTableRow();
        }
    }

    /// <summary>A row below the viewport scrolls into view on the frame after the reveal request.</summary>
    [GuiFact]
    public void RevealRowScrollsTheBody()
    {
        using var window = new CuiWindow("Table reveal", 480, 360, CuiRenderer.Software, continuous: true);
        window.SetReducedMotion(true);
        CuiTableColumn[] columns = [new("Name", 1, 1, 0, false)];
        Draw(null);
        Draw(null);
        var table = window.GetControlRectangle("table");
        Assert.True(window.GetControlRectangle("row-25").Y > table.Y + table.Height);

        Draw("row-25");
        for (int frame = 0; frame < 4; frame++) Draw(null);
        var row = window.GetControlRectangle("row-25");
        table = window.GetControlRectangle("table");
        Assert.True(row.Y >= table.Y && row.Y + row.Height <= table.Y + table.Height + 0.5f);

        void Draw(string? reveal)
        {
            Assert.True(window.NextFrame());
            window.MovePointer(-1, -1);
            window.BeginColumn();
            window.BeginTable("long", columns, 2, 160, false, true, false, true, -2, false, -1, null, reveal);
            for (int index = 0; index < 30; index++)
            {
                window.BeginTableRow("row-" + index, false, true, false, true);
                window.TableCell("Row " + index);
                window.EndTableRow();
            }
            window.EndTable();
            window.TrackLastControl("table");
            window.EndColumn();
            window.Present();
        }
    }
}
