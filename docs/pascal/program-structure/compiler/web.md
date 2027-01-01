# Browser programs

Build the [Field notes example](../../../../examples/std/ui/gui/browser.fpas) with an installed FPAS SDK.
Copy the SDK's `web/` directory to a new directory named `site`.
Keep the CUI license and the component notices from `LICENSE/` with your distribution.
From the checkout, run these commands with the SDK on your path.

```sh
fpas check --target web-wasm32 examples/std/ui/gui/browser.fpas
fpas build --target web-wasm32 examples/std/ui/gui/browser.fpas site/main.wasm
```

Serve `site` over HTTP on localhost or over HTTPS. Open [index.html](../../../../src/web/index.html).
Serve `.mjs` as JavaScript and `.wasm` as `application/wasm`.
Use a browser with WebAssembly exception handling and tail calls. Applications need no C compiler, WASI host, SIMD or GPU API.

## Drive the session

Call `await mount(canvas, program, options)` from [host.mjs](../../../../src/web/host.mjs) to embed an application.
Give the canvas a CSS size. Pass a URL or compiled module for `program`.
Optional settings select a matching `core` module, a millisecond `clock`, a `clipboard` object and an `onError` callback.
The result exposes `renderer`, `frames`, `workers`, `idle`, `closed` and an idempotent `close()`.
Read `memoryBytes` for current UI linear memory plus the last size reported by each active worker.
Read `peakMemoryBytes` for the largest sampled sum, including after close.
Workers report their memory size with each reply. A worker that has yet to reply contributes zero.
The sample excludes JavaScript objects, graphics resources and transient peaks between reports.

Keep the model, update and view functions common to both targets.
Use `Gui.Run` on the desktop. On the web, keep an MVU session and pending messages in program variables.
The program body calls `Gui.Step` on each entry. Global initializers run once.
This entry point provides a padded, scrollable root.

For a view that fills the canvas and manages its own scroll areas, use `Gui.StepWithSubscriptions`.
Keep `Input: Gui.BrowserState of [Message]` in a program variable initialized with `Gui.BrowserState()`.
Pass `var Session`, `Describe`, `var Input` and `Subscribe`, in that order.
The [subscription selector](../../std/ui/gui/subscriptions.md) returns the sources for the committed model.
The browser host retains timer deadlines, sends viewport and focus changes, checks primary shortcuts and admits worker replies.
It schedules the next active timer through CUI. It dispatches the messages only after successful presentation.
Use one browser entry point per session.
The [window adapter](../../../../src/fpas/std/ui/window/web.fpas) reads the current phase.

| Export | Operation |
| --- | --- |
| `fpas_start` | Start the session. |
| `fpas_event` | Accept one queued event. After successful presentation, dispatch the pending [messages](../../../../src/fpas/std/ui/gui/host/session/messages.fpas) in order. |
| `fpas_frame` | Build the view and render a software frame. |
| `fpas_close` | Close the session and release its managed state. |
| `fpas_error` | Read the last failure as a pointer to a length and UTF-8 bytes. Zero means success. |

The [input adapter](../../../../src/web/input.mjs) queues pointer, wheel, key, focus and text events.
Pass `touchScroll: true` to `mount` and set `touch-action: none` on the canvas to scroll with one finger.
Vertical swipes scroll the area under the first contact. Tap to activate a control.
Drag horizontally or hold for 220 ms before dragging to manipulate a widget.
Without this option, touch pointers follow the same input path as the mouse.
It commits composed text at the end of composition and ignores stale paste replies.
The host processes accessible clicks in order, even when two arrive before one frame.
It checks each target again before applying a choice or sending Enter. A later button cannot take the earlier key press.
The file picker opens during the original user action.
Resize and scale changes update the surface before the next batch.
The host copies RGBA8 pixels to Canvas 2D and schedules a frame on input, redraw or a CUI deadline.
An idle session has no pending timer or animation frame.
CUI follows the browser's `prefers-reduced-motion` setting. Changes take effect during the session.
The [number formatter](../../../../src/web/numbers.mjs) uses CUI precision and rounding for chart axes, toolbars and numeric fields.

The [view adapter](../../../../src/fpas/std/ui/gui/rendering/browser.fpas) calls the same [frame renderer](../../../../src/fpas/std/ui/gui/rendering/frame.fpas) and [view dispatcher](../../../../src/fpas/std/ui/gui/rendering/dispatch.fpas) as the desktop.
Use slash-separated control paths for focus and scroll requests.
Editor buffers and textures belong to the session. The browser has no native window handle.
Each input event must fit in 65535 UTF-8 bytes. The surface allows up to 8192 pixels per side and 16777216 pixels total.

## Use browser services

The [control adapter](../../../../src/web/widgets/controls.mjs) sets the accessible name of the keyboard input to the focused control.
The [accessibility tree](../../../../src/web/widgets/accessibility.mjs) exposes headings, text, buttons, chips, checkboxes, switches, radio buttons, sliders, text inputs, text areas, search fields, dropzones and avatar uploads.
It updates names, roles, selection, slider values and disabled states after each frame.
An open dialog, sheet or command palette hides background controls from the tree.
Activating a button requests focus in CUI. The host sends Enter after a frame confirms the control still owns focus.
Pass `label(kind, key, id)` to return a localized name. The key is the CUI ID suffix or caption. The numeric ID includes the scope.
Return an empty string to use the control label, placeholder or key. Other controls use the canvas label.
The host sets `aria-activedescendant` on the shared keyboard input to identify the focused control or highlighted item.
Verification codes and masked text fields take focus in a native password input. The browser then reports a protected entry to the screen reader.
The [input adapter](../../../../src/web/input.mjs) clears the browser value after each committed input event.
The adapter keeps private input and uncommitted grid drafts out of the tree.
It reads the palette query to match the visible command order.

- The [choice adapter](../../../../src/web/widgets/choices.mjs) exposes tabs, segments, radio cards, toggle groups, selects, number fields, ratings, range sliders, links, list items and accordions.
  Use the arrow keys to change a value. On a range slider, press Space to switch ends.
  A select lists the matching options while it is open. Enter accepts the highlighted option.
  A rating has no CUI keyboard targets. An assistive client can focus a star, use the arrows to change the rating and press Space to clear it.
- The [collection adapter](../../../../src/web/widgets/collections.mjs) exposes tree levels, expansion, column headers, sort direction, row selection and cells.
  A selectable table exposes its rows as keyboard targets. A virtual grid uses one target.
  Use Home and End to move the grid cursor. Space toggles selection when the grid permits it.
  The grid reports its full row count including the header. Only rows submitted by CUI have DOM nodes.
- The [status adapter](../../../../src/web/widgets/announcements.mjs) exposes progress, meters, alerts, badges, navigation links, breadcrumbs and theme controls.
  The [command palette](../../../../src/web/widgets/palette.mjs) exposes a list of matching commands. Press Escape to cancel or activate a result directly.

See [Browser widgets](web-widgets.md) for cell editing, nested controls, media and the browser tests.
The tree skips hidden columns and rows outside the submitted range. Partly clipped cells can still have nodes.
Keep the adapter and the CUI binary together. The adapter uses the scoped IDs and wasm32 field offsets of the packaged CUI revision.

The [file adapter](../../../../src/web/files.mjs) routes browser drops to the canvas in CSS coordinates.
A [dropzone](../../std/ui/gui/capture.md) filters extensions and sends accepted names to FPAS in order.
Pass `browse: true` to open a multiple file picker when a dropzone sends `Browse`.
Alternatively, call `openFiles(x, y, accept)` from a user gesture. Pass canvas coordinates and extensions such as `png;jpg`.
The picker resolves to a list of files. Cancellation or session shutdown returns an empty list.
A denied or unavailable picker rejects the call. Use `onFileError(error)` for automatic browsing or invalid drops.
Pass `onFiles(files, x, y)` to receive the original browser files before CUI filters their names.
A dropzone receives names. [File controls](web-widgets.md#select-files) list the latest batch with its sizes and modification times.
Use `openFolder()` during a user action to list files in a folder when the browser supports directory inputs.
A batch accepts up to 64 files or 1024 files from one folder and 65535 UTF-8 bytes of relative paths including terminators.
Set `fileAccess: true` to let the UI [read selected files and request exports](../../std/ui/gui/browser-files.md).
A CUI path identifies an entry within the selection. It does not give the program an operating system path.
The host delivers one drop per frame to preserve consecutive batches.

An [avatar upload](../../../../src/web/avatar.mjs) accepts one image. The browser decodes it locally with `createImageBitmap`.
Use an image of at most 16 MiB and 4096 pixels per side. The host scales the longer side to at most 1024 pixels.
The host checks the target again after decoding. Closing the session or selecting another image for the same control discards a pending result.
If decoding fails, the host keeps the current texture and reports the error through `onFileError`.

Call `fullscreen(true)` from a user gesture to present the canvas. Use `fullscreen(false)` to leave fullscreen.
Handle rejected promises when the browser denies access. Use `close()` to end the session.
The host cannot minimize or move the browser window.

## Run background jobs

Use [MVU commands and subscriptions](../../std/ui/mvu.md#deferred-work) with a named worker routine.
The [semantic check](../../../../src/fpas/compiler/compiler/semantic/driver/workers.fpas) checks captures and reply types.
Use values such as numbers, strings, arrays and records. Keep C pointers, owned resources, host handles and other callables out of captures.
Each worker runs the same program in a fresh instance. Its globals are independent. Keep initialization free of UI side effects.

The [session adapter](../../../../src/fpas/std/ui/gui/host/session/workers.fpas) claims jobs and submits their replies to MVU after presentation.
The [scheduler](../../../../src/web/jobs.mjs) starts up to four [module workers](../../../../src/web/worker.mjs) on demand.
It allows 64 outstanding jobs per session. A synchronous session starts no worker.
The [transfer code](../../../../src/web/transfer.mjs) copies reachable values using compiler-generated field maps.
Each packet can hold up to 65536 objects and 32 MiB of object data.
Messages carry a protocol version, session, work kind, ID, generation and sequence number.
The host retains one packet per worker until admission. Cancellation terminates the worker and discards queued replies.

For long streams, pass `Mvu.Generate(Next)` directly to `Command.StartStream` or the `Work` field of a subscription.
The worker calls the named producer once per index. It returns control to the browser and waits for admission before it advances.
This works with or without WebAssembly JavaScript Promise Integration (JSPI).
Keep the worker session alive across event entries. Use `Gui.Step` as in the [job fixture](../../../../tests/fpas/compiler/wasm/jobs.fpas).

For ordinary `Emit` callbacks, engines with JSPI suspend a stream at each progress report.
Other engines buffer a burst of up to 32 MiB and 65536 objects per worker across all pending packets, including the final reply.
Overflow fails the session.
A denied worker launch during startup rejects `mount`.
Later errors close the session and call `onError`.

## Select a renderer

The host uses software rendering by default.
To request WebGL2, pass `{renderer:'webgl2'}` as the third argument to `mount`.
Read `app.renderer` on the returned object to check the active renderer.
The [WebGL2 presenter](../../../../src/web/webgl.mjs) draws to a separate canvas with [CUI shaders](../../../../src/web/shaders.mjs).
It uploads vertex and index buffers, clips each batch and blends premultiplied colors.
It accepts R8 atlas regions with a row stride and RGBA8 images.

The software renderer retains the textures for fallback.
If WebGL2 is unavailable or the context fails, the host uses software for the rest of the session.
It presents the completed CUI frame without replaying the input batch.
This selection is independent of the [SIMD128 profile](wasm.md#simd128).

## Link the modules

The [loader](../../../../src/web/core.mjs) creates one CUI instance per application.
The [widget bridge](../../../../src/web/widgets.c) reads the CUI frame state for the browser controls.
The [bridge](../../../../src/web/bridge.c) owns memory, the function table, the allocator, the mailbox and clipboard storage.
The [compiler bindings](../../../../src/fpas/compiler/compiler/backend/wasm/web/bindings.fpas) write five little-endian 32-bit words in `FPASWEB2`.
They specify the ABI revision, initial page count, data offset, stack offset and table size.
Static data starts at 1 MiB. The preceding region holds diagnostics, global roots, worker pins and the shadow stack.
The loader checks revision `0x01060005` before opening CUI. It reserves four initial heap pages.
When no free block fits, the [page supplier](../../../../src/fpas/compiler/compiler/backend/wasm/heap.fpas) requests an aligned region with `web_pages`.
A link at the previous cursor lets the collector skip CUI allocations. The owner releases all regions at shutdown.
The heap, CUI and renderer share the 256 MiB memory limit in each instance.

The application imports the CUI memory, indirect table, allocator and [reachable widget functions](../../../../src/fpas/compiler/compiler/backend/wasm/web/foreign.fpas).
It imports `browser.clock`, `browser.exchange` and immutable `layout` globals for relocation.
The loader uses `fpas_alloc` only to receive a worker packet. Do not call it from application code.
Each C callback has its own table slot and argument window.
The host recreates borrowed views after memory growth. It destroys the context before clearing callback slots and freeing the arena.

## Test the browser host

Run the [compiler tests](../../../../tests/fpas/compiler/conformance/build/wasmbrowser.fpas) with `fpas test --filter Wasm --timeout-ms 600000 tests/fpas/compiler/unit/compiler-tests.fpasproj`.
Each test that builds a group of widgets needs time to compile both profiles.
Use Clang and wasm-ld 21.1.8 on the path. Run `fpas sdk web` in the checkout.
The [web build](../../../../src/fpas/compiler/compiler/cli/commands/sdk/cui/web.fpas) compares the result with the packaged module and builds the [C caller](../../../../tests/native/wasm/caller.c).
Use `fpas sdk web --update` only to replace the bundled module after a source change.

Use an isolated test directory with the SDK web files and `caller.wasm` from `.bootstrap/build/linux/cui-web/` or `.bootstrap/build/windows/cui-web/`.
Build the [callback fixture](../../../../tests/fpas/compiler/wasm/browser.fpas), [job fixture](../../../../tests/fpas/compiler/wasm/jobs.fpas) and example for `web-wasm32` as `browser.wasm`, `jobs.wasm` and `sample.wasm` there.
Build the [control fixture](../../../../tests/fpas/compiler/wasm/interaction.fpas) as `interaction.wasm`. Copy the [interaction tests](../../../../tests/native/wasm/interaction.mjs) to the same directory.
Build the [collection fixture](../../../../tests/fpas/compiler/wasm/collections.fpas) as `collections.wasm`. Copy the [navigation tests](../../../../tests/native/wasm/navigation.mjs) to the same directory.
Add the [widget fixtures and browser cases](web-widgets.md#verify-the-controls). Keep the `cases/` and `widgets/` subdirectories.
Build and run the same fixtures with the native target to check model changes with the headless CUI driver.
Add the four [vector modules](wasm.md#simd128) to the same directory.
Copy the [browser runner](../../../../tests/native/wasm/browser.mjs), [test server](../../../../tests/native/wasm/server.mjs), [ABI probes](../../../../tests/native/wasm/probe.mjs), [graphics tests](../../../../tests/native/wasm/graphics.mjs) and [profile measurements](../../../../tests/native/wasm/profiles.mjs) there.
With Playwright, Chromium and Firefox available, run `node browser.mjs` there.
Repeat with `--release`. Run `node browser.mjs --hardware` to check the reported adapter without forcing a software driver.
On Linux, run the [Orca and braille tests](web-assistive.md) in a private desktop session.
