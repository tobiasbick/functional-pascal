# `Std.Ui.Gui.Layout`

CUI arranges the children of a desktop view in logical points. The
[desktop host](host.md) submits the tree each time it draws a frame.
Use [`Std.Ui.Gui.Views`](views.md) to create the nodes.

## Containers

Set `BoxOptions.Align` to `Alignment.Baseline` to align text of different sizes in a row.
Other flows treat this value as `Alignment.Start`.
`Gui.Options.Spacing` scales button and inspector gaps and padding. The default multiplier is 1. Zero also selects 1.

Pass `Layout.BoxOptions` and an array of children to `View.Container`.

| `Flow` | Placement |
| --- | --- |
| `Column` | Place children from top to bottom. This is the default. |
| `Row` | Place children from the start edge to the end edge. Set `Wrap` to allow multiple lines. |
| `Stack` | Place children in the same space. Later children draw over earlier children. |
| `Grid` | Place children in equal-width columns and size each row to its content. |

Set `Columns` for a fixed grid. Set `MinColumnWidth` for a responsive grid.
When both are positive, `Columns` caps the number of columns.

Set `Align` for alignment across the main axis. The defaults are center
in a row, start in a stack, and stretch in a column or grid. Fixed
dimensions and intrinsic widgets follow the native CUI sizing rules.
Set `Justify` to distribute free space on the main axis.
Use `View.Spacer` for flexible space, `View.Gap(Points)` for fixed space,
and `View.Separator` for a one-point rule across the axis.

Set `Padding` for all edges. Positive `PadX` and `PadY` override the
horizontal and vertical pairs. Positive edge fields take precedence.
`Gap` separates children and wrapped lines.

### Sizes

| `Extent` | Meaning |
| --- | --- |
| `Fit` | Use the preferred content size. |
| `Fill` | Take a share of free space with weight one. |
| `Grow(Weight)` | Take a share of free space in proportion to Weight. |
| `Fixed(Points)` | Use Points in logical coordinates. |
| `Percent(Value)` | Use Value percent of the parent's inner size. |

Set `Width` and `Height` independently. Positive minimum and maximum
fields limit each dimension. For example, `Width := Layout.Extent.Fill`
with `MaxWidth := 640.0` fills narrow widths and caps wide widths.

The host gives the top-level view a 16-point inset by default.
Set `Gui.Options.ContentPadding := None` to draw directly in the CUI root.

### Appearance and direction

Set `Background`, `Border`, and `BorderColor` for the surface and outline.
Set `Radius` for all corners or use positive overrides for individual corners.
`Elevation` selects a theme shadow. `Opacity` uses a factor from zero to one.
CUI treats zero as the default factor of one. `Clip` clips descendants to the box.

`Layout.Color.Rgba` supplies literal color channels. `Layout.Color.Theme`
resolves a semantic color against the active theme and accent.
For example, `Layout.Color.Theme(Layout.ColorRole.Surface)` tracks the surface color.

`Direction` inherits from the ancestor by default. Select `LeftToRight`
or `RightToLeft` to set the start edge. `Auto` uses the first strong
character in descendant text. The SDK builds CUI with text shaping enabled.

## Scroll areas and cards

Set `ScrollY` on a box to enable vertical scrolling. Set `ScrollX` to
enable horizontal scrolling as well. Give the box a local `Id` to
address it with a scroll request.

`View.ScrollArea(Options, Children)` supplies a dedicated CUI scroll
area. It accepts an optional local ID, dimensions, padding, a gap, horizontal scrolling, and
an optional edge fade. A height of `Fit` uses `Fill`. The fade uses
the nearest opaque ancestor when `FadeColor` is default.

Send a one-time MVU host action to move a scroll area. Wrap the request in
`Mvu.HostRequest.Control(Mvu.HostAction.Scroll(Request))`.

| `Mvu.ScrollRequest` | Action |
| --- | --- |
| `To(Id, Offset)` | Set the vertical target in points from the top. CUI bounds the target to the content. |
| `Reveal(Id, Target)` | Scroll the smallest distance needed to show Target within Id. CUI uses the last completed layout. |

Use the scoped ID of the scroll area and target. For a child view embedded
with `MapView`, map the same scope through `MapTransition` to prefix both
IDs. Issue `Reveal` after the target has appeared in a rendered frame.

`View.CardSurface(Options, Children, Click)` uses the native card layout
with optional hover, selection, and muted styles. Pass `Some(Message)`
with a hoverable card to handle its click. Give a hoverable card a stable
local `Id` to request focus on it.

## Split panes

Use `View.Split(Id, Options, Ratio, Change, First, Second)` to draw a
draggable divider. First and Second each contain an array of child views.
Ratio is the size of the first pane as a fraction in
the range zero to one. Set `Vertical` to put the first pane above the
second. A minimum of zero uses the native default for that pane. CUI fits
both minimums into the available space when the window is too small.

When the user drags the divider, the host calls Change with the new ratio.
Store that ratio in the model and pass it to the next view.

## Example

This view shows three tiles side by side when their minimum widths fit.
Resize the window to wrap the third tile onto the next row.

```pascal
program DesktopGrid;

uses Std.Ui.Gui as Gui;
uses Std.Ui.Gui.Layout as Layout;
uses Std.Ui.Gui.Views as Views;
uses Std.Ui.Mvu as Mvu;

type View = Views.View of boolean;

type Transition = Mvu.Transition of (boolean, boolean, boolean);

function Update(Model: boolean; Message: boolean): Transition;
begin
  return Transition(Model := Model);
end function;

function Screen(Model: boolean): View;
begin
  return View.Container(
    Layout.BoxOptions(
      Flow := Layout.Flow.Grid, Width := Layout.Extent.Fill, Columns := 3,
      MinColumnWidth := 170.0, Gap := 12.0
    ),
    [View.Text('Navigation'), View.Text('Content'), View.Text('Inspector')]
  );
end function;

procedure Notify(Model: boolean; Request: Mvu.HostRequest of boolean);
begin
end procedure;

begin
  discard Gui.Run(false, Update, Screen, Notify, Gui.Options(Title := 'Desktop grid')).Unwrap();
end;

end program;

```

## Tests

Run the CUI geometry and interaction tests from the repository root.

```sh
bin/fpas test --filter Tests.Native.Gui tests/native/native-tests.fpasproj
bin/fpas test tests/fpas/std/ui/mvu-tests.fpasproj
```

The [native layout tests](../../../../../tests/native/gui/layoutchecks.fpas)
check geometry as reported by CUI, including resize, RTL wrapping,
scoped scrolling, clipping, cards, and a dragged splitter. The [view tests](../../../../../tests/fpas/std/ui/mvu/guiviews.fpas)
check that child view composition keeps layout settings and translates messages.

## Implementation

The [layout renderer](../../../../../src/fpas/std/ui/gui/layout/widgets.fpas) draws containers, scroll areas, cards and split panes.
The [overlay renderer](../../../../../src/fpas/std/ui/gui/layout/overlays.fpas) handles dialogs, popovers and sheets.

The [layout types](../../../../../src/fpas/std/ui/gui/layout.fpas)
describe views without owning CUI memory. The [native adapter](../../../../../src/fpas/std/ui/gui/layout/native.fpas)
encodes the CUI structs. The [scroll adapter](../../../../../src/fpas/std/ui/gui/layout/scroll.fpas)
resolves scoped IDs before the host draws the view.
See the [vendored declarations](../../../../../third-party/cui/upstream/cui.h)
for the native layout algorithms' interface.
