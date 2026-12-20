# Motion controls and effects

Import `Std.Ui.Gui.Motion` as `Mo`. Pass a `Mo.Scene` to [Motion](widgets/motion.md).
Keep the local `Id` stable between frames. Set `Content` to a `Mo.Item`.
Use `Changed` to map a native event to a message. Update the model to keep the result.

## Effects

| Item | Behavior |
| --- | --- |
| Shimmer | Move a highlight across the text. Speed sets the number of sweeps per second. |
| Typewriter | Append text to continue the stream. Set the speed in characters per second. Enable the caret while typing. |
| Reveal | Fade in successive words when the text changes. |
| Rotate | Supply at least one word and an interval in seconds. |
| GradientText | Choose start and end colors. Enable animation to move the gradient. |
| Spotlight | Put child views in the scene. The light follows the pointer. Enable the beam for a moving border. |
| Loader | Choose Dots, Bars, Pulse, Orbit or Grid. |

Use zero for native default sizes and speeds. Supply finite, nonnegative sizes and delays.
Change the typewriter or reveal ID to start again. The typewriter reports `Complete` on each completed frame.
Only a spotlight accepts child views.

## Controls

| Item | Input and result |
| --- | --- |
| Dock | Supply launch entries with glyphs and labels. Set badges, running indicators and separators per entry. A click reports `Select` with the zero-based entry index. |
| ControlTile | Supply the current state and optional detail. Activation reports `Switch` with the proposed state. Use wide mode for a horizontal tile. |
| NowPlaying | Supply the track, duration and position in seconds. Compact mode hides Previous. A zero texture ID shows a music note. |
| Waveform | Supply peaks from zero to one. Omit progress for display only. Click or drag to report a new fraction with `Seek`. |
| TabBar | Supply a valid zero-based index. Selection reports `Select`. Hide inactive labels with the final argument. |

The player reports `Player` during playback and on transport input. Read the toggle, previous, next and seek flags.
Use the returned position and frame duration to advance the sample. The application controls the playback clock.
The independent waveform does not move the track. Live resize suppresses messages.

## Terminal

It retains the five settings, playback state, both positions and tab selection.
Files and Next show notices. Omit the decorative motion, pointer effects and automatic playback clock.

[Types](../../../../../src/fpas/std/ui/gui/motion.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/motion/widgets.fpas) ·
[CUI bindings](../../../../../src/fpas/std/ui/gui/motion/native.fpas) ·
[Interaction tests](../../../../../tests/native/gui/motionchecks.fpas)
