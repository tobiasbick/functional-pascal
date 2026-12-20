# Fixture checks 2 — 252

See the [reading guide](README.md).

## [CuiCapabilitiesContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/CuiCapabilitiesContract.fpas)

Public host and widget validation. Checks: 24. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Verify:45 Control:46 Inject:57 Click:65 Update:79 View:117

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| CuiCapabilities.54 | — | raise new Sys.InvalidOperationException('Missing control ' + Id); | Harness. Session assertion helper. |
| CuiCapabilities.68 | — | Button needs a hit area. | Linux [Send](../support/steps.fpas). Frames required for input. |
| CuiCapabilities.72 | — | The session failed during pointer press. | Linux [Send](../support/steps.fpas). Frames required for input. |
| CuiCapabilities.74 | — | The session failed during pointer release. | Linux [Send](../support/steps.fpas). Frames required for input. |
| CuiCapabilities.76 | — | The session failed after the click. | Linux [Send](../support/steps.fpas). Frames required for input. |
| CuiCapabilities.148 | — | Curve sampling failed. | Host. Binding sampling and global query. |
| CuiCapabilities.162 | — | Gradient sampling failed. | Host. Binding sampling and global query. |
| CuiCapabilities.163 | — | Query did not match the displayed condition. | Host. Binding sampling and global query. |
| CuiCapabilities.192 | — | The session failed to present. | Host. CLR desktop session and dialogs. |
| CuiCapabilities.194 | — | Window state is invalid. | Host. CLR desktop session and dialogs. |
| CuiCapabilities.195 | — | Unexpected file drag. | Host. CLR desktop session and dialogs. |
| CuiCapabilities.196 | — | Nested disabled state was lost. | Partial [Layout](../support/chrome.fpas). Disable a frame and recover, no nested CLR scopes. |
| CuiCapabilities.197 | — | Disabled scope leaked into its sibling. | Partial [Layout](../support/chrome.fpas). Disable a frame and recover, no nested CLR scopes. |
| CuiCapabilities.199 | discard Session.Post(Message.Read); | The session failed to deliver host requests. | Partial [Layout](../support/chrome.fpas). Disable a frame and recover, no nested CLR scopes. |
| CuiCapabilities.200 | — | Presented geometry was not returned. | Partial [Layout](../support/chrome.fpas). Disable a frame and recover, no nested CLR scopes. |
| CuiCapabilities.201 | — | Window observation was not returned from the command. | Partial [Layout](../support/chrome.fpas). Disable a frame and recover, no nested CLR scopes. |
| CuiCapabilities.202 | — | Disabled control accepted input. | Partial [Layout](../support/chrome.fpas). Disable a frame and recover, no nested CLR scopes. |
| CuiCapabilities.207 | Click(Session, 'blocked'); | Disabled control handled a click. | Partial [Layout](../support/chrome.fpas). Disable a frame and recover, no nested CLR scopes. |
| CuiCapabilities.209 | Click(Session, 'enabled'); | The sibling lost pointer input. | Partial [Layout](../support/chrome.fpas). Disable a frame and recover, no nested CLR scopes. |
| CuiCapabilities.214 | — | The session failed while the pointer was held. | Partial [Click](../support/steps.fpas). Verify normal release dispatch only. |
| CuiCapabilities.215 | — | The click-on-press scope did not activate on the press. | Partial [Click](../support/steps.fpas). Verify normal release dispatch only. |
| CuiCapabilities.217 | — | The session failed after the release. | Partial [Click](../support/steps.fpas). Verify normal release dispatch only. |
| CuiCapabilities.219 | — | The release activated a button again. | Partial [Click](../support/steps.fpas). Verify normal release dispatch only. |
| CuiCapabilities.220 | — | Canvas animation calls did not reach CUI. | Host. Canvas animation scope. |

## [DateCalendarContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DateCalendarContract.fpas)

Pickers → Picker and Fields → Edit. Checks: 12. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Verify:23 Update:24 Inject:50 Step:70 Bounds:75 Click:106 Key:120 Focus:127 HasControl:135 CheckDate:146

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DateCalendar.72 | — | The Inputs page closed unexpectedly. | Linux [Inputs](../support/editing.fpas). Require input frames. |
| DateCalendar.79 | — | A.Check(Box.Width > 0.0F and Box.Height > 0.0F, 'Missing native calendar geometry for ' + Id); | Linux [Inputs](../support/editing.fpas). Require input frames. |
| DateCalendar.101 | Step(Session); Step(Session); | raise new Sys.InvalidOperationException( 'Could not scroll the calendar control into view: ' + Id ); | Harness. Date lookup helper. |
| DateCalendar.132 | A.Send(Session, State.Msg.Preview); | A.Check(A.Control(Session, Id).Focused, 'Focus did not reach ' + Id); | Linux [DateKeyboardAndPopup](../behavior/details.fpas) targets the date field and checks focus. |
| DateCalendar.148 | — | The Due date field must show the model selection. | Partial [Inputs](../support/editing.fpas). Model date only. |
| DateCalendar.186 | Window.SetReducedMotion(true); Step(Session); Step(Session); | Due date must occupy the original Inputs grid cell. | Linux [Inputs](../support/editing.fpas). Due and Seats share a row. |
| DateCalendar.194 | — | Inputs must show the date field with its popup closed. | Linux [Pickers](../support/editing.fpas) checks picker widths and calendar visibility and focus across Escape. |
| DateCalendar.204 | Focus(Session, Due); Key(Session, Keys.Key.Up); Click(Session, Due); | The native picker must show its selected date. | Partial [DateKeyboardAndPopup](../behavior/details.fpas) opens the calendar with Enter and checks visible dates. The selected cell highlight is separate. |
| DateCalendar.211 | Click(Session, C.DayId(Due, Nov17)); | Selecting a date must close the popup and return focus to the field. | Failure [RestoreDateFocusAfterPointerSelection](../diagnostics/calendar.fpas) changes the date and closes the popup. The field loses focus. |
| DateCalendar.218 | Focus(Session, Due); Key(Session, Keys.Key.Enter); | Enter must open the focused field with the new selection. | Partial [ChooseDayAndReopen](../behavior/targets.fpas) checks the changed date and reopens November with Enter after explicit focus. The cell highlight remains unchecked. |
| DateCalendar.223 | Key(Session, Keys.Key.Escape); | Escape must dismiss the calendar and restore the field focus. | Linux [Pickers](../support/editing.fpas) checks picker widths and calendar visibility and focus across Escape. |
| DateCalendar.233 | Key(Session, Keys.Key.Enter); Click(Session, Next); Click(Session, Next); | The popup must browse across the year boundary. | Linux [BrowseIntoNextYear](../behavior/targets.fpas) clicks the next chevron twice and reaches January without changing the model date. |

## [DateRangeContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DateRangeContract.fpas)

Pickers → Picker and Fields → Edit. Checks: 14. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Verify:22 Update:23 Inject:39 Step:54 Click:59 Focus:74 Key:82 HasControl:89 DateText:100 CheckStay:105

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DateRange.56 | — | Date range gallery closed unexpectedly. | Linux [Pickers](../support/editing.fpas). Both fields measured. |
| DateRange.62 | — | A.Check(Box.Width > 0 and Box.Height > 0, 'No date range control geometry for ' + Id); | Linux [Pickers](../support/editing.fpas). Both fields measured. |
| DateRange.79 | A.Send(Session, State.Msg.Preview); | A.Check(A.Control(Session, Id).Focused, 'Focus did not reach ' + Id); | Linux [FocusRangeAndRuler](../behavior/details.fpas) checks range focus, Enter, Escape, ruler focus and four ticks with Shift+Right. |
| DateRange.107 | — | The stay picker and inline calendar must share the same selection. | Partial [Pickers](../support/editing.fpas). Field width and both endpoints. |
| DateRange.145 | Window.SetReducedMotion(true); Step(Session); Step(Session); | The original picker fields are 300 logical points wide. | [Linux evidence](../support/editing.fpas), Windows pending |
| DateRange.149 | — | The presets field must start with the original November selection. | [Linux evidence](../support/editing.fpas), Windows pending |
| DateRange.154 | — | The original inline calendar must present consecutive months across the year boundary. | Partial [Pickers](../support/editing.fpas). Field width and both endpoints. |
| DateRange.161 | Click(Session, Stay); | The second popup must show both months without the presets list. | Partial [PickersMatchCuiPixelForPixel](../pixels.fpas). Popup, preset and month navigation images, no cell IDs. |
| DateRange.169 | Key(Session, 3); Click(Session, Range); | The native presets are missing. | Partial [PickersMatchCuiPixelForPixel](../pixels.fpas). Popup, preset and month navigation images, no cell IDs. |
| DateRange.173 | Click(Session, TodayPreset); | A.Check( A.Control(Session, Range).Value = Today + '..' + Today and not HasControl(Session, TodayPreset), 'Today must propose a complete range and close the native popup.' ); | Partial [Verify](../reference/pickerinput.fpas). Today commits equal nonempty dates. No close observation. |
| DateRange.185 | Click(Session, R.DayId(Inline, Dec22)); Focus(Session, Stay); Key(Session, 2); Click(Session, R.DayId(Stay, Dec20)); | Completing the partial selection from the inline calendar must close the picker and restore focus. | Partial [Pickers](../support/editing.fpas) exercises inline endpoints. Completion of a partial selection in the popup remains open. |
| DateRange.193 | Key(Session, 6); Click(Session, R.DayId(Stay, Dec30)); | The picker stays open after its first endpoint. | Partial [PickersMatchCuiPixelForPixel](../pixels.fpas). Popup, preset and month navigation images, no cell IDs. |
| DateRange.198 | Key(Session, 3); | Escape must close the popup and return focus. | Linux [FocusRangeAndRuler](../behavior/details.fpas) checks range focus, Enter, Escape, ruler focus and four ticks with Shift+Right. |
| DateRange.206 | Click(Session, R.DayId(Inline, Jan4)); Click(Session, R.MonthId(Inline, true)); | Month navigation must browse the native calendar. | Partial [PickersMatchCuiPixelForPixel](../pixels.fpas). Popup, preset and month navigation images, no cell IDs. |

## [DesktopChromeContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DesktopChromeContract.fpas)

Desktop → Desktop and window host. Checks: 19. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — HasSceneTree:18 Run:29 Inject:30 Observe:46 Draw:63 Verify:207

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DesktopChrome.66 | — | The gallery closed. | Linux [Commands](../support/chrome.fpas). Present Desktop. |
| DesktopChrome.89 | Window.SetReducedMotion(true); | OpenGL capture fell back to software. | Host. OpenGL capture path. |
| DesktopChrome.101 | — | The native status item has geometry. | Product. No corresponding status or View menu command. |
| DesktopChrome.109 | — | A click on the status item switches encoding. | Product. No corresponding status or View menu command. |
| DesktopChrome.110 | — | The encoding change updates the same keyed item. | Product. No corresponding status or View menu command. |
| DesktopChrome.120 | — | Alt+V opens View. | Product. No corresponding status or View menu command. |
| DesktopChrome.124 | — | Enter toggles the first View command. | Product. No corresponding status or View menu command. |
| DesktopChrome.131 | A.Send(Session, State.Msg.Preview); | Right selects the next document. | Partial [DesktopRetainsTabsAndPanelsAcrossPages](../pageupdates.fpas). Model tabs and panels, no native drag geometry. |
| DesktopChrome.135 | — | Shift+Left moves the selected tab. | Partial [DesktopRetainsTabsAndPanelsAcrossPages](../pageupdates.fpas). Model tabs and panels, no native drag geometry. |
| DesktopChrome.139 | — | Ctrl+W closes the moved document. | Partial [DesktopRetainsTabsAndPanelsAcrossPages](../pageupdates.fpas). Model tabs and panels, no native drag geometry. |
| DesktopChrome.145 | — | The docking reference presents its active panels. | Partial [DesktopRetainsTabsAndPanelsAcrossPages](../pageupdates.fpas). Model tabs and panels, no native drag geometry. |
| DesktopChrome.156 | — | Closing the native scene tab updates the model. | Partial [DesktopRetainsTabsAndPanelsAcrossPages](../pageupdates.fpas). Model tabs and panels, no native drag geometry. |
| DesktopChrome.157 | — | A closed scene panel does not present its tree. | Partial [DesktopRetainsTabsAndPanelsAcrossPages](../pageupdates.fpas). Model tabs and panels, no native drag geometry. |
| DesktopChrome.160 | A.Send(Session, State.Msg.Desktop(Desktop.Msg.DockTool(new Toolbar.Event(5, 0)))); | Reset restores the scene panel. | [Linux evidence](../pageupdates.fpas), Windows pending |
| DesktopChrome.175 | — | Dragging the split divider updates the model. | Partial [DesktopRetainsTabsAndPanelsAcrossPages](../pageupdates.fpas). Model tabs and panels, no native drag geometry. |
| DesktopChrome.182 | A.Send(Session, State.Msg.Desktop(Desktop.Msg.ReadPlacement)); | Reading the placement returns it to the update. | Partial [Commands](../support/chrome.fpas). Request and replay a placement response. |
| DesktopChrome.184 | — | The placement reports the normal window at its opening size. | Partial [Commands](../support/chrome.fpas). Request and replay a placement response. |
| DesktopChrome.188 | — | The session reads the same placement outside an update. | Partial [Commands](../support/chrome.fpas). Request and replay a placement response. |
| DesktopChrome.197 | A.Send(Session, State.Msg.Desktop(Desktop.Msg.MoveWindow)); A.Send(Session, State.Msg.Desktop(Desktop.Msg.ReadPlacement)); | Moving the window places its content where the command asked. | Host. System window movement. |

## [DesktopCommandMappingContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DesktopCommandMappingContract.fpas)

Desktop → Desktop and window host. Checks: 12. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Payload:14 Check:29 Map:36 Verify:47

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DesktopCommandMapping.26 | — | Expected an owner-thread extension. | Harness. Owner and rejection helpers. |
| DesktopCommandMapping.32 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Owner and rejection helpers. |
| DesktopCommandMapping.73 | — | Mapping lost the native dialog kind. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.74 | — | Selected paths did not map into the parent. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.77 | — | Dialog cancellation did not map into the parent. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.79 | — | Mapped cancellation callback is missing. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.83 | — | Save options changed during mapping. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.92 | — | Mapping must preserve silent cancellation. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.96 | — | Mapping lost the window title. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.100 | — | Mapping lost the native size. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.104 | — | Mapping lost the native frame deadline. | Host. CLR command mapping and dialog ownership. |
| DesktopCommandMapping.105 | — | Mapping lost the close rejection. | Host. CLR command mapping and dialog ownership. |

## [DesktopCommandsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DesktopCommandsContract.fpas)

Desktop → Desktop and window host. Checks: 26. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Check:36 View:43 Steps:48 VerifyClose:55 Update:68 Notify:101 VerifyDefaultAndDispose:161 Update:162 VerifyFactoryFailure:218 Update:219 VerifyDisposalCallbacks:249 Update:265 Paint:273 View:287 Verify:326

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DesktopCommands.39 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Exception helper. |
| DesktopCommands.51 | — | Desktop command session closed unexpectedly. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.122 | discard Session.Post(Msg.Start); | The background run did not start. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.125 | discard Session.Post(Msg.Configure); | Resize did not reach the native owner. | Partial [Browse](../support/journeys.fpas). Resize without CLR session events. |
| DesktopCommands.131 | discard Session.Post(Msg.Chrome); | The backdrop request did not reach the native owner. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.132 | — | The title bar request did not reach the native owner. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.140 | — | Repeated close requests must share one pending decision. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.141 | — | A pending close cancelled background work. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.149 | discard Session.Post(Msg.Reject); | Rejecting a close must allow a new close decision. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.150 | — | Rejecting a close stopped the session. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.158 | discard Session.Post(Msg.Approve); | Approved close must join background cleanup. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.174 | — | Without a handler, native close must end the session. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.194 | — | Dispose must not prompt for confirmation. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.197 | — | Public start did not present. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.199 | — | Native size must use logical units. | Partial [Browse](../support/journeys.fpas). Resize without CLR session events. |
| DesktopCommands.200 | — | The new window must start in normal state. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.201 | — | The window must report its backdrop and title bar. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.206 | — | The session must report its native backend. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.210 | — | The session must supply a native window handle. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.214 | — | Continuous rendering must produce another frame without a wake request. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.215 | — | An empty desktop target must fail. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.234 | — | Close factory failed. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.246 | — | A throwing close callback must clean up and propagate. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.316 | discard Session.Post(Msg.Start); | The cleanup fixture did not start its worker. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.319 | — | Explicit disposal must reject snapshot reentry during a frozen paint. | Host. Desktop lifecycle, callbacks and disposal. |
| DesktopCommands.320 | — | Explicit disposal must join the worker and close the session. | Host. Desktop lifecycle, callbacks and disposal. |

## [DesktopExampleContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DesktopExampleContract.fpas)

Desktop → Desktop and window host. Checks: 30. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Control:27 HasStatus:38 VerifyFrame:49 Send:60 Start:69 Apply:75 SaveAndRestart:90 Save:91 InvalidFile:142 FailedWrite:164 ReadReply:198 PresentReply:205 CheckProgress:211 VerifyBackground:234 Verify:279

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DesktopExample.35 | — | raise new Sys.InvalidOperationException('Missing desktop example control: ' + Id); | Harness. Exception helper. |
| DesktopExample.51 | — | The frame ignored the appearance preference. | Product. Separate CLR settings and background work example. |
| DesktopExample.55 | — | The frame ignored the accent preference. | Product. Separate CLR settings and background work example. |
| DesktopExample.57 | — | The frame ignored the saved split ratio. | Product. Separate CLR settings and background work example. |
| DesktopExample.62 | — | Desktop example rejected a test message. | Product. Separate CLR settings and background work example. |
| DesktopExample.66 | — | The desktop example closed unexpectedly. | Product. Separate CLR settings and background work example. |
| DesktopExample.95 | — | The initial desktop frame was not presented. | Product. Separate CLR settings and background work example. |
| DesktopExample.101 | Send(Session, S.Msg.SetAppearance(Switchers.Selection.Dark)); Send(Session, S.Msg.SetAccent(Themes.Accent.Violet)); Send(Session, S.Msg.ResizeSplit(0.6F)); | Editing preferences must wait for an explicit save. | Product. Separate CLR settings and background work example. |
| DesktopExample.109 | Send(Session, S.Msg.SaveSettings); | Save must wait for the pending result. | Product. Separate CLR settings and background work example. |
| DesktopExample.113 | — | The pending save status is missing. | Product. Separate CLR settings and background work example. |
| DesktopExample.119 | Send(Session, S.Msg.SetAccent(Themes.Accent.Rose)); | The save result did not reach the desktop view. | Product. Separate CLR settings and background work example. |
| DesktopExample.121 | — | Saving lost track of newer edits. | Product. Separate CLR settings and background work example. |
| DesktopExample.133 | — | The first frame after restart was not presented. | Product. Separate CLR settings and background work example. |
| DesktopExample.136 | — | The first frame did not use the saved dark palette. | Product. Separate CLR settings and background work example. |
| DesktopExample.146 | — | Malformed JSON must fall back to the defaults. | Product. Separate CLR settings and background work example. |
| DesktopExample.152 | — | Invalid fields must fall back independently of valid settings. | Product. Separate CLR settings and background work example. |
| DesktopExample.158 | — | Missing fields must retain the defaults. | Product. Separate CLR settings and background work example. |
| DesktopExample.169 | — | An unreadable settings file prevented the first frame. | Product. Separate CLR settings and background work example. |
| DesktopExample.179 | Send(Session, S.Msg.SetAccent(Themes.Accent.Green)); Send(Session, S.Msg.SaveSettings); | Failure appeared before its application message. | Product. Separate CLR settings and background work example. |
| DesktopExample.184 | — | A settings I/O failure closed the desktop example. | Product. Separate CLR settings and background work example. |
| DesktopExample.186 | — | The view must show failed settings writes. | Product. Separate CLR settings and background work example. |
| DesktopExample.190 | — | Save must be available after a failed write. | Product. Separate CLR settings and background work example. |
| DesktopExample.192 | — | A failed replacement left a staging file. | Product. Separate CLR settings and background work example. |
| DesktopExample.208 | — | The background reply did not reach the desktop view. | Product. Separate CLR settings and background work example. |
| DesktopExample.216 | — | A.Check( Progress.Role = 'progress' and Sys.Single.Parse( Progress.Value, Culture.CultureInfo.InvariantCulture ) = Ratio, 'The progress bar must reflect ' + Steps.ToString() + ' completed steps.' ); | Product. Separate CLR settings and background work example. |
| DesktopExample.223 | — | A.Check(HasStatus(Frame, Status), 'Missing background status ' + Status); | Product. Separate CLR settings and background work example. |
| DesktopExample.224 | — | Start must be enabled only while idle. | Product. Separate CLR settings and background work example. |
| DesktopExample.228 | — | Cancel must be enabled only while running. | Product. Separate CLR settings and background work example. |
| DesktopExample.238 | — | The initial desktop example frame was not presented. | Product. Separate CLR settings and background work example. |
| DesktopExample.252 | Send(Session, S.Msg.StartWork(false)); Send(Session, S.Msg.CancelWork); | Cancelling must invalidate a held timer tick. | Product. Separate CLR settings and background work example. |

## [DesktopFocusContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DesktopFocusContract.fpas)

Desktop → Desktop and window host. Checks: 10. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Step:31 RequireFocus:39 CanvasBacklog:50 Update:51 View:71 Inject:83 Verify:134 Update:135 View:151 Inject:175

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DesktopFocus.35 | — | Focus test session closed. | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.47 | — | raise new Sys.InvalidOperationException('Lost focus target ' + Id + ' across a host result.'); | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.107 | Input := &#91;&#93;; Step(Session, Window); discard Session.Post(CanvasMessage.Focus); Step(Session, Window); Step(Session, Window); | RequireFocus(Session, 'canvas'); | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.113 | Input := &#91;'first ', 'second '&#93;; Step(Session, Window); Input := &#91;'discarded '&#93;; Step(Session, Window); | RequireFocus(Session, 'canvas'); | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.119 | Step(Session, Window); Input := &#91;'third'&#93;; Step(Session, Window); Step(Session, Window); | RequireFocus(Session, 'canvas'); | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.126 | — | Canvas text did not resume after the backlog in input order. | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.200 | Window.SetKey(1, true, 1); Window.SetKey(1, false, 1); ReverseTab := false; Window.SetReducedMotion(true); Step(Session, Window); discard Session.Post(Message.Focus); Step(Session, Window); Step(Session, Window); | RequireFocus(Session, 'base-target'); | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.205 | discard Session.Post(Message.Open); Step(Session, Window); Step(Session, Window); | RequireFocus(Session, 'modal-target'); | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.208 | ReverseTab := true; Step(Session, Window); | RequireFocus(Session, 'other'); | Host. CLR focus routing with docked windows and modal input. |
| DesktopFocus.214 | discard Session.Post(Message.Close); Step(Session, Window); Step(Session, Window); Step(Session, Window); | RequireFocus(Session, 'base-target'); | Host. CLR focus routing with docked windows and modal input. |

## [DesktopSchedulingContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DesktopSchedulingContract.fpas)

Desktop → Desktop and window host. Checks: 8. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — DockedModal:20 View:21 Verify:127 Update:128 View:135

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DesktopScheduling.93 | Window.SetReducedMotion(true); | The initial dock panel did not become visible. | Host. Dock invalidation, repaint and wake scheduling. |
| DesktopScheduling.98 | — | Dock visibility did not wake modal reconciliation. | Host. Dock invalidation, repaint and wake scheduling. |
| DesktopScheduling.111 | — | Docked modal input did not reconcile on the cached view. | Host. Dock invalidation, repaint and wake scheduling. |
| DesktopScheduling.157 | Window.SetReducedMotion(true); | Initial frame closed. | Host. Dock invalidation, repaint and wake scheduling. |
| DesktopScheduling.163 | discard Session.Post(1); | Scheduling frame closed. | Host. Dock invalidation, repaint and wake scheduling. |
| DesktopScheduling.169 | — | Scheduled frame closed. | Host. Dock invalidation, repaint and wake scheduling. |
| DesktopScheduling.173 | — | The native deadline was lost during view construction. | Host. Dock invalidation, repaint and wake scheduling. |
| DesktopScheduling.179 | — | A native repaint rebuilt the model view. | Host. Dock invalidation, repaint and wake scheduling. |

## [DeveloperToolsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DeveloperToolsContract.fpas)

Tools → Developer. Checks: 8. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — Parameters:20 Page:64 Inject:70 Verify:134

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DeveloperTools.34 | — | Editing the request lost its method or parameters. | Product. No equivalent two-way URL codec in the sample. |
| DeveloperTools.38 | — | URL decoding differs from CUI. | Product. No equivalent two-way URL codec in the sample. |
| DeveloperTools.49 | — | Editing pairs must update the URL with CUI encoding. | Product. No equivalent two-way URL codec in the sample. |
| DeveloperTools.58 | — | An oversized URL edit must preserve the current draft and parameter rows. | Product. No equivalent two-way URL codec in the sample. |
| DeveloperTools.98 | Window.SetReducedMotion(true); | Developer gallery closed. | Linux [Expression](../support/display.fpas). Require a target and frames. |
| DeveloperTools.102 | — | A.Check(A.Control(Session, Id).Bounds.Width > 0.0F, 'Developer widget is empty: ' + Id); | Linux [Expression](../support/display.fpas). Require a target and frames. |
| DeveloperTools.106 | — | The original regex sample must contain three matches. | Partial [Expression](../support/display.fpas). Regex edit and undo. |
| DeveloperTools.123 | — | Developer gallery closed after scrolling. | Linux [Network](../support/display.fpas). Require network frames. |

## [DialogContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DialogContract.fpas)

Overlay → ShowOverlay or CloseOverlay. Checks: 28. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:22 Find:29 RequireControl:40 Validate:50 Reject:51 VerifyProfile:80 Inject:81 Exercise:101 Step:102 Control:106 Click:110 Select:118 Notifications:125 VerifyPersistent:260 Update:261 Build:265 Inject:282 Step:294 VerifyGeometry:355 Inject:356 Step:364 Drag:368 Verify:431

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Dialog.25 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Exception and rejection helpers. |
| Dialog.44 | — | raise new Sys.InvalidOperationException('Missing dialog control ' + Id); | Harness. Exception and rejection helpers. |
| Dialog.56 | — | Check(Error.Message.Contains(Reason), Error.Message); | Harness. Exception and rejection helpers. |
| Dialog.60 | — | Dialog preflight accepted an invalid view. | Harness. Exception and rejection helpers. |
| Dialog.67 | — | Reject(Footer, V.Target.Terminal, 'Graphical profile'); | Host. CLR modal composition preflight. |
| Dialog.68 | — | Reject( D.Dialog of bool('dialog', Base, Footer, false, new D.Options('Dialog'), false), V.Target.Portable, 'Graphical profile' ); | Host. CLR modal composition preflight. |
| Dialog.72 | — | Reject( D.Dialog of bool( 'dialog', B.Button of bool('done', 'Duplicate', false), Footer, false, new D.Options('Dialog'), false ), V.Target.Graphical, 'Duplicate ID' ); | Host. CLR modal composition preflight. |
| Dialog.104 | — | The Edit profile gallery closed. | Partial [Overlays](../support/interaction.fpas). Profile fields, no title or footer roles. |
| Dialog.147 | Step(); | The native dialog must be centered. | Partial [Overlays](../support/interaction.fpas). Profile fields, no title or footer roles. |
| Dialog.151 | — | The native footer must align its actions to the trailing edge with the original spacing. | Partial [ProfileSwitchSaveAndDismiss](../behavior/details.fpas) checks row alignment and order. The exact inset remains open. |
| Dialog.156 | — | The dialog must take focus and disable background actions. | Partial [Overlays](../support/interaction.fpas). Profile fields, no title or footer roles. |
| Dialog.175 | Step(); Input := 'Gallery editor'; Step(); Step(); | The dialog must edit the shared profile name. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Dialog.179 | Step(); | The first Escape must leave the text field. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Dialog.187 | Step(); Step(); Step(); | The next Escape must close the dialog and return focus to the trigger. | Linux [Overlays](../support/interaction.fpas). Escape, reopen with edits and cancel. |
| Dialog.196 | — | Reopening must show the retained gallery value. | Linux [Overlays](../support/interaction.fpas). Escape, reopen with edits and cancel. |
| Dialog.201 | — | Cancel must close without notifying. | Partial [Overlays](../support/interaction.fpas). Editor closes and keeps edits. No notification count or focus assertion. |
| Dialog.207 | — | The native close button must dismiss the dialog. | Linux [CloseDialogFromTitle](../behavior/targets.fpas) clicks the close glyph. |
| Dialog.215 | Click(); | The native scrim must dismiss the dialog. | Linux [ProfileSwitchSaveAndDismiss](../behavior/details.fpas) checks shared state and outside dismissal. |
| Dialog.219 | — | The native switch must update the shared model. | Linux [ProfileSwitchSaveAndDismiss](../behavior/details.fpas) checks shared state and outside dismissal. |
| Dialog.225 | Step(); | Save changes must close, restore focus and emit one success toast. | Partial [ProfileSwitchSaveAndDismiss](../behavior/details.fpas) checks closing and one confirmation. Focus restoration remains open. |
| Dialog.296 | — | The persistent dialog fixture closed. | Host. Separate persistent dialog fixture with draggable frame. |
| Dialog.325 | Window.SetReducedMotion(true); Step(Session); | The dialog must fit a narrow window and honor its focus and close options. | Host. Separate persistent dialog fixture with draggable frame. |
| Dialog.337 | Step(Session); Step(Session); Step(Session); Step(Session); | Escape and the scrim must leave a persistent dialog open. | Host. Separate persistent dialog fixture with draggable frame. |
| Dialog.349 | Step(Session); Step(Session); Step(Session); | A footer action must still close a persistent dialog through the model. | Host. Separate persistent dialog fixture with draggable frame. |
| Dialog.366 | — | The dialog geometry fixture closed. | Host. Separate persistent dialog fixture with draggable frame. |
| Dialog.406 | Step(Session); Step(Session); Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Drag(Session, Initial.X + Initial.Width / 2, Initial.Y + 35.0F, 35.0F, 25.0F); | Dragging the header must move the dialog. | Host. Separate persistent dialog fixture with draggable frame. |
| Dialog.416 | Drag(Session, Moved.X + Moved.Width, Moved.Y + Moved.Height, 56.0F, 45.0F); | Dragging the corner must resize the dialog. | Host. Separate persistent dialog fixture with draggable frame. |
| Dialog.420 | — | The footer must stay at the bottom of the resized dialog. | Host. Separate persistent dialog fixture with draggable frame. |

## [DisclosureContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DisclosureContract.fpas)

Disclosure → Disclosure. Checks: 40. [Native checks and limits](phase-4.md#interaction).

Routines by line — Validate:29 Reject:30 Lifecycle:87 View:88 Update:117 Inject:152 Verify:229 Inject:230 Step:244 Click:248

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Disclosure.35 | — | A.Check(Error.Message.Contains(Reason), Error.Message); | Harness. Rejection helper. |
| Disclosure.39 | — | Disclosure preflight accepted an invalid view. | Harness. Rejection helper. |
| Disclosure.44 | — | Reject( Accordions.Accordion of int('a', 'Title', false, Change, Body), V.Target.Terminal, 'Graphical profile' ); | Host. CLR disclosure node preflight. |
| Disclosure.55 | — | Reject(Texts.ExpandableText of int('t', 'Text'), V.Target.Terminal, 'Graphical profile'); | Host. CLR disclosure node preflight. |
| Disclosure.56 | — | Reject( Texts.ExpandableText of int('t', 'Text', new Texts.Options(Lines := 0)), V.Target.Graphical, 'positive Lines' ); | Host. CLR disclosure node preflight. |
| Disclosure.60 | — | Reject( Texts.ExpandableText of int('t', 'Text', new Texts.Options(Size := Sys.Single.NaN)), V.Target.Graphical, 'finite' ); | Host. CLR disclosure node preflight. |
| Disclosure.64 | — | Reject( Accordions.Accordion of int('a', '', false, Change, Body), V.Target.Graphical, 'nonempty title' ); | Host. CLR disclosure node preflight. |
| Disclosure.68 | — | Reject( Cards.ExpandableCard of int( 'c', 'Title', false, Change, Body, new Cards.Options(BadgeTone := cast 255 as S.Tone) ), V.Target.Graphical, 'badge tone' ); | Host. CLR disclosure node preflight. |
| Disclosure.74 | — | Reject( E.Column of int( Texts.ExpandableText of int('t', 'Text'), B.Button of int('t/toggle', 'Duplicate', 0) ), V.Target.Graphical, 'Duplicate' ); | Host. CLR disclosure node preflight. |
| Disclosure.81 | — | Reject( Accordions.Accordion of int('a', 'Closed', false, Change, B.Button of int('a', 'Duplicate', 0)), V.Target.Graphical, 'Duplicate' ); | Host. CLR disclosure node preflight. |
| Disclosure.180 | Window.SetKey(Key, true); Window.SetKey(Key, false); Window.SetReducedMotion(true); | The disclosure host closed. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.183 | A.Send(Session, State.Msg.Disclosure(SliceDisclosure.Msg.SetSecurity(true))); | The disclosure host closed. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.184 | — | The disclosure host closed. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.185 | — | A refused proposal changed the model. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.188 | A.Send(Session, State.Msg.Disclosure(SliceDisclosure.Msg.SetBilling(true))); | An accepted opening did not expose the body. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.190 | A.Send(Session, State.Msg.Overlays(SliceOverlays.Msg.SetProfileDialog(true))); | An active modal inside the card must retain native input and initial focus. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.196 | A.Send(Session, State.Msg.Overlays(SliceOverlays.Msg.SetProfileDialog(false))); A.Send(Session, State.Msg.Disclosure(SliceDisclosure.Msg.SetSecurity(false))); | The body did not receive focus before closing. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.198 | A.Send(Session, State.Msg.Shared(SliceShared.Msg.SetNewsletter(false))); | A disabled card must disable its header and body. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.207 | A.Send(Session, State.Msg.Shared(SliceShared.Msg.SetNewsletter(true))); A.Send(Session, State.Msg.Disclosure(SliceDisclosure.Msg.SetSecurity(false))); Window.SetReducedMotion(false); A.Send(Session, State.Msg.Disclosure(SliceDisclosure.Msg.SetBilling(false))); | A closing body remained interactive or visible to agents. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.211 | — | The disclosure host closed. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.212 | — | The closing body dispatched an activation. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.214 | A.Send(Session, State.Msg.Overlays(SliceOverlays.Msg.SetFilters(true))); | The text link did not accept application focus. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.219 | — | The disclosure host closed. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.220 | — | The disclosure host closed. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.221 | — | Native text activation must notify the model exactly once. | Host. Standalone controlled disclosure, disabled and modal scopes. |
| Disclosure.246 | — | The Disclosure page closed. | Linux [Billing](../support/media.fpas). Require presentation. |
| Disclosure.280 | Step(Session); Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Step(Session); | Native sections are missing. | Partial [Disclosure](../support/inspection.fpas) checks the hover, confirmation and Undo sections. Check other sections separately. |
| Disclosure.284 | — | Only the first accordion should start open. | Partial [Billing](../support/media.fpas). Initial open and closed states. |
| Disclosure.292 | Click(Session, 'accordion/0'); | Pointer input did not close the accordion. | Partial [Verify](../reference/disclosureinput.fpas). Toggle Billing and Security, no header focus ID. |
| Disclosure.301 | Step(Session); Step(Session); | Space did not reopen the focused accordion. | Partial [Verify](../reference/disclosureinput.fpas). Toggle Billing and Security, no header focus ID. |
| Disclosure.306 | Click(Session, 'accordion/1'); | Opening the second accordion must leave its neighbors unchanged. | Partial [Verify](../reference/disclosureinput.fpas). Toggle Billing and Security, no header focus ID. |
| Disclosure.316 | A.Send(Session, State.Msg.Show(State.Page.Disclosure)); Step(Session); Step(Session); | The native card section is missing. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |
| Disclosure.317 | — | The Billing body is missing. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |
| Disclosure.318 | — | The native expansion link is missing. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |
| Disclosure.321 | Click(Session, 'billing'); | The card did not close. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |
| Disclosure.325 | Step(Session); Step(Session); | Enter did not reopen the focused card. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |
| Disclosure.327 | Click(Session, 'about-cui/toggle'); | The native text did not expand. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |
| Disclosure.329 | Click(Session, 'security'); | The Security body is missing. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |
| Disclosure.339 | A.Send(Session, State.Msg.Shared(SliceShared.Msg.SetAppearance(Switchers.Selection.Dark))); Step(Session); Step(Session); Step(Session); | The native card overflowed its narrow parent. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |
| Disclosure.347 | Step(Session); Step(Session); | Resizing lost model expansion. | Partial [Verify](../reference/disclosureinput.fpas). Direct card and spoiler replay, no body geometry. |

## [DisclosureFeedbackContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DisclosureFeedbackContract.fpas)

Disclosure → Disclosure. Checks: 21. [Native checks and limits](phase-4.md#interaction).

Routines by line — Verify:28 Update:29 Inject:50 Step:65 HasControl:70 Aim:81 WaitCard:89 Click:100

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DisclosureFeedback.67 | — | The Disclosure page closed unexpectedly. | Linux [Billing](../support/media.fpas). Require disclosure frames. |
| DisclosureFeedback.84 | — | A.Check(Box.Width > 0.0F and Box.Height > 0.0F, 'Missing native control ' + Id); | Linux [Billing](../support/media.fpas). Require disclosure frames. |
| DisclosureFeedback.97 | Step(Session); | The hover card did not change visibility. | [Linux passed](../behavior/disclosure.fpas), Windows pending |
| DisclosureFeedback.133 | Step(Session); Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Step(Session); | The native announcement is missing. | Partial [Billing](../support/media.fpas). Initial banner state. |
| DisclosureFeedback.137 | — | The countdowns must start at the original offsets. | Product. No controllable countdown offset. |
| DisclosureFeedback.142 | — | The first incomplete checklist step must be open. | Partial [Billing](../support/media.fpas). Checklist completion flags only. |
| DisclosureFeedback.153 | Step(Session); | A link hover must wait for the native delay. | [Linux passed](../behavior/disclosure.fpas), Windows pending |
| DisclosureFeedback.155 | — | The native profile card must show the original avatar and details. | Linux [Exercise](../support/hover.fpas) checks the avatar width and reply detail on the profile card. |
| DisclosureFeedback.165 | Step(Session); Step(Session); | Moving onto the card must keep it open. | Partial [Check](../support/hover.fpas). Native hover visibility and dismissal. |
| DisclosureFeedback.179 | Step(Session); Step(Session); Step(Session); Step(Session); | Escape must keep the card closed until the pointer leaves. | Partial [Check](../support/hover.fpas). Native hover visibility and dismissal. |
| DisclosureFeedback.193 | Step(Session); A.Send(Session, State.Msg.Preview); Step(Session); Step(Session); | The link must accept keyboard focus. | Linux [Exercise](../support/hover.fpas) focuses the link and checks a single Enter message. |
| DisclosureFeedback.198 | Step(Session); Step(Session); | Enter must activate the link exactly once. | Linux [Exercise](../support/hover.fpas) focuses the link and checks a single Enter message. |
| DisclosureFeedback.200 | Click(Session, 'jonas-link'); | Clicking must activate the link exactly once. | Partial [Check](../support/hover.fpas). Native hover visibility and dismissal. |
| DisclosureFeedback.208 | A.Send(Session, State.Msg.Preview); Step(Session); Step(Session); | The checklist completion circle must receive keyboard focus. | Partial [Verify](../reference/disclosureinput.fpas). Direct checklist replay. |
| DisclosureFeedback.216 | Step(Session); Step(Session); | Space must toggle the focused step and expand the first incomplete step. | Partial [Verify](../reference/disclosureinput.fpas). Direct checklist replay. |
| DisclosureFeedback.225 | Click(Session, C.ActionId(Checklist, 0)); Click(Session, C.ActionId(Checklist, 1)); | Completing the current action must advance the checklist. | Partial [Verify](../reference/disclosureinput.fpas). Direct checklist replay. |
| DisclosureFeedback.239 | Click(Session, B.ActionId(Banner)); | The announcement action must show its toast. | Partial [Verify](../reference/disclosureinput.fpas). Banner dismissal, no expiry callback. |
| DisclosureFeedback.241 | Click(Session, B.DismissId(Banner)); | Dismissal must expose the reopen button. | Partial [Verify](../reference/disclosureinput.fpas). Banner dismissal, no expiry callback. |
| DisclosureFeedback.246 | Click(Session, 'show-release-banner'); | The announcement must reopen. | Partial [Verify](../reference/disclosureinput.fpas). Banner dismissal, no expiry callback. |
| DisclosureFeedback.262 | A.Send(Session, State.Msg.Show(State.Page.Overview)); A.Send(Session, State.Msg.Show(State.Page.Disclosure)); Step(Session); Step(Session); | While a countdown reply is held, the displayed seconds must stay fixed and the banner usable. | Product. No externally held countdown reply. |
| DisclosureFeedback.270 | Step(Session); | Releasing one countdown reply must advance the displayed countdown. | Product. No externally held countdown reply. |
