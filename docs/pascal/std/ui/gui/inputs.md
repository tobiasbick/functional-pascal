# Desktop inputs

Import `Std.Ui.Gui.Inputs` for field options, selection options, dates and colors.
Use [Views](views.md) for the controls.

## Text and codes

Set `FieldStyle.Badge` to show a label at the trailing edge of a text field.
Choose `FieldStyle.BadgeTone` from `Std.Ui.Gui.Feedback.Tone`. Empty text hides the badge.

Use [Field](widgets/field.md) for a labeled line, search or text area.
Set the mode with `Inputs.Kind`. Set the label, placeholder, hint and validation text with `Inputs.FieldStyle`.
Use [PasswordStrength](widgets/passwordstrength.md) with the same model value as a masked line.
Masking affects the display. The model still holds the string. Use sample values in examples.

[TagInput](widgets/taginput.md) sends a comma-separated string when the user commits or removes a tag.
[CodeInput](widgets/codeinput.md) sends partial changes. Its optional completion notice uses the native completion result.

Use a distinct ID for each editor. The host keys buffers by scope and ID.
During live resize, the host edits isolated copies and suppresses messages.
Use zero capacity for automatic growth. A positive capacity counts UTF-8 bytes including the terminator.
CUI can accept less text per edit when the current allocation is smaller than the limit.
The host rejects embedded NUL characters and values that exceed the limit.

## Pickers

[Select](widgets/select.md) sends an index. Set Searchable in `Inputs.SelectStyle` to filter the list.
[DatePicker](widgets/datepicker.md) sends a Gregorian `Inputs.Date`.
Use `Inputs.Today()` to read the current local day from CUI on the desktop or in a browser.
[NumberInput](widgets/numberinput.md) sends an accepted number in the specified range.
[ColorPicker](widgets/colorpicker.md) sends an `Inputs.Color` with red, green, blue and alpha channels.

## Smart inputs

- [InlineEdit](widgets/inlineedit.md) — Edit text in place.
- [Scrub](widgets/scrub.md) — Adjust a number by dragging.
- [MoneyInput](widgets/moneyinput.md) — Edit a currency amount.
- [ShortcutRecorder](widgets/shortcutrecorder.md) — Record a keyboard shortcut.
- [EmojiPicker](widgets/emojipicker.md) — Search and select an emoji.

[Smart input adapter](../../../../../src/fpas/std/ui/gui/inputs/smart.fpas) ·
[Keyboard tests](../../../../../tests/native/gui/smartchecks.fpas)

## Implementation and tests

[Public types](../../../../../src/fpas/std/ui/gui/inputs.fpas) ·
[Input bindings](../../../../../src/fpas/std/ui/gui/inputs/native.fpas) ·
[Widget adapter](../../../../../src/fpas/std/ui/gui/inputs/widgets.fpas) ·
[Editor buffers](../../../../../src/fpas/std/ui/gui/host/editors.fpas) ·
[Headless input tests](../../../../../tests/native/gui/inputchecks.fpas) ·
[Message mapping](../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
