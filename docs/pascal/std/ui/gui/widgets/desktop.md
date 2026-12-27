# Desktop

Use `View.Desktop` to build an editor around a document or workspace.
Use the [split view](../layout.md) for two panes with one divider.
See [Editing tools](../editors.md) for property fields, profiling, curves, gradients and timelines.

![Editor toolbar and document tabs](../images/desktop.png)

## Example

```pascal
program EditorTabs;

uses Std.Ui.Gui.Desktop as Desk;
uses Std.Ui.Gui.Views as Views;

type View = Views.View of int64;

function SelectTab(Value: Desk.Event): int64;
begin
  return case Value of
    when Desk.Event.Documents(const Index: int64, _, _, _): Index;
    when Desk.Event.Invoke(_), Desk.Event.Panel(_, _), Desk.Event.ResetDone, Desk.Event.Properties(_), Desk.Event.ClearLog, Desk.Event.Flame(_), Desk.Event.Curve(_), Desk.Event.Gradient(_), Desk.Event.Timeline(_, _): -1;
  end case;
end function;

begin
  const Tabs: array of Desk.Tab := [
    Desk.Tab(Title := 'Notes'),
    Desk.Tab(Title := 'Draft', Dirty := true)
  ];
  const Sample: View := View.Desktop(
    Desk.Scene(Id := 'documents', Content := Desk.Item.Documents(Tabs, 0), Changed := SelectTab)
  );
end;

end program;

```

## Actions and documents

- Use `Item.Menus` for named menus and `Item.Tools` for a toolbar.
  Each enabled action sends `Event.Invoke(Key)`. Update the checked state in the model.
  An empty action separates commands. Shortcut labels do not register keyboard shortcuts.
- Use `Item.Status` for messages and commands. An empty key makes a status label passive.
  Set `Spacer` to align subsequent items to the right. A nonnegative progress fraction draws a meter before the spacer.
- Give each document a unique title. Supply a nonempty array and a valid zero-based selection.
  A negative close or move index means no change. Apply the move first.
  Remap the original close index through the move, then close that tab and adjust the selection.
  CUI reports the selected index after the move.

## Docking

Give `Item.Workspace` a positive height and one child for each panel, including closed panels.
Use the same panel titles in the initial layout, for example `dock1 h0.4([Files],[Editor])`.
Drag a panel tab to dock it. Drag the divider to resize the panes.
CUI retains the layout by scoped ID. Commit `Event.Panel` changes to the corresponding `Tab.Open`.
Set `Reset` to reload the layout and clear it on `Event.ResetDone`.

The [inspector](../../../../../../src/fpas/std/ui/gui/desktop/inspector.fpas) groups editable text, vectors, integers, real numbers, switches, colors and choices.
Supply two to four components per vector and a valid zero-based choice index.
Commit the groups from `Event.Properties` to retain edits and expansion state.

The [log](../../../../../../src/fpas/std/ui/gui/desktop/log.fpas) shows timestamps, severity filters, search, follow, copy and clear.
Set each line's level from 0 to 4 for trace, debug, information, warning or error.
Clear the source lines when `Event.ClearLog` arrives.

## Window and clipboard

Supply a pending `Desktop.Command` in [Subscriptions](../subscriptions.md) through `WindowCommand`.
The GUI thread executes the request through `Std.Ui.Window` and dispatches the result through `Complete`.
Clear the pending command in that update to prevent repetition.
Use `Maximize`, `Minimize`, `Fullscreen`, `Restore` or `Move` for the current window.
`Fullscreen` keeps the display resolution. A repeated request has no effect.
`Restore` returns to the previous normal or maximized window. The window ignores move and maximize requests while fullscreen.
On X11 the window manager must support fullscreen.
`ReadWindowState` returns `Reply.State` with `WindowState.Normal`, `Maximized`, `Minimized` or `Fullscreen`.
On Linux, allow time for the window manager to apply a request.
`ReadPlacement` returns normal bounds and the state to restore (0 normal or 1 maximized).
`SetSoftwareThreads(1)` draws on the window thread alone. The software renderer limits the total to 1 through 32.
A `Done` reply confirms that the host sent the request. Vulkan ignores the thread count.
Use the coordinates only when `Positioned` is true. The window manager can ignore move requests.
`Copy` and `Paste` use `Std.Ui.Window` clipboard services. Handle `Unavailable` for failed reads and invalid copy text.

[Types](../../../../../../src/fpas/std/ui/gui/desktop.fpas) ·
[Renderer](../../../../../../src/fpas/std/ui/gui/desktop/widgets.fpas) ·
[Bindings](../../../../../../src/fpas/std/ui/gui/desktop/native.fpas) ·
[Window commands](../../../../../../src/fpas/std/ui/gui/desktop/host.fpas) ·
[Native checks](../../../../../../tests/native/gui/devchecks.fpas)
