# Night Mail delivery

Collect three letters and deliver them to the red postbox. This side-scroller uses the same program, lake, courier and footsteps as [Night Mail](courier.md).
The [collision world](physics2d.md) controls movement on the bridge.

## Play

Use the [complete example](courier.md#run-the-example). Keep the `courier` and `courier/jump` subdirectories beside `main.fpas`.
Run the following command in that directory.

```sh
fpas run main.fpas -- --jump
```

| Key | Action |
| --- | --- |
| Left or Right | Hold to run. Release to stop. Opposite directions cancel. |
| Space or Up | Press to jump from a supporting face. Release and press again for the next jump. |
| P | Stop the clock and open the pause menu. |
| Tab or Shift+Tab | Move between **Resume**, **Restart delivery** and **Quit** in the menu. |
| Enter | Activate the selected menu button. You can also click it. |
| R | Restart the delivery while the game is active. |
| Esc | Dismiss the pause menu. Outside the menu, close the window and print the counters. |

1. Run right and jump onto the turquoise walkway. You can pass through it from below.
2. Land on the first stack of crates. Its sides stop the courier, so jump before you reach the wall.
3. Jump to the second walkway. If you miss a letter, return to its platform.
4. Jump onto the last stack. Walk to the postbox with all three letters. The box turns green and shows a check mark.

A letter moves to the panel when the courier lands on its platform. The panel stays at the same size when you add `--zoom`.
The [pause dialog](ui-input.md#pause-with-a-dialog) takes keyboard and pointer input.
When you resume, press a direction again to run. A key release in the menu cannot leave the courier running.
Use `--mute` to play without audio. On Linux, add `--wayland` or `--x11` to select the window backend.

## Check the automatic delivery

```sh
fpas run main.fpas -- --jump --once --zoom --mute
fpas run main.fpas -- --jump --headless
```

The first command opens the window and runs the input sequence. Expect four landings, six muted cues and four image uploads.
The fourth image supplies the controls and text.
The courier stops at the east wall with the boots at (531, 95).
The demonstration runs for at least 270 ticks. With audio, it allows up to 60 additional ticks for the last voice to finish.

The second command needs no device. It compares manual steps with timed sessions at 30, 60 and 144 frames per second.
The simulation always uses 60 ticks per second. It receives a right press at tick 1.
The jump press at tick 21 occurs in the air and has no effect.
The replay pauses for five seconds. It skips display updates between 1.5 and 2 seconds of active time.
At tick 249 the courier releases Right and presses Left. At tick 254 focus loss clears Left before the new Right press.
The courier releases Right at tick 259. The camera follows both changes of direction at both zoom levels.

| Takeoff tick | Landing tick | Surface | Boot center X in pixels | Boot Y in pixels |
| --- | --- | --- | --- | --- |
| 11 | 56 | First walkway | 244 | 115 |
| 62 | 110 | First stack | 325 | 95 |
| 112 | 171 | Second walkway | 416.5 | 111 |
| 175 | 224 | Last stack | 496 | 95 |

Expect this output.

```text
Jump 60 Hz frames 30 60 144 landings 56 110 171 224
Letters 3 delivered at 508 wall 531 floor 95
Reversal seamless HUD fixed cues 6 replay 0
```

## Keep the body independent of the sprite

The body is 10 by 20 pixels. Each pixel represents eight world units. The sprite is 20 by 24 pixels.
The update sets the horizontal speed to 12 units per tick when the courier runs.
A jump sets the vertical velocity to −28. Gravity adds one before each move.
The inputs and all collisions use integer world coordinates.

The view interpolates the boot position, rounds to pixels and places the sprite pivot at the boots.
The replay also draws with a top-left pivot, double zoom and a different sky speed.
It checks the boot position in the prepared scene and compares the model and effects with manual steps.

The update emits one contact on landing. While walking, it emits a contact every 12 ticks.
A blocked movement, standing still or a redraw produces no extra footstep.
The replay checks cues on ticks 56, 110, 171, 224, 235 and 247. Each cue has sequence zero.
Each visible sky, mountain, village and bridge strip covers the viewport without gaps or overlaps.
The HUD stays at its screen position as the camera reverses.

## Source files

The [program](../../../../examples/std/game/courier/main.fpas) selects the mode and the desktop settings.
Keep the [shared units](courier.md#run-the-example) in `courier`. Put these units in `courier/jump`.

| Unit | Responsibility |
| --- | --- |
| [course.fpas](../../../../examples/std/game/courier/courier/jump/course.fpas) | Create the tiled bridge, one-way walkways, solid crates, end towers and starting body. |
| [runner.fpas](../../../../examples/std/game/courier/courier/jump/runner.fpas) | Apply input, advance the body, collect letters, record landings and emit footsteps. |
| [play.fpas](../../../../examples/std/game/courier/courier/jump/play.fpas) | Route window events, clear input on focus loss and run the automatic delivery. |
| [menu.fpas](../../../../examples/std/game/courier/courier/jump/menu.fpas) | Draw the fixed status label and route the three pause commands. |
| [cargo.fpas](../../../../examples/std/game/courier/courier/jump/cargo.fpas) | Draw the cargo and mail into one texture. |
| [view.fpas](../../../../examples/std/game/courier/courier/jump/view.fpas) | Position the camera, courier, freight and fixed mail panel. |
| [trace.fpas](../../../../examples/std/game/courier/courier/jump/trace.fpas) | Queue the recorded input and check the landings, displayed positions and effects. |

[Movement and collisions](physics2d.md) · [Game tests](testing.md#check-movement-and-collisions)
