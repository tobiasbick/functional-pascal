# Actions

Import `Std.Ui.Gui.Actions` as `A`. Use the [view context](README.md#example-context).
Give each control a stable ID in its scope. Keep the current values in the model.
The renderer copies proposed changes into messages. CUI owns focus, open menus and animation.

## Choose a command

Use [SplitButton](widgets/splitbutton.md) for a primary action with alternatives.
Use [ToggleGroup](widgets/togglegroup.md) for independent or exclusive choices.
Use [SpeedDial](widgets/speeddial.md) for a short list of creation commands.
Each control uses `A.Item` for the label and icon.

## Confirm and report

Use [ConfirmButton](widgets/confirmbutton.md) for two-step confirmation.
Use [StatusButton](widgets/statusbutton.md) with `F.Status` for work in progress.
Use [Reactions](widgets/reactions.md) with `A.Reaction` for counts.
[SwipeItem](widgets/swipeitem.md) draws commands from `A.Swipe` on either side of the child.

## Appearance and account

[ThemeSwitcher](widgets/themeswitcher.md) offers three modes.
[ThemeToggle](widgets/themetoggle.md) switches between light and dark.
[UserMenu](widgets/usermenu.md) uses the existing navigation menu entries.

[Types](../../../../../src/fpas/std/ui/gui/actions.fpas) ·
[CUI imports](../../../../../src/fpas/std/ui/gui/actions/native.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/actions/widgets.fpas) ·
[Keyboard and validation tests](../../../../../tests/native/gui/actionchecks.fpas)
