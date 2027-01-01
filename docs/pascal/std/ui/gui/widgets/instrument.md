# Instrument

Show measurements, plot stacked samples and edit a timeline. Keep the samples and selection in your model.

![Caffeine at bedtime, stacked doses and a selected cup](../images/instruments.png)

## Example

[View context](../README.md#example-context)

```pascal fragment=gui-view
  const Sample: View := View.Instrument(
    'cups',
    Ins.Item.EventTrack(
      Ins.Axis(First := 6.0, Last := 30.0, Hours := true, Spacing := 6.0),
      Ins.Timeline(Times := [8.0, 10.75, 12.25], Selected := 2),
      8,
      0.25
    ),
    function(Value: Ins.Event): string;
    begin
      return 'timeline changed';
    end function
  );
```

## Display

Give each instrument a stable ID. A readout shows a label, value, unit and detail.
Use size 0 for medium, 1 for small or 2 for large. A dot display draws a line in a
5 by 7 font. Set pitch to zero for the CUI default. Enable marquee to scroll long lines.
Neither display emits messages.

## Chart

Supply up to 16 series with the same positive sample count. Use an empty series
list to keep the axis interactive after removing the last event. Zero height
and maximum use CUI defaults. Mark a time with a note or set `Horizontal` to
mark a value. Hide the chart axis when a track below it shows the labels.

Hover to inspect a sample. Use Left and Right, Shift for ten samples, Home or End
to move the cursor. Click or activate with the keyboard to receive
`Activated(Index, X, Value)`. Index starts at zero and Value is the stacked total.

## Track

Supply sorted positions inside the axis bounds, a positive capacity and a
nonnegative step. Zero step allows continuous dragging. Set Selected to a
zero-based index or −1. Store the complete `Edited(Value)` proposal, including
selection-only changes. The model stays unchanged until you accept it.

Click empty space to add a marker, drag to move it or double-click to remove it.
Up and Down select a marker. Home and End select the first and last. Left and
Right move the selection by one step, Shift by ten. Enter adds a marker,
Delete or Backspace removes it and Escape clears selection.

The renderer rejects invalid axes, sample lengths, timeline bounds and embedded
NUL characters. It suppresses proposals during live resize.

[Types](../../../../../../src/fpas/std/ui/gui/instruments.fpas) ·
[Renderer](../../../../../../src/fpas/std/ui/gui/instruments/widgets.fpas) ·
[Bindings](../../../../../../src/fpas/std/ui/gui/instruments/native.fpas) ·
[Native checks](../../../../../../tests/native/gui/devchecks.fpas)
