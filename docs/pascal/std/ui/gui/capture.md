# Std.Ui.Gui.Capture

Import this unit as `Cap`. Give each target a stable ID within its scope.

[Dropzone](widgets/dropzone.md) and [AvatarUpload](widgets/avatarupload.md) send
`Cap.Event.Browse` for a click. The application decides how to select a file.
For a drop, `Cap.Event.Files(Paths)` contains copies of accepted UTF-8 paths in drop order.
Check file contents and size before use. An extension filter only checks the name.

The window keeps the avatar texture under the scoped ID across page changes.
CUI releases the old texture when it replaces the image. The renderer releases
the remaining textures when the window closes.

[SignaturePad](widgets/signaturepad.md) sends a `Cap.Ink` snapshot after an edit.
`Points` stores coordinates relative to the original pad. Each entry in `Ends`
is the exclusive end index of a stroke. For example, `[2, 4]` describes two
strokes with two points each. Clear sends two empty arrays.

[Types](../../../../../src/fpas/std/ui/gui/capture.fpas) ·
[Native calls](../../../../../src/fpas/std/ui/gui/capture/native.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/capture/widgets.fpas) ·
[Behavior tests](../../../../../tests/native/gui/capturechecks.fpas)
