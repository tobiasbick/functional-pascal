# Fixture checks 1 — 257

See the [reading guide](README.md).

## [ActionWidgetsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ActionWidgetsContract.fpas)

Actions → Actions. Checks: 12. [Native checks and limits](phase-4.md#interaction).

Routines by line — Verify:21 Update:22 Inject:48 Step:63 Click:68 Focus:82 Key:90

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| ActionWidgets.65 | — | Actions window closed unexpectedly. | Linux [Open](../support/steps.fpas). Presentation required. |
| ActionWidgets.87 | A.Send(Session, State.Msg.Preview); | A.Check(A.Control(Session, Id).Focused, 'Focus did not reach ' + Id); | Linux [AccountFocusAndThemeHint](../behavior/surfaces.fpas) focuses the account trigger and the first reaction. |
| ActionWidgets.117 | Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Step(Session); | Actions must show the original starting counts and account width. | Partial [Save](../support/interaction.fpas). Counts only. Account width differs. |
| ActionWidgets.125 | Click(Session, User); | Clicking the account trigger must open the native menu without a command. | Product. The account example does not store a command or expose menu items. |
| ActionWidgets.132 | Step(Session); Click(Session, User + '/settings'); | A pointer choice must dispatch its command exactly once and close. | Product. The account example does not store a command or expose menu items. |
| ActionWidgets.138 | Focus(Session, User); Key(Session, 2); | Enter must open the account menu. | Product. The account example does not store a command or expose menu items. |
| ActionWidgets.142 | Key(Session, 10); Key(Session, 10); Key(Session, 2); | Keyboard selection must dispatch the highlighted account command and retain focus. | Product. The account example does not store a command or expose menu items. |
| ActionWidgets.147 | Key(Session, 6); | Space must open the account menu. | Product. The account example does not store a command or expose menu items. |
| ActionWidgets.149 | Key(Session, 3); | Escape must close the account menu without dispatching a command. | Product. The account example does not store a command or expose menu items. |
| ActionWidgets.156 | Key(Session, 2); A.Send(Session, State.Msg.Show(State.Page.Overview)); A.Send(Session, State.Msg.Show(State.Page.Actions)); | Removing the account trigger must retire its popup. | Product. The account example does not store a command or expose menu items. |
| ActionWidgets.162 | Click(Session, Thumbs); | A pointer change must decrement just the selected reaction and clear its activation. | Linux [Save](../support/interaction.fpas). Toggle the first reaction. |
| ActionWidgets.169 | Focus(Session, Thumbs); Key(Session, 6); | Space must activate the focused reaction and restore its count. | Linux [Save](../support/interaction.fpas). Space restores the initial reaction set. |

## [ActionsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ActionsContract.fpas)

Actions → Actions. Checks: 43. [Native checks and limits](phase-4.md#interaction).

Routines by line — Verify:27 Update:28 Inject:52 Focus:63 Key:78

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Actions.72 | A.Send(Session, State.Msg.Preview); | The requested control part did not receive focus. | Linux [Split](../support/inspection.fpas) checks menu focus, opening, a single choice, dismissal, reopening and Escape. |
| Actions.81 | — | The split gallery closed during input. | Linux [Send](../support/steps.fpas). Require presentation on every step. |
| Actions.82 | — | The split gallery closed while applying its message. | Linux [Send](../support/steps.fpas). Require presentation on every step. |
| Actions.104 | Window.SetReducedMotion(true); | The split gallery did not present. | Linux [Send](../support/steps.fpas). Require presentation on every step. |
| Actions.107 | — | Both theme controls must share the original row. | Linux [Dial](../support/inspection.fpas) checks the theme row, arrow focus and end stop, then Enter, dial contents and Escape. |
| Actions.112 | — | The Actions preview displayed an auxiliary control. | Linux [AccountFocusAndThemeHint](../behavior/surfaces.fpas) excludes the four auxiliary controls. |
| Actions.121 | Focus(Session, 'split-save'); Key(Session, 2); | The main split action did not update the gallery. | Linux [Capture](../reference/fixed.fpas). Save sets the split choice to zero. |
| Actions.124 | Focus(Session, 'split-save/menu'); Key(Session, 10); | Down did not open the split menu. | Linux [Split](../support/inspection.fpas) checks menu focus, opening, a single choice, dismissal, reopening and Escape. |
| Actions.129 | Key(Session, 10); | Down did not highlight the first action. | Partial [Split](../support/inspection.fpas) chooses the second action after two Down presses. Highlight paint is unobserved. |
| Actions.134 | Key(Session, 10); | Down did not highlight the second action. | Partial [Split](../support/inspection.fpas) chooses the second action after two Down presses. Highlight paint is unobserved. |
| Actions.140 | Key(Session, 2); | Enter did not apply the chosen split action. | Linux [Split](../support/inspection.fpas) checks menu focus, opening, a single choice, dismissal, reopening and Escape. |
| Actions.141 | — | Choosing an action left the menu open. | Linux [Split](../support/inspection.fpas) checks menu focus, opening, a single choice, dismissal, reopening and Escape. |
| Actions.145 | — | The split trigger lost focus after selection. | Linux [Split](../support/inspection.fpas) checks menu focus, opening, a single choice, dismissal, reopening and Escape. |
| Actions.150 | Key(Session, 2); | Enter did not reopen the menu. | Linux [Split](../support/inspection.fpas) checks menu focus, opening, a single choice, dismissal, reopening and Escape. |
| Actions.152 | Key(Session, 3); | Escape did not dismiss the menu. | Linux [Split](../support/inspection.fpas) checks menu focus, opening, a single choice, dismissal, reopening and Escape. |
| Actions.156 | — | Escape discarded the trigger focus. | Linux [Split](../support/inspection.fpas) checks menu focus, opening, a single choice, dismissal, reopening and Escape. |
| Actions.160 | Key(Session, 2); A.Send(Session, State.Msg.Show(State.Page.Overview)); A.Send(Session, State.Msg.Show(State.Page.Actions)); | Navigation retained a removed popup. | Partial [Split](../support/inspection.fpas) checks Escape. Navigation while open remains separate. |
| Actions.166 | Focus(Session, 'split-export'); Key(Session, 6); | Export must leave the inline Save result in place. | Product. Export is a preview without a separate result. |
| Actions.172 | Focus(Session, 'confirm-delete'); Key(Session, 2); | First activation must arm without sending the destructive message. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Actions.177 | — | Confirmation must retain focus. | Linux [Save](../support/interaction.fpas). Focus, Escape and a fresh two-click confirmation. |
| Actions.179 | Key(Session, 6); | Second activation must send exactly one confirmation message. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Actions.186 | Key(Session, 2); Key(Session, 3); | Escape must disarm without sending a message. | Linux [Save](../support/interaction.fpas). Focus, Escape and a fresh two-click confirmation. |
| Actions.193 | Key(Session, 2); A.Send(Session, State.Msg.Show(State.Page.Overview)); A.Send(Session, State.Msg.Show(State.Page.Actions)); | Navigation must retire removed confirmation state. | Linux [LeavingActionsDisarmsDelete](../behavior/retained.fpas). Require two fresh clicks after reentry. |
| Actions.198 | Focus(Session, 'status-save'); | The status preview must begin idle. | Linux [Save](../support/interaction.fpas). Check idle and both timer transitions. |
| Actions.201 | Key(Session, 2); | An idle activation must start one model-owned save. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Actions.205 | — | Busy feedback must retain focus. | Partial [Save](../support/interaction.fpas). Focus on the activating frame only. |
| Actions.211 | Key(Session, 2); Key(Session, 6); | While completion is held, the button must remain busy and reject activation. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Actions.218 | — | The gallery closed while presenting the save result. | Linux [SuccessRejectsActivationUntilReset](../behavior/retained.fpas). Present the success state. |
| Actions.219 | — | Releasing completion must show the Saved caption. | Partial [Save](../support/interaction.fpas). Success transition without caption inspection. |
| Actions.229 | Key(Session, 2); | While the reset is held, success feedback must remain visible and reject activation. | Partial [SuccessRejectsActivationUntilReset](../behavior/retained.fpas). Reject activation while success is held, no caption inspection. |
| Actions.235 | — | The gallery closed while resetting save feedback. | Partial [Save](../support/interaction.fpas). Reset after navigation, no caption inspection. |
| Actions.236 | — | Releasing the reset must restore the Save changes caption. | Partial [Save](../support/interaction.fpas). Reset after navigation, no caption inspection. |
| Actions.242 | Key(Session, 6); | Returning to idle must re-enable saving. | Linux [Save](../support/interaction.fpas). Activate again after reset. |
| Actions.248 | Focus(Session, 'theme-preview', 'light'); Key(Session, 8); | A preview choice must update the shared application theme and header selector. | Partial [Dial](../support/inspection.fpas) checks the model theme change. The header selection is separate. |
| Actions.255 | — | Right must retain focus on the selected segment. | Linux [Dial](../support/inspection.fpas) checks the theme row, arrow focus and end stop, then Enter, dial contents and Escape. |
| Actions.260 | Key(Session, 8); | System must use the application-supplied appearance. | Product. No injected system theme provider. |
| Actions.268 | Key(Session, 8); | Right must not wrap past System. | Linux [Dial](../support/inspection.fpas) checks the theme row, arrow focus and end stop, then Enter, dial contents and Escape. |
| Actions.273 | A.Send(Session, State.Msg.Shared(SliceShared.Msg.SetSystemAppearance(Themes.Mode.Dark))); | A provider change must update the theme while retaining System and its focus. | Product. No injected system theme provider. |
| Actions.285 | A.Send(Session, State.Msg.Shared(SliceShared.Msg.SetSystemAppearance(Themes.Mode.Light))); Key(Session, 7); | An explicit choice must override the system appearance. | Product. No injected system theme provider. |
| Actions.293 | Focus(Session, 'theme-toggle'); | The toggle names its target appearance. | Linux [AccountFocusAndThemeHint](../behavior/surfaces.fpas) checks the native tooltip and its anchor for a light theme. |
| Actions.298 | Key(Session, 2); | The toggle updates the model and retains focus across glyph changes. | Failure [KeepThemeToggleFocusAfterGlyphChange](../diagnostics/theme.fpas). Focus lost on repaint before Space. |
| Actions.305 | Key(Session, 6); | Space proposes the opposite concrete theme. | Failure [KeepThemeToggleFocusAfterGlyphChange](../diagnostics/theme.fpas). Lost focus prevents the subsequent Space assertion. |
| Actions.313 | A.Send(Session, State.Msg.Shared(SliceShared.Msg.SetAppearance(Switchers.Selection.System))); Focus(Session, 'theme-toggle'); Key(Session, 2); | Toggling System proposes an explicit opposite appearance. | Linux [ThemeControlsAgreeAcrossPages](../navigationmodel.fpas). Toggle from System. |

## [ActionsPickersContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ActionsPickersContract.fpas)

Actions → Actions and Pickers.Languages → Picker. Checks: 16. [Native checks and limits](phase-4.md#interaction).

Routines by line — Verify:24 Update:25 Inject:49 Step:74 Aim:79 Leave:87 Click:94 Key:108 Focus:115 HasControl:123

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| ActionsPickers.76 | — | Actions and Pickers gallery closed unexpectedly. | Linux [Send](../support/steps.fpas). Require frames and usable targets. |
| ActionsPickers.82 | — | A.Check(Area.Width > 0 and Area.Height > 0, 'No clickable geometry for ' + Id); | Linux [Send](../support/steps.fpas). Require frames and usable targets. |
| ActionsPickers.120 | A.Send(Session, State.Msg.Preview); | A.Check(A.Control(Session, Id).Focused, 'Focus did not reach ' + Id); | Linux [Dial](../support/inspection.fpas) verifies direct trigger focus. |
| ActionsPickers.165 | Window.SetReducedMotion(true); Step(Session); Step(Session); Click(Session, Speed); | Click must open the native speed dial. | Partial [ActionsMatchCuiPixelForPixel](../pixels.fpas). Dial popup image. |
| ActionsPickers.168 | Click(Session, Dial.ItemId(Speed, 1)); | A native dial choice must reach the Actions model and close the dial. | Partial [Capture](../reference/fixed.fpas). First dial command, no independent close observation. |
| ActionsPickers.174 | Focus(Session, Speed); Key(Session, 2); | Enter must open the focused dial. | Linux [Dial](../support/inspection.fpas) checks the theme row, arrow focus and end stop, then Enter, dial contents and Escape. |
| ActionsPickers.177 | Focus(Session, Dial.ItemId(Speed, 1)); Key(Session, 3); | Escape must dismiss the dial and keep trigger focus. | Linux [Dial](../support/inspection.fpas) checks the theme row, arrow focus and end stop, then Enter, dial contents and Escape. |
| ActionsPickers.184 | A.Send(Session, State.Msg.Show(State.Page.Pickers)); Step(Session); | Languages must start with the original selection. | [Linux passed](../behavior/menus.fpas), Windows pending |
| ActionsPickers.190 | Click(Session, Languages, true); | The original Rust checkbox must open selected. | [Linux passed](../behavior/menus.fpas), Windows pending |
| ActionsPickers.198 | Input := 'Rust'; Step(Session); Step(Session); | The native search must filter to the matching original index. | [Linux passed](../behavior/menus.fpas), Windows pending |
| ActionsPickers.204 | Click(Session, Selects.OptionId(Languages, 2)); | Changing a checkbox must update the model and leave the popup open. | [Linux passed](../behavior/menus.fpas), Windows pending |
| ActionsPickers.210 | Key(Session, 3); | Escape must close the searchable picker and restore trigger focus. | [known failure](../diagnostics/menus.fpas) |
| ActionsPickers.225 | A.Send(Session, State.Msg.Show(State.Page.Actions)); Step(Session); Step(Session); Step(Session); Step(Session); | Dragging should reveal commands without choosing one. | Partial [ActionsMatchCuiPixelForPixel](../pixels.fpas). Swipe image, no scroll offset. |
| ActionsPickers.228 | Click(Session, Swipe.ItemId(Design, Swipe.Side.Right, 0)); | The revealed Archive action must dispatch once. | Product. No archive result or separate touchpad path. |
| ActionsPickers.240 | Step(Session); Step(Session); | A horizontal gesture must reveal the row without scrolling the page or choosing an action. | Partial [ActionsMatchCuiPixelForPixel](../pixels.fpas). Swipe image, no scroll offset. |
| ActionsPickers.245 | Click(Session, Swipe.ItemId(Release, Swipe.Side.Left, 0)); | The touchpad wheel path must reveal Done and allow it to be chosen. | Product. No archive result or separate touchpad path. |

## [AudioContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/AudioContract.fpas)

Mixer → Mixer. Checks: 20. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — Verify:25 Update:26 Inject:43 Step:63 Aim:68 Focus:76 Key:84 Click:91 CheckTour:103 CheckClosed:116

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Audio.65 | — | The Audio page closed unexpectedly. | Linux [Open](../support/steps.fpas). Present the page before input. |
| Audio.71 | — | A.Check(Bounds.Width > 0.0F and Bounds.Height > 0.0F, 'Missing native geometry for ' + Id); | Linux [Open](../support/steps.fpas). Present the page before input. |
| Audio.81 | A.Send(Session, State.Msg.Preview); | A.Check(A.Control(Session, Id).Focused, 'Focus did not reach ' + Id); | Partial [Tour](../support/inspection.fpas) addresses tour controls by their bounds. Direct focus on mixer knobs remains open. |
| Audio.105 | — | The native tour lost its selected step. | Linux [Tour](../support/inspection.fpas) inspects the cards and uses Next, Back, Done and close. |
| Audio.109 | — | The original tour explanation is missing. | Linux [Tour](../support/inspection.fpas) inspects the cards and uses Next, Back, Done and close. |
| Audio.110 | — | The native close action is missing. | Linux [Tour](../support/inspection.fpas) inspects the cards and uses Next, Back, Done and close. |
| Audio.119 | — | A closed tour left its overlay in the snapshot. | Linux [Tour](../support/inspection.fpas) inspects the cards and uses Next, Back, Done and close. |
| Audio.144 | Window.SetReducedMotion(true); Step(Session); Step(Session); | The synth must show the original knob values and master meter. | Partial [AudioMatchesCuiPixelForPixel](../pixels.fpas). Mixer and synth images at multiple widths, no strip metadata. |
| Audio.156 | — | Unexpected mixer strip. | Partial [AudioMatchesCuiPixelForPixel](../pixels.fpas). Mixer and synth images at multiple widths, no strip metadata. |
| Audio.163 | Step(Session); Step(Session); | The mixer must wrap below the synth when the cards cannot fit side by side. | Partial [AudioMatchesCuiPixelForPixel](../pixels.fpas). Mixer and synth images at multiple widths, no strip metadata. |
| Audio.185 | Step(Session); Step(Session); Click(Session, 'audio-tour-open'); Click(Session, Tours.NextId('audio-tour')); Click(Session, Tours.BackId('audio-tour')); Click(Session, Tours.NextId('audio-tour')); Focus(Session, Tours.NextId('audio-tour')); Key(Session, 2); | The last step needs its native Done action. | Linux [Tour](../support/inspection.fpas) inspects the cards and uses Next, Back, Done and close. |
| Audio.201 | Click(Session, Tours.NextId('audio-tour')); Click(Session, 'audio-tour-open'); Key(Session, 3); Click(Session, 'audio-tour-open'); Click(Session, Tours.CloseId('audio-tour')); Focus(Session, Cutoff); Key(Session, 5); | Delete must restore the logarithmic cutoff reset. | [Linux evidence](../support/media.fpas), Windows pending |
| Audio.218 | Step(Session); Step(Session); Step(Session); | Dragging the pan knob upward must increase its value. | [Linux evidence](../support/media.fpas), Windows pending |
| Audio.231 | Focus(Session, Kick); Step(Session); Step(Session); | The focused fader must receive the wheel. | Linux [Mixer](../support/media.fpas). Wheel and Home on Vocals. |
| Audio.233 | Key(Session, 11); | Home must move only the focused fader to its lower bound. | Partial [Mixer](../support/media.fpas). Home on Vocals leaves Kick unchanged. Other faders are not individually compared. |
| Audio.246 | A.Send(Session, State.Msg.Show(State.Page.Overview)); A.Send(Session, State.Msg.Show(State.Page.Audio)); Step(Session); | While a signal reply is held, the mixer must stay usable at its previous signal phase. | Product. Signal updates use elapsed time without a held reply. |
| Audio.250 | — | Navigation must preserve the mixer value. | [Linux evidence](../support/media.fpas), Windows pending |
| Audio.254 | Step(Session); | Releasing one signal reply must advance the meter by one tick. | Product. Signal updates use elapsed time without a held reply. |
| Audio.263 | A.Send(Session, State.Msg.Show(State.Page.Overview)); | Leaving Audio must cancel the held signal reply. | Product. Signal updates use elapsed time without a held reply. |
| Audio.265 | Step(Session); | The cancelled reply must leave the signal phase unchanged. | Product. Signal updates use elapsed time without a held reply. |

## [BoardContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/BoardContract.fpas)

Drawing → Canvas. Checks: 20. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Inject:34 Selection:61 Reduce:62 View:76 Frames:93 Click:100 Trip:168 Reduce:169 Frames:175 ClickAt:182 Click:198 Drag:203 IdeaCapacity:333 Verify:350

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Board.97 | — | The board selection session closed. | Host. Standalone selection and event delivery in the board binding. |
| Board.128 | Frames(Driver, 2); Frames(Driver, 1); Frames(Driver, 4); Window.SetReducedMotion(true); Frames(Session, 4); | An empty board selection must not send a duplicate. | Host. Standalone selection and event delivery in the board binding. |
| Board.136 | — | The selection board must expose its bounds. | Host. Standalone selection and event delivery in the board binding. |
| Board.138 | Click(Session, Bounds.X + 70.0F, Bounds.Y + 65.0F); | Clicking a card must report its ID once. | Host. Standalone selection and event delivery in the board binding. |
| Board.148 | Frames(Session, 4); | Ctrl+A must report both IDs in drawing order. | Host. Standalone selection and event delivery in the board binding. |
| Board.154 | Click(Session, Bounds.X + 250.0F, Bounds.Y + 70.0F); | Clicking a line must replace the card selection. | Host. Standalone selection and event delivery in the board binding. |
| Board.162 | Frames(Session, 4); | Escape must report the cleared selection once. | Host. Standalone selection and event delivery in the board binding. |
| Board.179 | — | The trip board session closed. | Linux [Open](../support/steps.fpas). Present Canvas. |
| Board.242 | Frames(Driver, 2); Frames(Driver, 1); Frames(Driver, 1); Frames(Driver, 4); Window.SetReducedMotion(true); Frames(Session, 20); Click(Session, 'canvas-board-pack-1'); | The Rain jacket checkbox must update the packing list. | Partial [Verify](../reference/canvaspage.fpas). Packing, rename, creation and movement in the view replay. |
| Board.252 | Click(Session, 'canvas-board-title-0'); Frames(Session, 1); Frames(Session, 4); | The title edit must reach the trip. | Partial [Verify](../reference/canvaspage.fpas). Packing, rename, creation and movement in the view replay. |
| Board.264 | ClickAt(Session, Bounds.X + 230.0F, Bounds.Y + 117.0F); Frames(Session, 1); Frames(Session, 4); | The line label must reach the trip. | Partial [CanvasMaintainsConnectionsAndIndependentCameras](../navigationmodel.fpas). Model checks omit native hit targets. |
| Board.280 | Frames(Session, 2); Frames(Session, 1); Frames(Session, 3); | The empty board area must open the New idea action. | Partial [CanvasMaintainsConnectionsAndIndependentCameras](../navigationmodel.fpas). Model checks omit native hit targets. |
| Board.285 | Click(Session, Menus.ItemId(MenuId, 'new-idea')); | The menu must add an idea at the clicked canvas point. | Partial [Verify](../reference/canvaspage.fpas). Packing, rename, creation and movement in the view replay. |
| Board.291 | Drag(Session, Bounds.X + 330.0F, Bounds.Y + 179.0F, Bounds.X + 350.0F, Bounds.Y + 189.0F); | Dragging a card must persist its rectangle in the trip. | Partial [Verify](../reference/canvaspage.fpas). Packing, rename, creation and movement in the view replay. |
| Board.301 | Frames(Session, 4); Drag(Session, Bounds.X + 472.0F, Bounds.Y + 176.0F, Bounds.X + 541.0F, Bounds.Y + 312.0F); | Dropping a connection on the canvas must create a joined idea. | Partial [CanvasMaintainsConnectionsAndIndependentCameras](../navigationmodel.fpas). Model checks omit native hit targets. |
| Board.317 | Frames(Session, 2); Frames(Session, 4); | Wheel zoom must reach the trip model. | Partial [CanvasMaintainsConnectionsAndIndependentCameras](../navigationmodel.fpas). Model checks omit native hit targets. |
| Board.319 | Click(Session, 'board-start-over'); | Start over must restore the original ideas and lines. | Partial [CanvasMaintainsConnectionsAndIndependentCameras](../navigationmodel.fpas). Model checks omit native hit targets. |
| Board.324 | — | Start over must keep the packing list and zoom. | Partial [CanvasMaintainsConnectionsAndIndependentCameras](../navigationmodel.fpas). Model checks omit native hit targets. |
| Board.340 | — | The trip accepts sixteen ideas before Start over. | Product. No sixteen-card limit. |
| Board.343 | — | Deleting an idea must not reuse its slot before Start over. | Product. No sixteen-card limit. |

## [ButtonsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ButtonsContract.fpas)

Buttons → Buttons. Checks: 15. [Native checks and limits](phase-4.md#interaction).

Routines by line — Verify:19 Inject:20 Step:29 Press:34 Release:44 Click:54 DeletedToasts:60

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Buttons.31 | — | The gallery closed during the Buttons examples. | Linux [Send](../support/steps.fpas). Require frames and usable targets. |
| Buttons.37 | — | A.Check(Box.Width > 0.0F and Box.Height > 0.0F, 'Missing hit area: ' + Id); | Linux [Send](../support/steps.fpas). Require frames and usable targets. |
| Buttons.90 | Window.SetReducedMotion(true); Step(Session); Step(Session); | Save must start idle. | [Linux evidence](../support/journeys.fpas), Windows pending |
| Buttons.92 | Click(Session, 'save'); | Save must show its loading state. | [Linux evidence](../support/journeys.fpas), Windows pending |
| Buttons.97 | Click(Session, 'finish-save'); | Reset must restore the save button. | [Linux evidence](../support/journeys.fpas), Windows pending |
| Buttons.98 | — | Disabled must reject input. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Buttons.99 | — | Selected must start selected. | Linux [Actions](../support/interaction.fpas) checks the selected flag. |
| Buttons.104 | Click(Session, Id); | The button group must remain a preview. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Buttons.107 | — | The install command must have a copy action. | Product. Install only emits Preview. |
| Buttons.111 | — | Both segmented examples must start at the first option. | Linux [Actions](../support/interaction.fpas). Independent initial and retained segments. |
| Buttons.116 | Click(Session, 'view', '1'); | Board must change only the view. | Linux [Actions](../support/interaction.fpas). Independent initial and retained segments. |
| Buttons.123 | Click(Session, 'range', '2'); A.Send(Session, State.Msg.Show(State.Page.Overview)); A.Send(Session, State.Msg.Show(State.Page.Buttons)); | Board and Month must remain selected after returning to Buttons. | Linux [Actions](../support/interaction.fpas). Independent initial and retained segments. |
| Buttons.129 | Click(Session, 'hold-delete'); | A short click must leave the hold action unconfirmed. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Buttons.137 | Press(Session, 'hold-delete'); Step(Session); | A continuous hold must show the original Deleted toast. | Linux [HoldConfirmsOnce](../behavior/details.fpas) verifies Deleted during the hold and one toast after release. |
| Buttons.139 | Release(Session); | Releasing the button must keep one confirmation toast. | Linux [HoldConfirmsOnce](../behavior/details.fpas) verifies Deleted during the hold and one toast after release. |

## [CanvasBarsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/CanvasBarsContract.fpas)

Drawing → Canvas. Checks: 22. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — NodeStatus:25 UpdateStatus:26 View:40 Inject:58 Step:66 MovedSampleBounds:119 CapturePage:147 Inject:148 Verify:257

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| CanvasBars.69 | — | The node status session closed. | Host. Standalone graph status, pin and fit API. |
| CanvasBars.92 | Window.SetReducedMotion(true); Step(Session); | Node status must report both connected native pins once. | Host. Standalone graph status, pin and fit API. |
| CanvasBars.104 | — | The node status graph has no bounds. | Host. Standalone graph status, pin and fit API. |
| CanvasBars.113 | Step(Session); Step(Session); Step(Session); | Node status must report the selected native node once. | Host. Standalone graph status, pin and fit API. |
| CanvasBars.122 | — | Fit must use the original content bounds while the specimen positions match. | Host. Standalone graph status, pin and fit API. |
| CanvasBars.136 | — | Fit bounds must include nodes moved left and above the original canvas. | Host. Standalone graph status, pin and fit API. |
| CanvasBars.141 | — | Fit bounds must include the rightmost and lowest displaced node specimens. | Host. Standalone graph status, pin and fit API. |
| CanvasBars.193 | Window.SetLeftButton(Button = 1); Window.SetKey(cast Keys.Key.Escape as int, true); Window.SetKey(cast Keys.Key.Escape as int, false); Window.SetReducedMotion(true); | The canvas gallery closed. | Linux [Canvas](../support/editing.fpas). Frame guards during edits. |
| CanvasBars.204 | — | The gallery closed after scrolling. | Linux [Canvas](../support/editing.fpas). Frame guards during edits. |
| CanvasBars.211 | — | The canvas starts at 100 percent. | Partial [CanvasMaintainsConnectionsAndIndependentCameras](../navigationmodel.fpas). Camera state only. |
| CanvasBars.213 | discard Session.Post(State.Msg.Canvas(Canvas.Msg.Tick(8.0F))); | The canvas must keep drawing after the cursor sample hash wraps. | Linux [DrawAfterCursorHashWrap](../behavior/layout.fpas) samples the cursor at eight seconds, then checks the graph and changed geometry. |
| CanvasBars.214 | — | The result card is missing. | Linux [Canvas](../support/editing.fpas) scrolls to the result and checks its title in a software window. |
| CanvasBars.222 | — | The canvas gallery closed while scrolling to the files. | Partial [Verify](../reference/canvaspage.fpas). File selection and clear replay, no one-to-one guard at each step. |
| CanvasBars.223 | — | The canvas gallery closed after scrolling to the files. | Partial [Verify](../reference/canvaspage.fpas). File selection and clear replay, no one-to-one guard at each step. |
| CanvasBars.229 | — | The canvas gallery closed after moving to a file. | Partial [Verify](../reference/canvaspage.fpas). File selection and clear replay, no one-to-one guard at each step. |
| CanvasBars.231 | — | The canvas gallery closed after pressing a file. | Partial [Verify](../reference/canvaspage.fpas). File selection and clear replay, no one-to-one guard at each step. |
| CanvasBars.233 | — | The canvas gallery closed after selecting a file. | Partial [Verify](../reference/canvaspage.fpas). File selection and clear replay, no one-to-one guard at each step. |
| CanvasBars.234 | — | The canvas gallery closed before showing the selection. | Partial [Verify](../reference/canvaspage.fpas). File selection and clear replay, no one-to-one guard at each step. |
| CanvasBars.235 | — | The fourth file must become selected. | Partial [Verify](../reference/canvaspage.fpas). Select a different file. |
| CanvasBars.242 | — | The canvas gallery closed after Escape. | Partial [Verify](../reference/canvaspage.fpas). File selection and clear replay, no one-to-one guard at each step. |
| CanvasBars.243 | — | The canvas gallery closed before clearing the selection. | Partial [Verify](../reference/canvaspage.fpas). File selection and clear replay, no one-to-one guard at each step. |
| CanvasBars.245 | — | A.Check( A.Control(Session, 'canvas-file-' + Index.ToString()).Value = 'false', 'Escape must clear selected files.' ); | Linux [Verify](../reference/canvaspage.fpas). Clear all five items. |

## [CaptureContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/CaptureContract.fpas)

Capture → Capture. Checks: 6. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — Verify:19 Inject:20 Step:29 HasClear:34

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Capture.31 | — | The Capture page closed unexpectedly. | Linux [Open](../support/steps.fpas). Present Capture. |
| Capture.57 | Window.SetReducedMotion(true); Step(Session); Step(Session); | The Capture page must show its three original sections. | Partial [CaptureMatchesCuiPixelForPixel](../pixels.fpas). Image at multiple widths, no independent label or diameter assertion. |
| Capture.64 | — | Unexpected avatar diameter. | Partial [CaptureMatchesCuiPixelForPixel](../pixels.fpas). Image at multiple widths, no independent label or diameter assertion. |
| Capture.66 | — | Unexpected empty signature pad. | Partial [CaptureMatchesCuiPixelForPixel](../pixels.fpas). Image at multiple widths, no independent label or diameter assertion. |
| Capture.87 | Step(Session); Step(Session); Step(Session); Step(Session); Step(Session); | Drawing must reveal the native Clear button. | Partial [Verify](../reference/captureinput.fpas). Draw and clear in direct replay. |
| Capture.100 | Step(Session); Step(Session); Step(Session); | The native Clear action must reset the pad. | Partial [Verify](../reference/captureinput.fpas). Draw and clear in direct replay. |

## [ColorEmojiContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ColorEmojiContract.fpas)

Smart → Smart and Fields → Edit. Checks: 17. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Verify:24 Update:25 Inject:46 Step:66 Click:71 Key:86 Focus:93 HasControl:101 Search:112

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| ColorEmoji.68 | — | The picker gallery closed unexpectedly. | Linux [Send](../support/steps.fpas). Require picker frames. |
| ColorEmoji.74 | — | A.Check(Box.Width > 0.0F and Box.Height > 0.0F, 'Missing native picker geometry for ' + Id); | Linux [Send](../support/steps.fpas). Require picker frames. |
| ColorEmoji.98 | A.Send(Session, State.Msg.Preview); | A.Check(A.Control(Session, Id).Focused, 'Focus did not reach ' + Id); | Linux [Pickers](../support/inspection.fpas) opens the select with Space, picks the previous country and restores swatch focus on Escape. |
| ColorEmoji.154 | Click(Session, Emojis.SearchId(Emoji)); Step(Session); Step(Session); Key(Session, 2); Window.SetReducedMotion(true); Step(Session); Step(Session); | The Inputs card must show the original brand swatch. | Partial [Inputs](../support/editing.fpas). RGB value, no color caption. |
| ColorEmoji.163 | Focus(Session, Brand); Key(Session, 8); Click(Session, Brand); | The native palette must expose both color surfaces. | Linux [ApplyPresetThenExternalColor](../behavior/targets.fpas) distinguishes both drag regions, selects green and checks the updated RGB and alpha after a hue change. |
| ColorEmoji.169 | Click(Session, Colors.PresetId(Brand, 3)); | The native preset must update the brand swatch. | Linux [ApplyPresetThenExternalColor](../behavior/targets.fpas) distinguishes both drag regions, selects green and checks the updated RGB and alpha after a hue change. |
| ColorEmoji.175 | A.Send(Session, State.Msg.Inputs(Inputs.Msg.SetBrandColor(new Graphics.Color(255, 0, 0, 137)))); Click(Session, Colors.HueId(Brand), 1.0F / 3.0F); | Hue input must start from the latest model RGB and preserve alpha. | Linux [ApplyPresetThenExternalColor](../behavior/targets.fpas) distinguishes both drag regions, selects green and checks the updated RGB and alpha after a hue change. |
| ColorEmoji.181 | Key(Session, 3); | Escape must close the color popup and return focus to the swatch. | Linux [Pickers](../support/inspection.fpas) opens the select with Space, picks the previous country and restores swatch focus on Escape. |
| ColorEmoji.190 | A.Send(Session, State.Msg.Show(State.Page.SmartInputs)); Step(Session); Step(Session); | The original message text must be editable. | Partial [SmartInputsMatchCuiPixelForPixel](../pixels.fpas). Popup, search and group images without focused emoji identity. |
| ColorEmoji.196 | Click(Session, Trigger); | The original emoji popup must show native search. | Partial [SmartInputsMatchCuiPixelForPixel](../pixels.fpas). Popup, search and group images without focused emoji identity. |
| ColorEmoji.207 | Step(Session); | CUI must load the Windows emoji font. | Host. Windows emoji font loading. |
| ColorEmoji.213 | Key(Session, 3); Click(Session, Emojis.GroupId(Emoji, 2)); | A group tab must browse without inserting text. | Partial [SmartInputsMatchCuiPixelForPixel](../pixels.fpas). Popup, search and group images without focused emoji identity. |
| ColorEmoji.219 | Click(Session, Emojis.ToneSelectorId(Emoji)); Click(Session, Emojis.ToneId(Emoji, 3)); | The native tone selector must update the model. | Partial [Verify](../reference/smartpage.fpas). Check tone and insertion, no independent history order. |
| ColorEmoji.224 | — | Enter in emoji search must insert the selected result and close the popup. | Partial [SmartInputsMatchCuiPixelForPixel](../pixels.fpas). Popup, search and group images without focused emoji identity. |
| ColorEmoji.228 | — | Choosing an emoji must return focus to its trigger. | Partial [Verify](../reference/smartpage.fpas). Check tone and insertion, no independent history order. |
| ColorEmoji.234 | Key(Session, 2); | Recent emoji and skin tone must survive closing and reopening the popup. | Partial [Verify](../reference/smartpage.fpas). Check tone and insertion, no independent history order. |
| ColorEmoji.240 | — | A tone-capable emoji must be appended as one complete Unicode sequence. | Partial [Verify](../reference/smartpage.fpas). Check tone and insertion, no independent history order. |

## [CompletionContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/CompletionContract.fpas)

Smart → Smart and Fields → Edit. Checks: 48. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Verify:23 Inject:24 Step:49 Press:54 Click:62 MainOffset:78 VerifyPageNavigation:83 Toast:166

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Completion.51 | — | The gallery closed during the original examples. | Linux [Send](../support/steps.fpas). Require presentation. |
| Completion.65 | — | A.Check(Box.Width > 0.0F and Box.Height > 0.0F, 'The gallery control has no hit area: ' + Id); | Linux [Send](../support/steps.fpas). Require presentation. |
| Completion.89 | Step(Session); Step(Session); Click(Session, 'drawer-open'); | The compact drawer must open. | Linux [Edit](../support/journeys.fpas). Compact drawer opens. |
| Completion.99 | Step(Session); Press(Session, Keys.Key.K, Primary); | Primary+K must open the palette above the drawer and give it input. | Linux [PaletteCommandsRouteAndChangeAppearance](../navigationmodel.fpas). Dispatch both shortcuts and dismiss independently. |
| Completion.105 | Press(Session, Keys.Key.Escape); | Palette dismissal must leave the drawer open. | Linux [PaletteCommandsRouteAndChangeAppearance](../navigationmodel.fpas). Dispatch both shortcuts and dismiss independently. |
| Completion.110 | Press(Session, Keys.Key.Escape); | The drawer must still dismiss normally. | Linux [PaletteCommandsRouteAndChangeAppearance](../navigationmodel.fpas). Dispatch both shortcuts and dismiss independently. |
| Completion.117 | Step(Session); Step(Session); | Compact Overview must scroll before navigation. | Partial [AllDestinationsCloseTheDrawerAndResetScroll](../navigationmodel.fpas). Model scroll only. |
| Completion.119 | Click(Session, 'browse'); | Browse components must open the Buttons page. | Linux [Overview](../support/interaction.fpas). Browse to Buttons. |
| Completion.120 | — | Browse components must keep the main scroll position. | Partial [Overview](../support/interaction.fpas) switches pages at the initial position. Compare a nonzero offset separately. |
| Completion.130 | Press(Session, Keys.Key.K, Primary); Step(Session); Step(Session); Press(Session, Keys.Key.Enter); | The palette action must return to Overview. | Partial [AllDestinationsCloseTheDrawerAndResetScroll](../navigationmodel.fpas). Model scroll only. |
| Completion.131 | — | Palette navigation must keep the main scroll position. | Partial [AllDestinationsCloseTheDrawerAndResetScroll](../navigationmodel.fpas). Model scroll only. |
| Completion.139 | Step(Session); Step(Session); | The wide Overview must be scrolled before sidebar activation. | Partial [AllDestinationsCloseTheDrawerAndResetScroll](../navigationmodel.fpas). Model scroll only. |
| Completion.152 | Window.SetTheme( Click(Session, 'navigation', 'overview'); | Sidebar reselection must target the start. | Partial [AllDestinationsCloseTheDrawerAndResetScroll](../navigationmodel.fpas). Model scroll only. |
| Completion.157 | Window.SetReducedMotion(true); Step(Session); | The original scroll offset must remain visible while CUI moves the same viewport. | Partial [AllDestinationsCloseTheDrawerAndResetScroll](../navigationmodel.fpas). Model scroll only. |
| Completion.200 | Window.SetReducedMotion(true); Step(Session); Step(Session); | The workspace preference starts clear. | Partial [OverviewMatchesCuiPixelForPixel](../pixels.fpas). Multiple widths, no individual passive card bounds. |
| Completion.207 | — | The three Overview metrics must share one equal-width and equal-height row. | Partial [OverviewMatchesCuiPixelForPixel](../pixels.fpas). Multiple widths, no individual passive card bounds. |
| Completion.216 | — | Workspace and Team must share their grid row. | Partial [OverviewMatchesCuiPixelForPixel](../pixels.fpas). Multiple widths, no individual passive card bounds. |
| Completion.220 | — | The original Owner badge is missing. | Partial [OverviewMatchesCuiPixelForPixel](../pixels.fpas). Multiple widths, no individual passive card bounds. |
| Completion.232 | Step(Session); Step(Session); | A compact Overview must reflow the metrics into two columns. | Partial [OverviewMatchesCuiPixelForPixel](../pixels.fpas). Multiple widths, no individual passive card bounds. |
| Completion.237 | — | Workspace and Team must stack when their minimum widths cannot fit. | Partial [OverviewMatchesCuiPixelForPixel](../pixels.fpas). Multiple widths, no individual passive card bounds. |
| Completion.245 | Step(Session); Step(Session); | Overview must restore three columns after widening. | Partial [OverviewMatchesCuiPixelForPixel](../pixels.fpas). Multiple widths, no individual passive card bounds. |
| Completion.252 | Click(Session, 'team-invite'); | Team Invite is a preview button without a dialog. | Product. Invite is a preview. |
| Completion.257 | Click(Session, 'overview-palette'); | Overview must open the command palette. | Linux [Edit](../support/journeys.fpas). Palette trigger and Escape. |
| Completion.262 | Press(Session, Keys.Key.Escape); | Escape must return to Overview. | Linux [Edit](../support/journeys.fpas). Palette trigger and Escape. |
| Completion.264 | Press(Session, Keys.Key.K, Primary); | Primary+K must open the command palette. | Linux [PaletteCommandsRouteAndChangeAppearance](../navigationmodel.fpas). Dispatch K. |
| Completion.269 | Press(Session, Keys.Key.K, Primary); | Primary+K must close the open command palette. | Linux [PaletteCommandsRouteAndChangeAppearance](../navigationmodel.fpas). Dispatch K. |
| Completion.274 | Press(Session, Keys.Key.J, Primary); | Primary+J must switch Overview to dark. | Linux [PaletteCommandsRouteAndChangeAppearance](../navigationmodel.fpas). Dispatch J twice. |
| Completion.279 | Press(Session, Keys.Key.J, Primary); | Primary+J must switch Overview back to light. | Linux [PaletteCommandsRouteAndChangeAppearance](../navigationmodel.fpas). Dispatch J twice. |
| Completion.285 | Click(Session, 'workspace-summary'); | The form must update the weekly summary. | Partial [OverviewSharesTheProfileAndSummaryAcrossPages](../navigationmodel.fpas). Model only. |
| Completion.291 | Click(Session, 'workspace-name'); Press(Session, Keys.Key.K, Primary); | Editing must retain primary+K. | Linux [EditorOwnsPrimaryShortcuts](../behavior/targets.fpas) contrasts idle primary+J with K and J while editing. |
| Completion.293 | Press(Session, Keys.Key.J, Primary); | Editing must retain primary+J. | Linux [EditorOwnsPrimaryShortcuts](../behavior/targets.fpas) contrasts idle primary+J with K and J while editing. |
| Completion.304 | Step(Session); Step(Session); Step(Session); | The workspace name did not accept the edit. | Partial [OverviewSharesTheProfileAndSummaryAcrossPages](../navigationmodel.fpas). Model only. |
| Completion.307 | Click(Session, 'workspace-create'); | Create workspace must show the original success toast. | Linux [CreateWorkspaceNotice](../behavior/surfaces.fpas) checks one success card, its description and dismissal. |
| Completion.314 | Click(Session, Created + '/dismiss'); Click(Session, 'browse'); Click(Session, 'options'); Click(Session, 'options/delete'); | The Options menu must open the deletion dialog. | Linux [BothProjectDeletionLaunchers](../behavior/surfaces.fpas) opens the same dialog from Options and Overlays, cancels, confirms and dismisses Project deleted with Undo. |
| Completion.319 | Click(Session, 'delete-project-cancel'); | Cancel must not confirm deletion. | Linux [BothProjectDeletionLaunchers](../behavior/surfaces.fpas) opens the same dialog from Options and Overlays, cancels, confirms and dismisses Project deleted with Undo. |
| Completion.320 | — | Cancel must return control to the Buttons page. | Linux [BothProjectDeletionLaunchers](../behavior/surfaces.fpas) opens the same dialog from Options and Overlays, cancels, confirms and dismisses Project deleted with Undo. |
| Completion.325 | A.Send(Session, State.Msg.Show(State.Page.Overlays)); Click(Session, 'delete-project-open'); | Both launchers must show the original deletion dialog. | Linux [BothProjectDeletionLaunchers](../behavior/surfaces.fpas) opens the same dialog from Options and Overlays, cancels, confirms and dismisses Project deleted with Undo. |
| Completion.332 | Click(Session, 'delete-project-confirm'); | Confirmation must show the deletion toast. | Linux [BothProjectDeletionLaunchers](../behavior/surfaces.fpas) opens the same dialog from Options and Overlays, cancels, confirms and dismisses Project deleted with Undo. |
| Completion.334 | Click(Session, Deleted + '/action'); | Undo must dismiss the deletion toast. | Linux [BothProjectDeletionLaunchers](../behavior/surfaces.fpas) opens the same dialog from Options and Overlays, cancels, confirms and dismisses Project deleted with Undo. |
| Completion.337 | Click(Session, 'sheet-open'); | Notifications must start with the original preferences. | Product. No shared notification preference model in the native sample. |
| Completion.350 | Click(Session, 'notifications-comments'); Click(Session, 'notifications-mentions'); Click(Session, 'notifications-weekly'); Click(Session, 'sheet/close'); Click(Session, 'edit-profile-open'); | The workspace name must reach Edit profile. | Partial [OverviewSharesTheProfileAndSummaryAcrossPages](../navigationmodel.fpas). Shared data only, no summary text. |
| Completion.354 | — | Mentions must share the profile switch. | Product. No shared notification preference model in the native sample. |
| Completion.360 | Click(Session, 'edit-profile-cancel'); A.Send(Session, State.Msg.Show(State.Page.Selection)); | The notification preferences must reach Selection. | Product. No shared notification preference model in the native sample. |
| Completion.368 | — | Selection must show the workspace summary value in its disabled checkbox. | Partial [OverviewSharesTheProfileAndSummaryAcrossPages](../navigationmodel.fpas). Shared data only, no summary text. |
| Completion.376 | A.Send(Session, State.Msg.Show(State.Page.Overview)); | Overview must retain the summary preference. | Partial [OverviewSharesTheProfileAndSummaryAcrossPages](../navigationmodel.fpas). Shared data only, no summary text. |
| Completion.382 | Click(Session, 'workspace-summary'); A.Send(Session, State.Msg.Show(State.Page.Selection)); | Clearing the summary must update Selection. | Partial [OverviewSharesTheProfileAndSummaryAcrossPages](../navigationmodel.fpas). Shared data only, no summary text. |
| Completion.394 | A.Send(Session, State.Msg.Show(State.Page.Disclosure)); Step(Session); Step(Session); Click(Session, 'archive-conversations'); | Archiving three conversations must show a native toast. | Linux [Disclosure](../support/inspection.fpas) reads the three-conversation notification and dismisses it through Undo. |
| Completion.397 | Click(Session, Archived + '/action'); | Undo must dismiss the archive toast. | Linux [Disclosure](../support/inspection.fpas) reads the three-conversation notification and dismisses it through Undo. |

## [ContextContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ContextContract.fpas)

Overlay → ShowOverlay or CloseOverlay. Checks: 16. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:19 Control:26 Validation:37 Reject:38 Verify:75 Update:76 Inject:85 Step:104 Open:108 Key:118

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Context.22 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helper. |
| Context.34 | — | raise new Sys.InvalidOperationException('Missing context menu control: ' + Id); | Harness. Failure helper. |
| Context.47 | — | Invalid or non-graphical context menus must fail before presentation. | Host. CLR target preflight. |
| Context.59 | — | Reject(Node, V.Target.Terminal); | Host. CLR target preflight. |
| Context.60 | — | Reject(Node, V.Target.Portable); | Host. CLR target preflight. |
| Context.61 | — | Reject( M.ContextMenu of int('context', B.Button of int('context/copy', 'Collision', 0), Entries), V.Target.Graphical ); | Host. CLR target preflight. |
| Context.65 | — | Reject( M.ContextMenu of int('context', E.Text of int('Target'), &#91;Entries&#91;0&#93;, Entries&#91;0&#93;&#93;), V.Target.Graphical ); | Host. CLR target preflight. |
| Context.106 | — | The context menu frame closed. | Linux [Overlays](../support/interaction.fpas). Require presentation. |
| Context.116 | Step(Session); Step(Session); | Right click must open CUI at the pointer. | Linux [Context](../support/inspection.fpas) verifies the card, pointer anchor, commands, dispatch, restored bounds and outside dismissal. |
| Context.146 | Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); | The gallery needs a real context target. | Linux [Context](../support/inspection.fpas) verifies the card, pointer anchor, commands, dispatch, restored bounds and outside dismissal. |
| Context.148 | — | The context menu must attach to the native hoverable card. | Linux [Context](../support/inspection.fpas) verifies the card, pointer anchor, commands, dispatch, restored bounds and outside dismissal. |
| Context.153 | — | Native context commands are missing. | Linux [Context](../support/inspection.fpas) verifies the card, pointer anchor, commands, dispatch, restored bounds and outside dismissal. |
| Context.163 | Key(Session, 10); Key(Session, 10); Key(Session, 2); | Choosing must dispatch once and close. | Linux [Context](../support/inspection.fpas) verifies the card, pointer anchor, commands, dispatch, restored bounds and outside dismissal. |
| Context.170 | Step(Session); | The context target must recover its resting bounds after the pointer leaves. | Linux [Context](../support/inspection.fpas) verifies the card, pointer anchor, commands, dispatch, restored bounds and outside dismissal. |
| Context.176 | Key(Session, 3); | Escape must close without a command. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Context.187 | Step(Session); Step(Session); | An outside click must close without a command. | Linux [Context](../support/inspection.fpas) verifies the card, pointer anchor, commands, dispatch, restored bounds and outside dismissal. |

## [CredentialFieldsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/CredentialFieldsContract.fpas)

Fields → Edit. Checks: 22. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Check:21 Control:28 CodeToasts:39 Reject:51 Validate:63 Verify:95 Inject:96 Step:116 Click:120 TypeText:132 Key:138

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| CredentialFields.24 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Rejection helper. |
| CredentialFields.36 | — | raise new Sys.InvalidOperationException('Missing input control ' + Id); | Harness. Rejection helper. |
| CredentialFields.56 | — | Check(Error.Message.Contains(Expected), Error.Message); | Harness. Rejection helper. |
| CredentialFields.60 | — | Input preflight accepted an invalid view. | Harness. Rejection helper. |
| CredentialFields.67 | — | Reject( Tags.TagInput of string('topics', &#91;'two, tags'&#93;, TagMessage), V.Target.Graphical, 'commas' ); | Host. CLR field option validation. |
| CredentialFields.72 | — | Reject( Codes.OneTimeCodeInput of string('otp', '7-', Identity), V.Target.Graphical, 'ASCII letters and digits' ); | Host. CLR field option validation. |
| CredentialFields.77 | — | Reject(Tags.TagInput of string('topics', &#91;&#93;, TagMessage), V.Target.Terminal, 'Graphical profile'); | Host. CLR field option validation. |
| CredentialFields.78 | — | Reject( Codes.OneTimeCodeInput of string('otp', '', Identity), V.Target.Terminal, 'Graphical profile' ); | Host. CLR field option validation. |
| CredentialFields.83 | — | Reject( Strength.PasswordStrengthMeter of string('strength', ''), V.Target.Terminal, 'Graphical profile' ); | Host. CLR field option validation. |
| CredentialFields.118 | — | The Inputs page closed. | Linux [Inputs](../support/editing.fpas). Require input frames. |
| CredentialFields.123 | — | Check(Box.Width > 0 and Box.Height > 0, 'The input action must be visible: ' + Id); | Linux [Inputs](../support/editing.fpas). Require input frames. |
| CredentialFields.170 | Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Step(Session); | The card must show the original topics, verification code and password in order. | Partial [Inputs](../support/editing.fpas). Initial tags and code, no section labels. |
| CredentialFields.181 | Click(Session, 'input-topics'); TypeText(Session, 'café,'); TypeText(Session, 'graphics'); Key(Session, Keys.Key.Enter); | Comma and Enter must commit complete UTF-8 tags. | Linux [TagDraftCommitsAtCommaOrEnter](../behavior/retained.fpas). UTF-8, commit and Backspace. |
| CredentialFields.186 | Key(Session, Keys.Key.Backspace); | Backspace in an empty draft must remove the last tag. | Linux [TagDraftCommitsAtCommaOrEnter](../behavior/retained.fpas). UTF-8, commit and Backspace. |
| CredentialFields.191 | Click(Session, Tags.RemoveId('input-topics', 1)); | The native remove action must remove the clicked tag. | Linux [RemoveMiddleTag](../behavior/targets.fpas) clicks the middle remove action. |
| CredentialFields.198 | Click(Session, 'input-code'); TypeText(Session, 'A-'); | Partial codes must ignore punctuation and leave completion pending. | Linux [Inputs](../support/editing.fpas) ignores punctuation, waits for completion and keeps one code notification on repaint. |
| CredentialFields.203 | TypeText(Session, 'c3'); | Completing the code must trigger exactly one toast and expose only the entered length. | Partial [Inputs](../support/editing.fpas) verifies exactly one toast and redaction. The driver omits the code length as well. |
| CredentialFields.208 | Step(Session); | Repainting a complete code must not trigger another toast. | Linux [Inputs](../support/editing.fpas) ignores punctuation, waits for completion and keeps one code notification on repaint. |
| CredentialFields.210 | Key(Session, Keys.Key.Escape); | Escape must release code input focus. | [Linux evidence](../support/editing.fpas), Windows pending |
| CredentialFields.214 | Click(Session, 'input-password'); TypeText(Session, 'PixelExample7!'); | Editing Password must update the strength meter beside New password. | Partial [Inputs](../support/editing.fpas). Both password fields update shared data, no strength label. |
| CredentialFields.222 | Click(Session, 'input-new-password'); Key(Session, Keys.Key.A, cast Keys.PrimaryModifier() as int); TypeText(Session, 'P'); | Shortening New password must update the meter and show the Password validation error. | Partial [Inputs](../support/editing.fpas). Both password fields update shared data, no strength label. |
| CredentialFields.229 | TypeText(Session, 'ixelExample7!'); | Password edits must update the native meter while both password snapshots stay redacted. | Partial [Inputs](../support/editing.fpas). Both password fields update shared data, no strength label. |
