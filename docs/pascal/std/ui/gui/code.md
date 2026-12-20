# Code and JSON

Import `Std.Ui.Gui.Code` as `Code`.
Use [CodeBlock](widgets/codeblock.md) for read-only source text.
Use [JsonView](widgets/jsonview.md) to explore a document and inspect parse errors.
Give each view a stable ID in its scope. Omit embedded null characters from all strings.

## Selection

Store the last `Code.Inspection` for each document. Pass it back as `Current` on the next frame.
The view sends a message when validity or selection differs from this value.
The initial value assumes valid JSON and no selection.
CUI retains the expansion state and the selection for the ID. Use a new ID for a different document.

A selected `Code.Node` contains a path and a value. The root path is empty.
A path such as `authors[0].name` identifies an array element and a property.
CUI decodes strings and preserves JSON text for objects and arrays.

[Public types](../../../../../src/fpas/std/ui/gui/code.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/code/widgets.fpas) ·
[Native checks](../../../../../tests/native/gui/codechecks.fpas)
