# Test speech and braille output

The [browser tests](web-widgets.md#verify-the-controls) check the controls and the accessibility tree.
Use the [Linux launcher](../../../../tests/native/wasm/assistive.mjs) to check what the Orca screen reader sends to a speech synthesizer and a braille display.

## Prepare a private session

Use a Linux account that can start a user namespace with Bubblewrap.
Use a working directory outside `/tmp`, `/run` and `/var/lib`. The launcher replaces those directories with temporary file systems.
Install the following tools in the test environment. They are not SDK dependencies.

- Node.js, Playwright and its Chromium and Firefox browsers with desktop dependencies
- Bubblewrap, `dbus-run-session`, Xvfb, `xvfb-run`, Xauth, Openbox and xdotool
- AT-SPI, GSettings with GNOME schemas and Orca with its Python bindings for Speech Dispatcher and BrlAPI
- Speech Dispatcher with the eSpeak NG module and ALSA file and null devices
- BRLTTY with its virtual display driver and the `en-nabcc` computer braille table

Use the [browser test directory](web.md#test-the-browser-host) with the SDK host files, `server.mjs`, `specialized.wasm`, `editors.wasm`, `formfields.wasm` and `filesystem.wasm`.
Copy `tests/native/wasm/assistive.mjs` and the complete `tests/native/wasm/assistive/` directory there.
Use the English interface and the default Orca profile. Run this command in that directory.

```sh
node assistive.mjs
node assistive.mjs 40
```

The launcher creates a private X display, D-Bus session, home directory, network namespace and device directory.
The test server listens on loopback. The browsers have separate profiles. The launcher passes no desktop session or audio socket to the test.
Use the launcher for all keyboard tests. The trace sends keyboard input to the active X window.
It puts only temporary test paths on the private X clipboard. It checks the active picker window before it pastes a path.

## Check the results

The [output devices](../../../../tests/native/wasm/assistive/devices.mjs) record the speech requests that Orca sends through the Speech Synthesis Interface Protocol.
Speech Dispatcher sends synthesized audio to a temporary file. The test checks for nonzero audio samples from each browser run.
BRLTTY sends text and dot patterns to a virtual display with 64 cells by default. The second command selects 40 cells.
For long lines, the test pans to the next window. It accounts for a partial word that Orca repeats after a pan.

The [keyboard trace](../../../../tests/native/wasm/assistive/trace.mjs) starts a new observation before each action.
It checks both output streams for the expected control and value.

| Action | Expected result |
| --- | --- |
| Focus Gain and press Right | Orca reports 3 dB. The display shows `Gain 3 dB` with the expected dot patterns. |
| Press Tab, End and Shift+Tab | Pan reaches 5. Focus returns to Gain at 3 dB. |
| Navigate the tree grid | The row changes. The active cells identify Name with Ada and City with Bonn. |
| Open an editor, insert a draft as a text event and cancel | The committed value stays intact. The adapter does not publish the draft. Ordinary editors still permit the user's keyboard echo. |
| Type a verification code one key at a time and press Tab | Orca identifies a protected field and reports the width in pixels after Tab. |
| Type in the masked text field and press Shift+Tab | Focus returns to Count. Neither protected field sends the typed characters to speech or its value to braille. |
| Press F4 to open a local file | The [file trace](../../../../tests/native/wasm/assistive/files.mjs) selects a test file in the system dialog. Pressing F4 again and then Escape keeps that selection. Home announces the file. Enter reads it. |
| Export the file | The reader reports the suggested name and the commands in the export dialog. Tab and Shift+Tab move between commands. Escape cancels. A second export must preserve all bytes. |
| Press Shift+F4 and open a nested file | Select the temporary directory in the system dialog. Confirm the directory in the browser. Orca identifies Notes as a folder. The nested file and the file at the root have the same name and different sizes. |

Chromium uses its native save dialog to write into the private file system. Firefox supplies a download.
The trace compares the exported file with the input and checks the corresponding [FPAS reply](../../std/ui/gui/browser-files.md#handle-the-result).
Both speech and braille must report the byte count, cancellation and the result of the export.
The trace checks that Orca sends each result to the synthesizer once.
The folder test checks the random directory name in the picker and in the browser prompt.
It checks focus on Cancel and then Upload before it confirms the selection on the private loopback site.
A different dialog title, language or control order can cause the test to stop.
Expect a pass line for each browser with its version and audio byte count.

These checks cover the tested Orca configuration and computer braille table.
They do not assess pronunciation, perceived clarity, a physical display or another screen reader.
