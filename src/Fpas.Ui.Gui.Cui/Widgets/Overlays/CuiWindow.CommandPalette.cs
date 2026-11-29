// [Documentation](../../../../docs/ui/gui/overlays/command-palette.md)
using Fpas.Ui.Gui.Cui.Widgets.Overlays;
using Fpas.Ui.Gui.Cui.Interop;

namespace Fpas.Ui.Gui.Cui;

public sealed partial class CuiWindow
{
    /// <summary>Consumes the native primary+K shortcut when an editor has no keyboard claim.</summary>
    /// <param name="open">Whether the palette is already open and owns the search field.</param>
    /// <returns>Whether this call consumed the shortcut.</returns>
    public bool CommandPaletteShortcut(bool open = false)
    {
        CheckFrame();
        return NativeMethods.PaletteShortcut(context, open ? 0 : shortcutEditor, open ? 1 : 0) != 0;
    }

    /// <summary>Draws CUI's searchable modal and returns the chosen command and visibility.</summary>
    /// <param name="id">Stable palette identity.</param>
    /// <param name="open">Current model visibility.</param>
    /// <param name="enabled">Whether the palette accepts input.</param>
    /// <param name="commands">Searchable entries in display order.</param>
    /// <param name="queryId">Inspection identity for the search field.</param>
    /// <param name="rowId">Maps command indices to inspection identities.</param>
    /// <returns>Proposed visibility, selection and filtered indices.</returns>
    public unsafe CuiPaletteResult CommandPalette(string id, bool open, bool enabled, CuiPaletteCommand[] commands, string queryId, Func<int, string> rowId)
    {
        CheckFrame();
        ArgumentNullException.ThrowIfNull(commands);
        int count = commands.Length;
        var titles = new string[count];
        var icons = new string?[count];
        var groups = new string?[count];
        var shortcuts = new string?[count];
        for (int i = 0; i < count; i++)
        {
            var cmd = commands[i];
            Utf8.Validate(cmd.Title, nameof(commands));
            if (cmd.Icon is not null) Utf8.Validate(cmd.Icon, nameof(commands));
            if (cmd.Group is not null) Utf8.Validate(cmd.Group, nameof(commands));
            if (cmd.Shortcut is not null) Utf8.Validate(cmd.Shortcut, nameof(commands));
            titles[i] = cmd.Title;
            icons[i] = cmd.Icon;
            groups[i] = cmd.Group;
            shortcuts[i] = cmd.Shortcut;
        }

        // Even an empty command set needs a non-null pointer to report the search field.
        var rows = open ? new int[Math.Max(1, count)] : [];
        int visible = open ? 1 : 0;
        uint owner;
        int selected, node, query;
        nint text;
        fixed (int* parts = rows)
            selected = NativeMethods.CommandPalette(context, Stable(id), ref visible, enabled ? 1 : 0,
                titles, icons, groups, shortcuts, count, out owner, out node, out query, parts, out text);
        TrackModal(id, owner);
        string typed = System.Runtime.InteropServices.Marshal.PtrToStringUTF8(text) ?? "";
        if (!open) return new(visible != 0, selected, [], typed);

        TrackControl(id, node);
        TrackControl(queryId, query);
        List<int> shown = [];
        for (int i = 0; i < count; i++)
        {
            if (rows[i] < 0) continue;
            TrackControl(rowId(i), rows[i]);
            shown.Add(i);
        }
        return new(visible != 0, selected, shown.ToArray(), typed);
    }
}
