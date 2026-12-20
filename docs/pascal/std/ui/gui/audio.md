# Audio controls

Import `Std.Ui.Gui.Audio` as `Au`. Pass an `Au.Scene` to [Audio](widgets/audio.md).
For notes, calls and waveforms see [Voice](voice.md).
Give each control a stable local ID. Set `Content` to a knob, fader, meter or tour.
Use `Changed` to convert events to application messages. A live resize sends no messages.

## Knobs and faders

Use `Au.Control` for the range and the current value. The maximum must exceed the minimum.
Keep the value within the range. Supply finite numbers. Leave the label empty to show the ID.
Use `UnitText` for a suffix. The default format shows whole numbers for knobs and tenths for faders.
Select a fixed precision or signed hundredths with `Display`. Use `HideValue` to hide the number.

| Item | Settings |
| --- | --- |
| Knob | Use `Dial` for a rotary control. The default diameter is 48 points. Set a positive minimum for a logarithmic scale. Use `Bipolar` for an arc from the center. Set `Color` to change the arc. |
| Fader | Use `Track` for a vertical or horizontal slider. The default length is 160 points. Supply up to 32 tick marks and up to eight linear peaks. |

Drag a knob up to increase its value. Hold Shift for fine adjustment.
Drag a fader along the track. Use the wheel on a focused control.
Arrow keys move one step. Shift+arrow and Page Up or Page Down move ten steps.
The default step is one percent of the travel. A zero step allows continuous dragging.
Home and End select the limits. Double-click or press Delete or Backspace to restore `Reset`.
CUI clamps the reset value to the range. Disabled controls ignore input.
Store the value from `Adjust` in the model for the next frame.

## Level meter

Supply one to eight nonnegative linear peaks in `Meter.Levels`. A peak of 1 represents 0 dBFS.
The default scale runs from −60 to +6 dB. Bars are 160 points long and six points thick by default.
Set `Horizontal`, `Scale` and `Segmented` to change the presentation.
The default peak hold is 1.5 seconds. Use a negative hold to disable it.
The default decay is 20 dB per second.

A meter with a handler reports `Sample` on each frame. Read `Cleared` to detect a click on the clip light.
The application supplies the next peaks. The control does not read or play audio.

## Tour

Draw the tour after its targets. Give each step the ID of an earlier audio control in the same scope.
Use an empty target to center a card. Set the title, description and side for each step.
Start with index zero. The default card width is 300 points and the default padding is six points.
Set `BlockTarget` to block clicks on the highlighted control. Use the label fields to change button captions.

Use Left and Right to move between steps. Escape closes the tour.
Read the new index from `Navigate`. Stop drawing the tour when the index is −1.
The `Skipped` flag distinguishes a dismissal from completion.

[Types](../../../../../src/fpas/std/ui/gui/audio.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/audio/widgets.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/audio/native.fpas) ·
[Behavior tests](../../../../../tests/native/gui/audiochecks.fpas)
