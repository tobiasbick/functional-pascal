# Read and save files in a browser

Use [Std.Ui.Gui.Files.Web](../../../../../src/fpas/std/ui/gui/files/web.fpas) with the `web-wasm32` target.
The browser gives the session a selection of files. It does not expose an operating system path.
Use the UI session to send requests and collect replies. Workers cannot use the selection.

## Enable file access

Follow [Browser programs](../../../program-structure/compiler/web.md) to prepare a copy of the SDK host.
Build the [file example](../../../../../tests/fpas/compiler/wasm/filesystem.fpas) in place of the sample program.

```sh
fpas build --target web-wasm32 tests/fpas/compiler/wasm/filesystem.fpas site/main.wasm
```

In `site/index.html`, use this body with a module script.
Serve the directory on localhost or over HTTPS.

```html
<body>
  <button id="files">Choose files</button>
  <button id="folder">Choose folder</button>
  <output id="error" role="status"></output>
  <canvas style="display:block;width:100%;height:90vh"></canvas>
  <script type="module">
    import {mount} from './host.mjs';
    const report = error => document.querySelector('#error').textContent = error.message;
    const app = await mount(document.querySelector('canvas'), 'main.wasm', {
      browse: true, fileAccess: true, onFileError: report
    });
    document.querySelector('#files').onclick = () => app.openFiles(-1, -1).catch(report);
    const folder = document.querySelector('#folder');
    folder.hidden = !('webkitdirectory' in HTMLInputElement.prototype);
    folder.onclick = () => app.openFolder().catch(report);
  </script>
</body>
```

Select `Browse` in the application. Choose a text file and open it with Enter or a double click.
The example shows the number of bytes. Select `Save as` to export the same bytes under a new name.

- Set `browse: true` to expose picker actions in the [file controls](files.md).
  With focus on the list, press F4 for files or Shift+F4 for a folder. A page button can call either picker directly during a user action.
- Set `fileAccess: true` to allow FPAS to read the selected bytes and request an export.
  Without this setting, the controls can list entries but byte requests return `Failure.Denied`.
- Use `onFileError` for invalid drops and errors from the built-in picker actions.
  Handle promise rejection for direct picker calls. Cancellation returns an empty list and keeps the previous selection.

## Use the selection

A drop or a file picker supplies up to 64 files. A folder picker uses `webkitdirectory` and accepts up to 1024 files.
The [input adapter](../../../../../src/web/files.mjs) removes the name of the selected root folder.
The list shows each folder that has at least one file below it. The browser does not supply empty folders.
The selection is a snapshot. Later changes on disk can cause a read to fail.

Use the exact case of the path from the control. For example, `./notes/day.txt`, `/notes/day.txt` and `notes/day.txt` refer to the same entry.
Each relative path can use at most 1021 UTF-8 bytes. All paths together can use at most 65535 bytes including terminators.
A selection with duplicate paths, conflicting file and folder names, empty components, `.`, `..`, backslashes or NUL fails as a unit.
Filters and hidden entry settings affect the list. They do not limit reads within the selection.

## List a folder

Call `Web.Entries(Path, Hidden)` on the UI thread to read a snapshot of the direct children of a selected folder.
Use `'.'` for the root. Set `Hidden` to `true` to include names that start with a dot.
The result is `None` if the folder is unavailable. An empty root returns `Some([])`.
Each `Web.Entry` contains `Name`, `Folder`, `Size` in bytes and `Modified` in Unix seconds.
The size and time are zero for folders. The list uses the same selection as the CUI file browser.
It needs no `fileAccess` permission. A read or save still requires that permission.

## Send a request

1. Import the unit as `Web` under `#if target.os = 'web'`. Use `Web.Request` as the custom host operation of the MVU session.
2. In the update function, return a command such as `Mvu.Command.Host(Mvu.HostRequest.Custom(Web.Request.Read(Path)))`.
   Use `Web.Request.Save(Path, Data)` to export an `array of uint8`. Mark the model as busy.
3. In the host callback, pass the custom request to `Web.Submit`. A return value of `false` means that the session did not accept the request.
   Allow only one request at a time, including replies that the program has yet to collect.
4. Call `Web.Take()` before `Gui.Step` on each entry. A completed request schedules a frame.
   During that frame, dispatch the reply to the session and clear the busy state in the update function.
   In the example, `Screen.Alert` announces the result without moving keyboard focus.
   Outside a frame, or while waiting, `Take` returns `None`.

The [file service](../../../../../src/web/file-access.mjs) reads a file only on request.
Each read or save accepts up to `Web.MaxBytes` (4 MiB), including binary data and empty files.
Replacing the selection invalidates pending reads and unclaimed read results. Closing the session discards the selection and pending replies.

## Handle the result

The [export dialog](../../../../../src/web/file-save.mjs) uses only the last component of the requested path as a suggested name.
The user chooses a destination for each export. A CUI save dialog alone only returns a name.

| Reply | Meaning |
| --- | --- |
| `Loaded(Data)` | The byte array contains the selected file. |
| `Saved` | The user chose `Save as…` and the browser closed the writable stream successfully. This action requires `showSaveFilePicker`. |
| `DownloadRequested` | The user chose `Download`. The browser does not report whether it wrote the file to disk. |
| `Failed(Reason)` | Handle `Cancelled`, `Denied`, `Unavailable`, `InvalidPath`, `TooLarge` or `Io`. A denied write never starts an automatic download. |

See the [permission tests](../../../../../tests/native/wasm/cases/file-permissions.mjs), [transfer tests](../../../../../tests/native/wasm/cases/file-access.mjs) and [screen reader tests](../../../program-structure/compiler/web-assistive.md).
