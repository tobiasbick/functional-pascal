# Desktop pickers

Import `Std.Ui.Gui.Pickers` as `P`. Keep the selected values in the model.
Use a stable ID for each control. Each handler receives a proposed value.

- [MultiSelect](widgets/multiselect.md) — Choose several items with chips and checkboxes.
- [DateRangePicker](widgets/daterangepicker.md) — Choose an inclusive date range in a popup.
- [RangeCalendar](widgets/rangecalendar.md) — Select dates in an inline calendar.
- [TimePicker](widgets/timepicker.md) — Choose hours and minutes in a popup.
- [WheelPicker](widgets/wheelpicker.md) — Select an item on a wheel.
- [TimeDial](widgets/timedial.md) — Set hours and minutes on a clock face.
- [RulerSlider](widgets/rulerslider.md) — Measure a value on a graduated scale.
- [HistogramSlider](widgets/histogramslider.md) — Filter a distribution with two handles.

## Shared state

Use `P.DateRange` with two `Inputs.Date` values. Leave both empty for a blank field.
After the first click, First holds the selected day and Last is empty.
After the second click, Last is on or after First.
Use `P.Clock` for hours and minutes. Use `Selection.Interval` for the two price handles.

A terminal form can use checkboxes
and adjustable text values. The calendar grid, analog face and plots require the desktop.

## Implementation and tests

[Public options](../../../../../src/fpas/std/ui/gui/pickers.fpas) ·
[CUI bindings](../../../../../src/fpas/std/ui/gui/pickers/native.fpas) ·
[Date and time controls](../../../../../src/fpas/std/ui/gui/pickers/dates.fpas) ·
[Adapters](../../../../../src/fpas/std/ui/gui/pickers/widgets.fpas) ·
[Native checks](../../../../../tests/native/gui/pickerchecks.fpas)
