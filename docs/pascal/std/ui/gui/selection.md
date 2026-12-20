# Selection controls

Import `Std.Ui.Gui.Selection` as `Selection`. Keep the current values in your model.
Each control sends a proposed value when the user changes it.

- Use [CheckRow](widgets/checkrow.md) with `CheckStyle` for descriptions, switches and disabled rows.
- Use [Radio](widgets/radio.md) for a shared integer value. Use [RadioCards](widgets/radiocards.md) for an array of `Choice` records.
  Each card has a title and optional description, icon and badge.
- Use [ValueSlider](widgets/valueslider.md) with `SliderStyle` to show a label and a number.
  Use [RangeSlider](widgets/rangeslider.md) with an `Interval` for two handles.
  Supply finite bounds that remain distinct at float32 precision.
- Use [Chip](widgets/chip.md) for independent choices and [Rating](widgets/rating.md) for a star count.

## Implementation and tests

[Public types](../../../../../src/fpas/std/ui/gui/selection.fpas) ·
[Native bindings](../../../../../src/fpas/std/ui/gui/selection/native.fpas) ·
[Selection controls](../../../../../src/fpas/std/ui/gui/selection/widgets.fpas) ·
[Slider adapter](../../../../../src/fpas/std/ui/gui/rendering/widgets.fpas) ·
[Native interaction tests](../../../../../tests/native/gui/inputchecks.fpas)
