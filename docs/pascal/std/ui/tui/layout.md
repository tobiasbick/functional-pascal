# Terminal view layout

Import `uses Std.Ui.Tui.Views as Views;`. A `Views.View of [TMsg]` is a tree of
terminal elements. `TMsg` is the application's message type. Use
[Std.Ui.Tui.Frames](frames.md) to lay out and paint a view.

| View | Layout |
| --- | --- |
| `Text(Content, Appearance)` | Measures the lines in display cells. A line ends at LF. |
| `Row(Children, Options)` | Arranges children from left to right. |
| `Column(Children, Options)` | Arranges children from top to bottom. |
| `Box(Child, Options)` | Requests a size and applies padding and an optional fill. |
| `Button(Id, Caption, Message, Enabled)` | Draws a padded one-line action and adds a visible hit rectangle. |
| `Link(Id, Caption, Message, Appearance)` | Draws a styled one-line action without button padding. Focus inverts its colors. |

Use distinct IDs for all visible links and buttons. Both support keyboard and mouse activation.

## Rows and columns

A stack starts at the top left of its allocated rectangle. It gives each
child its measured size along the stack axis. Set `Flow.Gap` to reserve empty
cells between children. If space runs out, the stack clips the current child
and any remaining children to the space available in layout order.

`Flow.Align` positions children across the stack axis. A row aligns children
vertically. A column aligns them horizontally. `Start`, `Center`, and `EndAt`
use the measured cross size. `Stretch` gives each child the full cross size.

## Boxes

`BoxOptions.Columns` and `Rows` request sizes that include `Padding`. With
`None`, the box uses its child's measured size plus padding. A fixed root box
uses the requested dimensions up to the viewport size.

Set `Grow` on boxes to divide spare cells along the parent stack axis. Weights
of 1 and 2 give the second box twice the share before rounding to cells. The
stack assigns all spare cells when at least one child has a positive weight.

`Fill` draws styled blanks before the child. Glyphs inherit any foreground or
background color that they do not supply. Negative sizes, gaps, padding, and
weights become zero. Each quantity is limited to 32767.

Text uses the [display-cell width policy](../tui.md#cell-width). The renderer
keeps explicit line breaks and clips lines to the allocated width. If a wide
grapheme cannot fit, it leaves the remaining cells blank.
A following view cannot occupy that blank space or receive clicks there.

[View types](../../../../../src/fpas/std/ui/tui/views.fpas) ·
[Measurement and placement](../../../../../src/fpas/std/ui/tui/layout.fpas)
