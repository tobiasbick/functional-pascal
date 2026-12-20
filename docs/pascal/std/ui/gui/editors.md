# Editing tools

Use [View.Desktop](widgets/desktop.md) with a stable scene ID and a matching `Std.Ui.Gui.Desktop.Item`.
Keep the model in your application. Apply the corresponding `Desktop.Event` in Update.
The editor copies the input before each call. A live resize sends no changes.

## Properties

Use `Item.Inspector` for groups of named properties. Apply `Event.Properties` to keep edits and expanded groups.
`Value.Text` needs capacity for the UTF-8 bytes and a terminating zero. `Value.Integer` edits an int32.
Use `Property.Suffix` for units and `Digits` from 0 through 9 for fixed decimal places on vectors and numbers.

## Profile

Pass spans in seconds and a viewport to `Item.Flame`. Sort by depth, then start time.
Sibling intervals must not overlap. Keep every child inside its parent.
Equal time bounds fit the capture. A selection of -1 clears the highlight.
Click a span to select it. Double-click to zoom. Use the arrow keys to visit siblings, parents or children.
Set `Profile.ClockEpoch` to a nonzero Unix timestamp in seconds to label the ruler
with local time. Set `Utc := true` for UTC. Leave the epoch at zero for elapsed time.
Span and viewport coordinates stay relative to the start.
Apply `Event.Flame` to retain the viewport, selection and clock settings.

## Curves and gradients

Run the [curve example](../../../../../examples/std/ui/gui/curve.fpas) with `fpas run examples/std/ui/gui/curve.fpas`.
Double-click the plot to add two keys. The editor stops accepting new keys at the configured capacity of four.

Use `Std.Ui.Gui.Editors` for the data types. Keep keys in ascending X order and stops in ascending position order.
The capacity includes existing entries. Zero uses the current count. Set a larger capacity to allow insertion.
Selections use zero-based indices or -1.

- `Item.Curve` supports smooth, free, linear and step interpolation. Free handles are offsets from the key.
  Double-click to add a key. Drag a handle to change its tangent. Apply `Event.Curve` to retain changes.
- `Item.Gradient` requires at least two stops. Positions range from zero to one.
  Click to add a stop. Double-click a stop to edit the color. Apply `Event.Gradient` to retain changes.

Tab moves focus between keys or stops. Use the arrows to nudge the selected entry and Delete to remove it.

## Timeline

Pass `Item.Timeline` a nonempty sequence with positive duration and frame rate.
Each track owns its keys, selected indices and non-overlapping clips. Place child rows after the parent.
Use a positive key capacity on an empty track to allow insertion.

Drag the ruler to scrub. Drag keys to move them or clip edges to trim them.
Left and Right step one frame. Space requests playback. `Event.Timeline` returns the updated sequence and a toggle flag.
The application controls playback and advances the playhead with a [timer](subscriptions.md).
Use the selected track's keys in a curve editor to edit values. Respect the track lock when applying curve changes.

These graphical controls require the desktop host. Terminal applications can present the underlying values as text.

[Editor data](../../../../../src/fpas/std/ui/gui/editors.fpas) ·
[Profile, curve and gradient](../../../../../src/fpas/std/ui/gui/editors/widgets.fpas) ·
[Timeline](../../../../../src/fpas/std/ui/gui/editors/timeline.fpas) ·
[Headless tests](../../../../../tests/native/gui/devchecks.fpas) · [Desktop handbook](README.md)
