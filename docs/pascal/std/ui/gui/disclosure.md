# Std.Ui.Gui.Disclosure

Import the unit as `X`. Keep visibility flags and checklist completion in the model.
Use stable IDs within a scope. CUI keeps the popup and text expansion state.
The window retains timer start times and image textures by scoped ID.

## Choose a control

- [Banner](widgets/banner.md) — Show an announcement.
- [Link](widgets/link.md) — Activate a text link.
- [HoverCard](widgets/hovercard.md) — Inspect the previous control.
- [ConfirmPopover](widgets/confirmpopover.md) — Confirm an anchored action.
- [ExpandableText](widgets/expandabletext.md) — Expand a text excerpt.
- [ExpandableCard](widgets/expandablecard.md) — Expand a card.
- [Countdown](widgets/countdown.md) — Count down from a duration.
- [Checklist](widgets/checklist.md) — Complete onboarding steps.
- [Veil](widgets/veil.md) — Reveal covered content.
- [Image](widgets/image.md) — Display raw RGBA pixels or an encoded image.

## Popup placement

For hover cards and questions, use a placement index from 0 to 9.
Values 0 to 2 place the popup below the anchor at the start, center or end.
Values 3 to 5 use the same positions above it.
Values 6 and 7 align the start edge on the right or left.
Values 8 and 9 center the popup on the right or left.

## Notifications

Set `Nav.Notice.ShowTimer` to display the remaining time on a button toast.
An empty title suppresses the toast. The action label alone changes no application data.

[Types](../../../../../src/fpas/std/ui/gui/disclosure.fpas) ·
[Native calls](../../../../../src/fpas/std/ui/gui/disclosure/native.fpas) ·
[Panel rendering](../../../../../src/fpas/std/ui/gui/disclosure/panels.fpas) ·
[Images and textures](../../../../../src/fpas/std/ui/gui/disclosure/images.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/disclosure/widgets.fpas) ·
[Native tests](../../../../../tests/native/gui/disclosurechecks.fpas)
