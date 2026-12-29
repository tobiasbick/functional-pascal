# App chrome

Run `desktop` or select **App chrome**. This additional page combines CUI editor and docking examples from `tests/component_shots.c`.
In a browser, the editor, docking panes, split view and title bar tools work inside the tab.
The browser disables native window commands, software thread selection and direct clipboard commands.
Use the browser keyboard shortcuts to copy and paste text in input fields.
The [editor](../src/pages/desktop/editor.fpas) includes menus, a toolbar, document tabs and a status bar.
Toggle formatting, reorder or close tabs and change the indentation, encoding or language.
The code is a static preview. File and edit commands do not change files.

The inspector edits position, rotation, shader, base color, roughness and shadows.
Use the log toolbar to filter, search, copy or clear timestamped entries.

Drag a [workspace](../src/pages/desktop/workspace.fpas) tab to dock a panel. Use the toolbar to reopen closed panels or reset the layout.
Below 620 points of content width, the workspace stacks two tab groups. Below 440 points, the split view stacks its panes.
Select an object, edit the sample material or clear the log. Drag the divider in the split view.
Both segments of the example title bar share the same top edge and height. The example has no window buttons.
On the desktop, the window controls below it operate on the gallery window.
Select **Fullscreen** and then **Read state**. On Linux, wait for the window manager to apply the change.
**Read placement** shows the bounds and state for **Restore**.
Select **1 thread** or **4 threads** to change software drawing. GPU renderers ignore the request.

Set `FPAS_GALLERY_FULLSCREEN=1` to start the gallery in fullscreen mode.
Set `FPAS_GALLERY_DISPLAY=1` to print whether the native backend supplied a display connection.
The [host](../src/app/host.fpas) never stores the connection.

**Copy path** replaces the system clipboard text. **Paste text** shows the current clipboard text.
Leaving App chrome clears the pending command. The gallery ignores replies when it has no pending command.
The [command test](../tests/support/chrome.fpas) supplies synthetic replies and leaves the system clipboard alone.

[Page](../src/pages/desktop/view.fpas) · [Model](../src/pages/desktop/state.fpas) · [Update](../src/pages/desktop/update.fpas)

![Editor, work panels and window commands](images/desktop.png)

The [Linux pixel test](../tests/pixels.fpas) compares the full page with the reviewed screenshot above.
Use the software renderer at 1240 × 1920 and scale 1. The original CUI gallery has no combined App chrome page.

[Gallery](../README.md#app-chrome)
