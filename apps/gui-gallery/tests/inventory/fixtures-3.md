# Fixture checks 3 — 282

See the [reading guide](README.md).

## [DisplayContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DisplayContract.fpas)

Typography → display view. Checks: 14. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — CheckPage:17 Inject:18 Apply:45 Step:55 Click:60 Verify:150

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Display.57 | — | Display gallery closed. | Linux [Palette](../support/display.fpas). Require usable display frame. |
| Display.63 | — | A.Check(Area.Width > 0.0F and Area.Height > 0.0F, 'No pointer target for ' + Id); | Linux [Palette](../support/display.fpas). Require usable display frame. |
| Display.103 | Step(Session); Step(Session); Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Step(Session); | The inline code sample is missing. | Partial [DisplayMatchesReviewedLinuxFrame](../pixels.fpas). Inline code and keycaps in the image only. |
| Display.104 | — | The keycap sample is missing. | Partial [DisplayMatchesReviewedLinuxFrame](../pixels.fpas). Inline code and keycaps in the image only. |
| Display.106 | Click(Session, 'accent-2'); | Clicking the blue canvas must select its swatch. | Partial [Palette](../support/display.fpas). Violet instead of blue. |
| Display.108 | — | The photo starts covered. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |
| Display.110 | Click(Session, 'photo'); | Clicking the photo must reveal it. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |
| Display.114 | Step(Session); Step(Session); | Enter must cover the focused photo. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |
| Display.118 | Click(Session, 'photo'); Click(Session, 'reveal-sample-key'); Click(Session, 'spoiler'); | Clicking the photo must reveal it. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |
| Display.119 | — | The Reveal button must uncover the sample key. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |
| Display.123 | — | Clicking the spoiler must reveal it. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |
| Display.131 | Step(Session); Click(Session, 'photo'); Click(Session, 'reveal-sample-key'); Click(Session, 'spoiler'); | Clicking a revealed photo must cover it again. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |
| Display.135 | — | The Hide button must cover the sample key again. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |
| Display.139 | — | Clicking a revealed spoiler must cover it again. | Partial [Verify](../reference/disclosureinput.fpas). Direct spoiler activation, no reveal caption. |

## [DrawingResourcesContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DrawingResourcesContract.fpas)

Drawing → Canvas. Checks: 21. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — Check:35 RejectUpdate:42 ValidateImageUpdate:73 ValidateMetrics:139 Verify:167 Update:168 ThemeFor:212 Paint:225 View:262 Inject:293 Steps:303

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| DrawingResources.38 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Drawing failure helpers. |
| DrawingResources.70 | — | raise new Sys.InvalidOperationException('Image update accepted ' + Name); | Harness. Drawing failure helpers. |
| DrawingResources.91 | — | The strided region or previous snapshot was overwritten. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.96 | — | Expected an updated RGBA source. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.130 | — | Successive updates must preserve both previous revisions. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.135 | — | Missing second revision. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.148 | — | Public motion cannot use the native preservation sentinel. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.160 | — | Public shadow blur cannot use the native preservation sentinel. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.187 | — | Native font acceptance did not match the supplied data. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.230 | — | The painter needs final layout geometry. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.234 | — | The enabled canvas was marked disabled. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.245 | — | Native Unicode measurement failed. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.306 | — | The drawing session closed. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.343 | — | Unexpected native renderer. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.348 | — | Shared canvas mapping lost paint or pointer callbacks. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.351 | — | Idle canvas pointer state caused a message loop. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.361 | — | A retained drawing capability remained active. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.366 | discard Session.Post(Msg.RequestCanvas); | Mapped canvas lost committed text after an MVU focus request. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.372 | discard Session.Post(Msg.Load); | A mapped font completion did not arrive. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.375 | discard Session.Post(Msg.Scale); | The shared theme did not reach native drawing. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |
| DrawingResources.386 | — | The terminal profile accepted a graphical canvas. | Host. Native resource lifetime, sampling, font metrics and canvas mapping. |

## [DropdownContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/DropdownContract.fpas)

Choices → Choose. Checks: 16. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:15 Control:22 Verify:37 Update:38 Inject:54 Key:62 FocusMenu:68

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Dropdown.18 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helper. |
| Dropdown.30 | — | raise new Sys.InvalidOperationException('Missing menu control: ' + Id); | Harness. Failure helper. |
| Dropdown.65 | — | Menu key frame closed. | Linux [Send](../support/steps.fpas). Frames required. |
| Dropdown.66 | — | Menu transition frame closed. | Linux [Send](../support/steps.fpas). Frames required. |
| Dropdown.72 | discard Session.Post(State.Msg.Preview); | Menu focus request failed. | Linux [Dropdown](../support/inspection.fpas) focuses the trigger, opens with Down without dispatch and checks the commands. |
| Dropdown.74 | — | Menu trigger did not receive focus. | Linux [Dropdown](../support/inspection.fpas) focuses the trigger, opens with Down without dispatch and checks the commands. |
| Dropdown.97 | Window.SetReducedMotion(true); | Dropdown gallery did not present. | Linux [Send](../support/steps.fpas). Frames required. |
| Dropdown.98 | — | The native Options example is missing. | Linux [Actions](../support/interaction.fpas). Both triggers share a row and More is square. |
| Dropdown.99 | — | The native icon-only example needs its accessible name. | Linux [IconMenuHasName](../behavior/surfaces.fpas) reads the anchored More actions tooltip. OS accessibility is separate. |
| Dropdown.103 | — | The compact menu trigger must stay square. | Linux [Actions](../support/interaction.fpas). Both triggers share a row and More is square. |
| Dropdown.109 | Key(Session, 10); | Down must open without running a command. | Linux [Dropdown](../support/inspection.fpas) focuses the trigger, opens with Down without dispatch and checks the commands. |
| Dropdown.113 | — | Native menu commands are missing. | Linux [Dropdown](../support/inspection.fpas) focuses the trigger, opens with Down without dispatch and checks the commands. |
| Dropdown.123 | Key(Session, 10); Key(Session, 10); Key(Session, 2); | Native selection must send the chosen message and close. | Linux [Actions](../support/interaction.fpas) reads the icon menu, selects once and checks dismissal and focus. |
| Dropdown.127 | — | Selection must retain trigger focus. | Linux [Actions](../support/interaction.fpas) reads the icon menu, selects once and checks dismissal and focus. |
| Dropdown.130 | Key(Session, 10); Key(Session, 3); | Escape must dismiss without a message. | Linux [Actions](../support/interaction.fpas). Escape sends no command. |
| Dropdown.136 | Key(Session, 10); | The icon-only example must open the original commands. | Linux [Actions](../support/interaction.fpas) reads the icon menu, selects once and checks dismissal and focus. |

## [EditingToolsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/EditingToolsContract.fpas)

Editing → Editing. Checks: 4. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — CapturePage:17 Inject:18 Observe:35 Draw:53 Verify:115

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| EditingTools.55 | — | Editing tools gallery closed. | Linux [Playback](../support/display.fpas). Require presentation. |
| EditingTools.98 | Window.SetReducedMotion(true); A.Send(Session, State.Msg.Preview); | The native timeline must step one 24-fps frame. | Partial [TrackCurveSharesKeysAndHonorsLocks](../editing.fpas). Timeline keys in the model. |
| EditingTools.103 | — | The edited key must reach the shared track model. | Partial [TrackCurveSharesKeysAndHonorsLocks](../editing.fpas). Timeline keys in the model. |
| EditingTools.107 | — | The current track has its curve below the timeline. | Partial [TrackCurveSharesKeysAndHonorsLocks](../editing.fpas). Timeline keys in the model. |

## [EditorCommandsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/EditorCommandsContract.fpas)

Fields → Edit. Checks: 10. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Check:31 Validate:38 Verify:71 Update:72 View:102 Bindings:110 Inject:118 Steps:126

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| EditorCommands.34 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helper. |
| EditorCommands.52 | — | Prepared views must reject marks that split a surrogate pair. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |
| EditorCommands.65 | — | Aggregate selection counts must be nonnegative. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |
| EditorCommands.129 | — | The editor session closed. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |
| EditorCommands.153 | Window.SetReducedMotion(true); discard Session.Post(Msg.Move); | MVU GoTo did not reach the native editor. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |
| EditorCommands.159 | discard Session.Post(Msg.SelectRange); | MVU range selection lost UTF-16 coordinates. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |
| EditorCommands.162 | discard Session.Post(Msg.Find); | MVU Find did not open the native search field. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |
| EditorCommands.165 | discard Session.Post(Msg.HideFind); | Closing Find must restore editor focus. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |
| EditorCommands.168 | Input := true; | A mapped global Save binding must fire once while editing. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |
| EditorCommands.171 | — | Repaints must reuse prepared shortcut bindings. | Host. CLR prepared text, UTF-16 ranges, mapped editor commands and cache. |

## [FeedbackContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/FeedbackContract.fpas)

Feedback → Feedback and Motion → Motion. Checks: 114. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — Validate:33 Reject:34 Notification:196 View:197 Change:239 Inject:259 Verify:338 Change:339 Inject:346 VerifyUpload:359 Activate:360

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Feedback.39 | — | A.Check(Error.Message.Contains(Reason), Error.Message); | Harness. Rejection helper. |
| Feedback.43 | — | Feedback preflight accepted an invalid view. | Harness. Rejection helper. |
| Feedback.48 | — | Reject(Alert, V.Target.Portable, 'terminal or graphical profile'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.50 | — | Reject( P.ProgressBar of int('p', 0.5F, new P.Options(Indeterminate := true)), V.Target.Portable, 'Graphical profile' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.57 | — | Reject(Spinner, V.Target.Portable, 'terminal or graphical profile'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.58 | — | Reject(Timeline.TimelineItem of int('t', 'Entry'), V.Target.Terminal, 'Graphical profile'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.59 | — | Reject(Timeline.TimelineItem of int('t', 'Entry'), V.Target.Portable, 'Graphical profile'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.60 | — | Reject(Timeline.TimelineItem of int('t', ''), V.Target.Graphical, 'nonempty title'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.61 | — | Reject(Timeline.TimelineItem of int('t', 'x' + Sys.Char.MinValue), V.Target.Graphical, 'zero'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.62 | — | Reject( Timeline.TimelineItem of int( 't', 'Entry', new Timeline.Options(Time := 'x' + Sys.Char.MinValue) ), V.Target.Graphical, 'zero' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.70 | — | Reject( Timeline.TimelineItem of int( 't', 'Entry', new Timeline.Options(Description := 'x' + Sys.Char.MinValue) ), V.Target.Graphical, 'zero' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.78 | — | Reject( Timeline.TimelineItem of int( 't', 'Entry', new Timeline.Options(Icon := 'x' + Sys.Char.MinValue) ), V.Target.Graphical, 'zero' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.86 | — | Reject( Timeline.TimelineItem of int('t', 'Entry', new Timeline.Options(Tone := cast 255 as S.Tone)), V.Target.Graphical, 'valid tone' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.90 | — | Reject( E.Column of int(Timeline.TimelineItem of int('same', 'Entry'), Spin.Spinner of int('same')), V.Target.Graphical, 'Duplicate' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.102 | — | Reject(Groups.AvatarGroup of int('group', &#91;&#93;), V.Target.Graphical, 'at least one name'); | Linux [Layout](../support/chrome.fpas). Invalid groups, rings, meters and progress values rejected. |
| Feedback.103 | — | Reject(Rings.ProgressRing of int('r', 'Quota', 0.35F), V.Target.Terminal, 'Graphical profile'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.104 | — | Reject(Rings.ProgressRing of int('r', '', 0.0F), V.Target.Portable, 'Graphical profile'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.105 | — | Reject( (E.Element of int).ProgressRing('r', '', Sys.Single.NaN, 0.0F), V.Target.Graphical, 'finite' ); | Host. Nonfinite values are outside normal FPAS arithmetic. |
| Feedback.110 | — | Reject((E.Element of int).ProgressRing('r', '', 1.1F, 0.0F), V.Target.Graphical, 'zero and one'); | Linux [Layout](../support/chrome.fpas). Invalid groups, rings, meters and progress values rejected. |
| Feedback.111 | — | Reject((E.Element of int).ProgressRing('r', '', 0.5F, -1.0F), V.Target.Graphical, 'nonnegative'); | Linux [Layout](../support/chrome.fpas). Invalid groups, rings, meters and progress values rejected. |
| Feedback.112 | — | Reject( (E.Element of int).ProgressRing('r', '', 0.5F, Sys.Single.PositiveInfinity), V.Target.Graphical, 'finite' ); | Host. Nonfinite values are outside normal FPAS arithmetic. |
| Feedback.117 | — | Reject(Rings.ProgressRing of int('r', 'x' + Sys.Char.MinValue, 0.5F), V.Target.Graphical, 'zero'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.118 | — | Reject( E.Column of int(Rings.ProgressRing of int('same', '', 0.5F), Spin.Spinner of int('same')), V.Target.Graphical, 'Duplicate' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.122 | — | Reject( Meters.Meter of int('m', 'Storage', 18.4F, 20.0F, 'GB'), V.Target.Terminal, 'Graphical profile' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.127 | — | Reject(Meters.Meter of int('m', 'Storage', 18.4F, 20.0F), V.Target.Portable, 'Graphical profile'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.128 | — | Reject( (E.Element of int).Meter('m', 'Storage', -1.0F, 20.0F, ''), V.Target.Graphical, 'nonnegative' ); | Linux [Layout](../support/chrome.fpas). Invalid groups, rings, meters and progress values rejected. |
| Feedback.133 | — | Reject( (E.Element of int).Meter('m', 'Storage', 1.0F, -1.0F, ''), V.Target.Graphical, 'nonnegative' ); | Linux [Layout](../support/chrome.fpas). Invalid groups, rings, meters and progress values rejected. |
| Feedback.138 | — | Reject( (E.Element of int).Meter('m', 'Storage', Sys.Single.NaN, 20.0F, ''), V.Target.Graphical, 'finite' ); | Host. Nonfinite values are outside normal FPAS arithmetic. |
| Feedback.143 | — | Reject( (E.Element of int).Meter('m', 'Storage', 1.0F, Sys.Single.PositiveInfinity, ''), V.Target.Graphical, 'finite' ); | Host. Nonfinite values are outside normal FPAS arithmetic. |
| Feedback.148 | — | Reject( Meters.Meter of int('m', 'Storage', 1.0F, 20.0F, 'x' + Sys.Char.MinValue), V.Target.Graphical, 'zero' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.153 | — | Reject( E.Column of int(Meters.Meter of int('m', 'Storage', 1.0F, 20.0F), Spin.Spinner of int('m')), V.Target.Graphical, 'Duplicate' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.157 | — | Reject( (E.Element of int).ProgressBar('p', Sys.Single.NaN, new P.Options()), V.Target.Graphical, 'finite' ); | Host. Nonfinite values are outside normal FPAS arithmetic. |
| Feedback.162 | — | Reject( (E.Element of int).ProgressBar('p', 1.1F, new P.Options()), V.Target.Graphical, 'zero and one' ); | Linux [Layout](../support/chrome.fpas). Invalid groups, rings, meters and progress values rejected. |
| Feedback.167 | — | Reject( P.ProgressBar of int('p', 0.5F, new P.Options(Height := -1.0F)), V.Target.Graphical, 'nonnegative' ); | Host. The native progress renderer forwards the height without preflight. |
| Feedback.172 | — | Reject( P.ProgressBar of int('p', 0.5F, new P.Options(Tone := cast 255 as S.Tone)), V.Target.Graphical, 'valid tone' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.177 | — | Reject( (E.Element of int).Spinner('s', Sys.Single.PositiveInfinity, null), V.Target.Graphical, 'finite' ); | Host. Nonfinite values are outside normal FPAS arithmetic. |
| Feedback.182 | — | Reject(Alerts.Alert of int('a', ''), V.Target.Graphical, 'nonempty title'); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.183 | — | Reject( Alerts.Alert of int('a', 'Title', new Alerts.Options(Description := 'x' + Sys.Char.MinValue)), V.Target.Graphical, 'zero' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.188 | — | Reject( E.Column of int( Alerts.Alert of int('a', 'Title', new Alerts.Options(Dismissible := true)), Spin.Spinner of int('a/dismiss') ), V.Target.Graphical, 'Duplicate' ); | Host. CLR target, metadata, ID or enum preflight. |
| Feedback.276 | Window.SetKey(Key, true); Window.SetKey(Key, false); Window.SetReducedMotion(true); | Feedback session closed. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) presents the mapped tree and focuses its dismissal button. |
| Feedback.278 | A.Send(Session, State.Msg.SetDrawer(false)); | Mapped alert did not accept focus. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) presents the mapped tree and focuses its dismissal button. |
| Feedback.279 | — | Mapped meter lost usage, capacity or unit. | Product. [MeterRequiresPositiveCapacityAndBoundedUsage](../behavior/indicators.fpas) verifies rejection of 24/20 and 0/0. The valid case displays 12 / 20 GB. |
| Feedback.283 | — | The meter lost its literal label. | Product. [MappedFeedbackAndFocus](../behavior/indicators.fpas) verifies that CUI ends the visible caption at the first double hash. |
| Feedback.287 | — | Zero capacity was rejected. | Product. [MeterRequiresPositiveCapacityAndBoundedUsage](../behavior/indicators.fpas) verifies rejection of 24/20 and 0/0. The valid case displays 12 / 20 GB. |
| Feedback.288 | — | Mapped ring lost its fraction. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the passive 104 point ring and its painted fraction. |
| Feedback.289 | — | Ring caption is not literal. | Product. [MappedFeedbackAndFocus](../behavior/indicators.fpas) verifies that CUI ends the visible caption at the first double hash. |
| Feedback.290 | — | Mapped ring lost its native diameter. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the passive 104 point ring and its painted fraction. |
| Feedback.294 | — | Progress rings must not accept input. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the passive 104 point ring and its painted fraction. |
| Feedback.295 | — | Mapped activity lost its role. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the timeline role, time, literal title and description and absence of input targets. |
| Feedback.299 | — | Mapped activity lost its time caption. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the timeline role, time, literal title and description and absence of input targets. |
| Feedback.303 | — | Activity title is not literal. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the timeline role, time, literal title and description and absence of input targets. |
| Feedback.307 | — | Activity description is missing. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the timeline role, time, literal title and description and absence of input targets. |
| Feedback.308 | — | Activity entries must not accept input. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the timeline role, time, literal title and description and absence of input targets. |
| Feedback.312 | — | Mapped progress lost its fraction. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) checks the painted progress fraction. |
| Feedback.317 | — | Feedback session closed. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) presents three frames after dismissal and checks that right-clicking the old target opens no popup. Message counts are separate. |
| Feedback.318 | — | Feedback session closed. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) presents three frames after dismissal and checks that right-clicking the old target opens no popup. Message counts are separate. |
| Feedback.319 | — | Feedback session closed. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) presents three frames after dismissal and checks that right-clicking the old target opens no popup. Message counts are separate. |
| Feedback.320 | — | Mapped dismissal must be lazy and delivered exactly once. | Failure [MappedAlertDismissesOnlyOnce](../diagnostics/alert.fpas) receives another dismissal while the hidden alert remains in the view. |
| Feedback.321 | — | Dismissed alert reappeared. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) presents three frames after dismissal and checks that right-clicking the old target opens no popup. Message counts are separate. |
| Feedback.323 | — | A hidden alert left an interactive context-menu target. | Linux [MappedFeedbackAndFocus](../behavior/indicators.fpas) presents three frames after dismissal and checks that right-clicking the old target opens no popup. Message counts are separate. |
| Feedback.328 | A.Send(Session, State.Msg.SetDrawer(true)); A.Send(Session, State.Msg.SetDrawer(false)); | Removing the alert did not release dismissal state. | Failure [ReinsertedAlertAppears](../diagnostics/alert.fpas) removes the alert for one frame. Reinserting it with the same ID leaves it hidden. |
| Feedback.366 | — | Feedback closed on upload press. | [Linux evidence](../support/media.fpas), Windows pending |
| Feedback.368 | — | Feedback closed on upload release. | [Linux evidence](../support/media.fpas), Windows pending |
| Feedback.369 | — | Feedback closed while dispatching the upload. | [Linux evidence](../support/media.fpas), Windows pending |
| Feedback.373 | — | The idle spinner must reserve its native size without showing a mark. | Partial [Upload](../support/media.fpas). Held and released upload state, no spinner caption. |
| Feedback.387 | — | A held completion must leave Upload busy and disabled. | Partial [Upload](../support/media.fpas). Held and released upload state, no spinner caption. |
| Feedback.393 | — | Feedback closed while presenting the upload result. | Partial [Upload](../support/media.fpas). Held and released upload state, no spinner caption. |
| Feedback.399 | — | Releasing the reply must show the next upload result and re-enable Upload. | [Linux evidence](../support/media.fpas), Windows pending |
| Feedback.423 | Window.SetReducedMotion(true); | Feedback gallery closed. | Linux [Upload](../support/media.fpas). Render and activate the empty action. |
| Feedback.424 | — | Feedback sections are missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.428 | — | The native dismiss action is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.429 | — | Progress lost its model value. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.430 | — | Activity progress is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.431 | — | Native Storage usage is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.435 | — | The meter must not accept input. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.436 | — | The native Goals example is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.437 | — | The native Loading example is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.438 | — | Loading avatar width changed. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.442 | — | Loading avatar height changed. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.446 | — | Loading body height changed. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.448 | — | Loading line lost its 90% width. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.452 | — | Loading line lost its 60% width. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.456 | — | Loading captions lost their percentage widths. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.465 | — | The native Activity example is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.466 | — | The deployment entry is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.470 | — | The review entry lost its time caption. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.471 | — | The final activity entry is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.472 | — | Activity entries must not accept input. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.473 | — | Onboarding progress is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.474 | — | Quota progress is missing. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.475 | — | The native ring diameter changed. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.476 | — | The ring is outside the gallery capture. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.480 | — | Spinner lost its native size. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.486 | — | Progress and Loading must share a wide grid row. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.495 | — | CUI must distribute the free space around both Goals rings. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.499 | — | Feedback must show the original badges and the group with its overflow count. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.510 | A.Send(Session, State.Msg.Shared(Shared.Msg.SetAppearance(Switchers.Selection.Dark))); | Feedback gallery closed after resize. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Independent widths instead of live resize. |
| Feedback.511 | — | Feedback gallery closed while settling resize. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Independent widths instead of live resize. |
| Feedback.514 | — | Feedback must stack its cards when the minimum column width cannot fit. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Image only, no per-widget metadata. |
| Feedback.521 | — | Feedback gallery closed after widening. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Independent widths instead of live resize. |
| Feedback.522 | — | Feedback gallery closed while settling. | Partial [FeedbackMatchesCuiPixelForPixel](../pixels.fpas). Independent widths instead of live resize. |
| Feedback.527 | — | Feedback closed while scrolling to the empty state. | Linux [Upload](../support/media.fpas). Render and activate the empty action. |
| Feedback.528 | — | Feedback closed while presenting the empty state. | Linux [Upload](../support/media.fpas). Render and activate the empty action. |
| Feedback.530 | — | The empty-state action is outside the viewport. | Linux [Upload](../support/media.fpas). Require visible action and one message. |
| Feedback.537 | — | Feedback closed on pointer press. | Linux [Upload](../support/media.fpas). Render and activate the empty action. |
| Feedback.539 | — | Feedback closed on pointer release. | Linux [Upload](../support/media.fpas). Render and activate the empty action. |
| Feedback.540 | — | Feedback closed while dispatching the action. | Linux [Upload](../support/media.fpas). Render and activate the empty action. |
| Feedback.541 | — | Feedback closed while presenting the toast. | Partial [Upload](../support/media.fpas). Dispatch creation, no toast presentation callback. |
| Feedback.549 | — | The original empty state action must show the success toast. | Partial [Upload](../support/media.fpas). Dispatch without toast inspection. |
| Feedback.556 | A.Send(Session, State.Msg.Show(State.Page.Feedback)); | Feedback closed on alert dismiss press. | Linux [DismissStorageOnce](../behavior/indicators.fpas) clicks the storage warning and removes it through the page update. |
| Feedback.558 | — | Feedback closed on alert dismiss release. | Linux [DismissStorageOnce](../behavior/indicators.fpas) clicks the storage warning and removes it through the page update. |
| Feedback.559 | — | Feedback closed while applying alert dismissal. | Linux [DismissStorageOnce](../behavior/indicators.fpas) clicks the storage warning and removes it through the page update. |
| Feedback.560 | — | The storage alert must dismiss. | Partial [FeedbackTracksOneUploadAcrossPages](../pageupdates.fpas). Model dismissal persists, no alert hit target. |
| Feedback.563 | A.Send(Session, State.Msg.Show(State.Page.Overview)); A.Send(Session, State.Msg.Show(State.Page.Feedback)); | The storage alert must stay dismissed after page navigation. | Partial [FeedbackTracksOneUploadAcrossPages](../pageupdates.fpas). Model dismissal persists, no alert hit target. |

## [GalleryGridRenameContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/GalleryGridRenameContract.fpas)

Grid → GridChanged and Data → DataChanged. Checks: 5. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Verify:14

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| GalleryGridRename.30 | — | Name sort, cursor or anchor did not follow the edited row. | Partial [Rows](../support/editing.fpas). Rename and sort, no CLR queued edits. |
| GalleryGridRename.42 | — | Queued selection must use the order that produced it. | Partial [Rows](../support/editing.fpas). Rename and sort, no CLR queued edits. |
| GalleryGridRename.61 | — | Sorting must preserve the selected person and range origin. | Partial [Rows](../support/editing.fpas). Rename and sort, no CLR queued edits. |
| GalleryGridRename.78 | — | Equal sort keys must preserve display order. | Linux [TeamSortPreservesNameOrderWithinTeams](../pageupdates.fpas). Stable ties. |
| GalleryGridRename.85 | — | Renaming must preserve an unrelated sort order. | [Linux evidence](../support/editing.fpas), Windows pending |

## [GalleryHostAssertions.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/GalleryHostAssertions.fpas)

Page → SelectPage, Drawer → OpenDrawer, Theme → SelectTheme. Checks: 4. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:16 Control:31 HasText:53 Send:69

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| GalleryHostAssertions.19 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Assertion helpers. |
| GalleryHostAssertions.43 | — | raise new Sys.InvalidOperationException('Missing control: ' + Id + '/' + Key); | Harness. Assertion helpers. |
| GalleryHostAssertions.74 | — | Message was not admitted. | Harness. Assertion helpers. |
| GalleryHostAssertions.77 | — | Unexpected session close. | Harness. Assertion helpers. |

## [GalleryModelContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/GalleryModelContract.fpas)

Page → SelectPage, Drawer → OpenDrawer, Theme → SelectTheme. Checks: 10. [Native checks and limits](phase-4.md#interaction).

Routines by line — Regeneration:27 CollaboratorClock:44 VerifyDisplay:59 Verify:80

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| GalleryModel.33 | — | The initial response must finish. | Partial [Conversation](../support/media.fpas). Explicit ticks on a regenerated response. |
| GalleryModel.38 | — | Regeneration must start a fresh response duration. | Partial [Conversation](../support/media.fpas). Explicit ticks on a regenerated response. |
| GalleryModel.50 | — | Collaborator animation time must accumulate the clock deltas. | Product. No controllable collaborator timer. |
| GalleryModel.75 | — | The instrument readout did not present. | Partial [InstrumentsKeepSortedQuarterHoursAcrossPages](../navigationmodel.fpas). Cup state. |
| GalleryModel.76 | — | Removing all cups must display zero cups. | Partial [InstrumentsKeepSortedQuarterHoursAcrossPages](../navigationmodel.fpas). Cup state. |
| GalleryModel.84 | — | An empty folder must be unavailable. | Product. Static file demo without a filesystem resolver. |
| GalleryModel.85 | — | A.Check( Folders.ReadFolder('invalid' + Sys.Char.ConvertFromUtf32(0) + 'path', false) = null, 'An invalid folder must be unavailable.' ); | Product. Static file demo without a filesystem resolver. |
| GalleryModel.93 | — | An empty path must retain the current folder. | Product. Static file demo without a filesystem resolver. |
| GalleryModel.97 | — | An invalid path must retain the current folder. | Product. Static file demo without a filesystem resolver. |
| GalleryModel.101 | — | A valid path must remain selectable. | Product. Static file demo without a filesystem resolver. |

## [GalleryTableContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/GalleryTableContract.fpas)

Grid → GridChanged and Data → DataChanged. Checks: 19. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Verify:18 Inject:19 Click:27 CheckSelection:39 CheckReordering:52

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| GalleryTable.30 | — | A.Check(Target.Width > 0.0F and Target.Height > 0.0F, 'Table control is not visible: ' + Id); | Linux [Rows](../support/editing.fpas). Require usable table and successful edit frames. |
| GalleryTable.34 | — | Table gallery closed during press. | Linux [Rows](../support/editing.fpas). Require usable table and successful edit frames. |
| GalleryTable.36 | — | Table gallery closed during release. | Linux [Rows](../support/editing.fpas). Require usable table and successful edit frames. |
| GalleryTable.37 | — | Table gallery closed before presenting the update. | Linux [Rows](../support/editing.fpas). Require usable table and successful edit frames. |
| GalleryTable.45 | — | A.Check(Row.Id = Selected, 'Expected selected row ' + Selected + ', got ' + Row.Id + '.'); | Partial [Rows](../support/editing.fpas). Native row editing and selected index. |
| GalleryTable.50 | — | The selected person must remain the only selected row. | Partial [Rows](../support/editing.fpas). Native row editing and selected index. |
| GalleryTable.57 | — | The native task rows must start in order. | Product. No corresponding task drop and save workflow. |
| GalleryTable.62 | — | The task list closed on press. | Product. No corresponding task drop and save workflow. |
| GalleryTable.64 | — | The task list closed during drag. | Product. No corresponding task drop and save workflow. |
| GalleryTable.65 | — | Dragging must move the native row while retaining its model position. | Product. No corresponding task drop and save workflow. |
| GalleryTable.71 | — | The task list closed on release. | Product. No corresponding task drop and save workflow. |
| GalleryTable.74 | — | The task list closed before applying the new order. | Product. No corresponding task drop and save workflow. |
| GalleryTable.76 | — | The drop must advance each following row by one position. | Product. No corresponding task drop and save workflow. |
| GalleryTable.82 | — | The drop must save the first row last. | Product. No corresponding task drop and save workflow. |
| GalleryTable.90 | — | The drop must show a single Order saved toast. | Product. No corresponding task drop and save workflow. |
| GalleryTable.102 | Window.SetReducedMotion(true); | The Data display gallery did not present. | Linux [Rows](../support/editing.fpas). Require presentation. |
| GalleryTable.108 | — | The gallery must start in ascending name order. | Product. The default sort is descending on column three. |
| GalleryTable.116 | Click(Session, Aiko); Click(Session, Header); | The name header must reverse the rendered row order. | Partial [Rows](../support/editing.fpas). Check direction and restored row order, no rendered row identity. |
| GalleryTable.123 | Click(Session, Header); | The next header click must restore ascending order. | Partial [Rows](../support/editing.fpas). Check direction and restored row order, no rendered row identity. |

## [LayoutContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/LayoutContract.fpas)

Layout page → ViewportChanged. Checks: 65. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Validate:32 Reject:33 VerifyColumn:196 View:197 Inject:222 VerifyRow:259 Item:260 View:267 VerifyGrid:345 View:346 Inject:371 VerifySpacing:422 Item:423 View:430 Inject:475 Verify:523 Inject:524 Step:532

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Layout.38 | — | A.Check(Error.Message.Contains(Reason), Error.Message); | Harness. Rejection helper. |
| Layout.42 | — | Invalid layout was accepted. | Harness. Rejection helper. |
| Layout.50 | — | Validation changed the nested view. | Harness. Rejection helper. |
| Layout.53 | — | Reject(E.Spacer of int(), Profile, 'Graphical'); | Host. CLR layout node, target and metadata validation. |
| Layout.54 | — | Reject(E.Gap of int(L.Measure.Logical(8)), Profile, 'Graphical'); | Host. CLR layout node, target and metadata validation. |
| Layout.55 | — | Reject(Stacks.Stack of int(new L.Flow(), E.Text of int('test')), Profile, 'Graphical'); | Host. CLR layout node, target and metadata validation. |
| Layout.56 | — | Reject( E.Row of int(new L.Flow(ReadingDirection := L.Direction.Auto)), Profile, 'Graphical' ); | Host. CLR layout node, target and metadata validation. |
| Layout.61 | — | Reject(E.Column of int(new L.Flow(PaddingTop := L.Spacing.None)), Profile, 'Graphical'); | Host. CLR layout node, target and metadata validation. |
| Layout.62 | — | Reject( E.Size of int(E.Text of int('test'), new L.Flex(Width := new L.AxisSize())), Profile, 'Graphical' ); | Host. CLR layout node, target and metadata validation. |
| Layout.67 | — | Reject( E.ScrollView of int('x', E.Text of int('test'), new L.ScrollOptions(Horizontal := true)), Profile, 'Graphical' ); | Host. CLR layout node, target and metadata validation. |
| Layout.72 | — | Reject(E.ClickOnPressScope of int(E.Text of int('test')), Profile, 'Graphical'); | Host. CLR layout node, target and metadata validation. |
| Layout.73 | — | Reject( Tables.Table of int( 'table', &#91;new Tables.Column('Name')&#93;, &#91;&#93;, null, null, null, new Tables.Options(Plain := true) ), Profile, 'Graphical' ); | Host. CLR layout node, target and metadata validation. |
| Layout.88 | — | Reject( FlameGraphs.FlameGraph of int( 'flame', &#91;&#93;, new FlameGraphs.View(), function(Event: FlameGraphs.Event): int => 0, new FlameGraphs.Options(Colors := &#91;Charts.Color.Automatic&#93;) ), V.Target.Graphical, 'span palette' ); | Host. CLR layout node, target and metadata validation. |
| Layout.98 | — | Reject( Tables.Table of int( 'groups', &#91;new Tables.Column('Name')&#93;, &#91; new Tables.Row of int( 'fruit', &#91;(Tables.Cell of int).Text('Fruit')&#93;, Selected := true, Group := true ) &#93; ), Profile, 'group header row cannot be selected' ); | Host. CLR layout node, target and metadata validation. |
| Layout.114 | — | Reject( Tables.Table of int( 'groups', &#91;new Tables.Column('Name')&#93;, &#91; new Tables.Row of int( 'apple', &#91;(Tables.Cell of int).Text('Apple')&#93;, OnFold := function(Open: bool): int => 1 ) &#93; ), Profile, 'fold callback' ); | Host. CLR layout node, target and metadata validation. |
| Layout.131 | — | Reject(E.Gap of int(L.Measure.Logical(-1)), V.Target.Graphical, 'nonnegative'); | Host. CLR layout node, target and metadata validation. |
| Layout.132 | — | Reject(E.Gap of int(L.Measure.Cells(1)), V.Target.Graphical, 'terminal'); | Host. CLR layout node, target and metadata validation. |
| Layout.133 | — | Reject(E.Gap of int(L.Measure.Points(float.PositiveInfinity)), V.Target.Graphical, 'finite'); | Host. CLR layout node, target and metadata validation. |
| Layout.134 | — | Reject(Grids.Grid of int(new Grids.Options(Columns := -1)), V.Target.Graphical, 'nonnegative'); | Host. CLR layout node, target and metadata validation. |
| Layout.135 | — | Reject( Grids.Grid of int(new Grids.Options(Flow := new L.Flow(Justify := L.Justification.Center))), V.Target.Graphical, 'cell positions' ); | Host. CLR layout node, target and metadata validation. |
| Layout.139 | — | Reject(E.Column of int(new L.Flow(Opacity := float.NaN)), V.Target.Graphical, 'opacity'); | Host. CLR layout node, target and metadata validation. |
| Layout.140 | — | Reject( E.Column of int(new L.Flow(Id := 'duplicate'), E.Column of int(new L.Flow(Id := 'duplicate'))), V.Target.Graphical, 'Duplicate ID' ); | Host. CLR layout node, target and metadata validation. |
| Layout.144 | — | Reject( E.Column of int(new L.Flow(ReadingDirection := cast 255 as L.Direction)), V.Target.Graphical, 'direction' ); | Host. CLR layout node, target and metadata validation. |
| Layout.149 | — | Reject( E.Column of int(new L.Flow(PaddingEnd := L.Spacing.Fixed(L.Measure.Logical(-1)))), V.Target.Graphical, 'nonnegative' ); | Host. CLR layout node, target and metadata validation. |
| Layout.154 | — | Reject(Stacks.Stack of int(new L.Flow(Wrap := true)), V.Target.Graphical, 'without wrapping'); | Host. CLR layout node, target and metadata validation. |
| Layout.155 | — | Reject( E.Size of int( E.Text of int('test'), new L.Flex(Basis := L.Extent.Fill, Width := new L.AxisSize()) ), V.Target.Graphical, 'cannot mix' ); | Host. CLR layout node, target and metadata validation. |
| Layout.163 | — | Reject( E.Size of int(E.Text of int('test'), new L.Flex(Grow := 1, Height := new L.AxisSize())), V.Target.Graphical, 'cannot mix' ); | Host. CLR layout node, target and metadata validation. |
| Layout.168 | — | Reject( E.Size of int( E.Text of int('test'), new L.Flex( Width := new L.AxisSize(Minimum := L.Measure.Logical(20), Maximum := L.Measure.Logical(10)) ) ), V.Target.Graphical, 'minimum exceeds' ); | Host. CLR layout node, target and metadata validation. |
| Layout.178 | — | Reject( E.Size of int( E.Text of int('test'), new L.Flex(Height := new L.AxisSize(Basis := L.Extent.Percent(101.0F))) ), V.Target.Graphical, 'percentage' ); | Host. CLR layout node, target and metadata validation. |
| Layout.186 | — | Reject( E.Size of int( E.Text of int('test'), new L.Flex(Width := new L.AxisSize(Basis := L.Extent.Fixed(L.Measure.Cells(4)))) ), V.Target.Graphical, 'terminal' ); | Host. CLR layout node, target and metadata validation. |
| Layout.236 | Window.SetReducedMotion(true); | Native column did not open. | Linux [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Check both coordinates before and after wheel input. |
| Layout.237 | — | Native column did not present its initial geometry. | Linux [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Check both coordinates before and after wheel input. |
| Layout.240 | — | Native column did not keep both explicit axes. | Partial [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Both axes move but only child bounds are observable. |
| Layout.244 | — | Column edge padding did not override axis and uniform padding. | Linux [WrappingPreservesEdgePaddingAndLineGap](../behavior/layout.fpas). Edge padding overrides horizontal padding. |
| Layout.249 | — | Native column stopped while scrolling. | Linux [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Check both coordinates before and after wheel input. |
| Layout.251 | — | Native column stopped after scrolling. | Linux [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Check both coordinates before and after wheel input. |
| Layout.253 | — | The native column did not scroll on both axes. | Linux [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Check both coordinates before and after wheel input. |
| Layout.290 | — | The responsive viewport lost fractional logical points. | Host. Fractional native viewport sizing. |
| Layout.308 | — | Native row stopped while resizing. | Partial [Browse](../support/journeys.fpas). Check subscribed resize and resulting layout. |
| Layout.309 | — | Native row did not present the new geometry. | Partial [Browse](../support/journeys.fpas). Check subscribed resize and resulting layout. |
| Layout.317 | — | View arguments and presented frame must follow the native viewport when it grows or shrinks. | Partial [Browse](../support/journeys.fpas). Check subscribed resize and resulting layout. |
| Layout.327 | — | Automatic direction did not lay out the Latin labels left to right inside the RTL parent. | Linux [AutomaticDirectionUsesTextOrInherits](../behavior/layout.fpas). Latin inside RTL. |
| Layout.332 | — | The third child did not wrap with the native line gap. | Linux [WrappingPreservesEdgePaddingAndLineGap](../behavior/layout.fpas). Check line gap and third child. |
| Layout.337 | — | The wide row did not reunite and justify all three children. | Partial [WrappingPreservesEdgePaddingAndLineGap](../behavior/layout.fpas). Wide row without justification measurement. |
| Layout.387 | Window.SetReducedMotion(true); | Grid stopped while resizing. | Partial [GridUsesTheAvailableWidthAndDirection](../behavior/layout.fpas). Two driver widths, no live resize. |
| Layout.388 | — | Grid did not present the new geometry. | Partial [GridUsesTheAvailableWidthAndDirection](../behavior/layout.fpas). Two driver widths, no live resize. |
| Layout.394 | — | Grid did not apply RTL direction and the leading inset. | Partial [GridUsesTheAvailableWidthAndDirection](../behavior/layout.fpas). RTL order and top inset. |
| Layout.400 | — | The automatic grid did not wrap after two cells at the narrow width. | Linux [GridUsesTheAvailableWidthAndDirection](../behavior/layout.fpas). Two and four columns. |
| Layout.405 | — | The automatic grid did not expand to four columns. | Linux [GridUsesTheAvailableWidthAndDirection](../behavior/layout.fpas). Two and four columns. |
| Layout.413 | — | Grid stopped during scrolling. | Partial [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Wheel and geometry in a column, no scrolling grid. |
| Layout.415 | — | Grid stopped after scrolling. | Partial [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Wheel and geometry in a column, no scrolling grid. |
| Layout.416 | — | Grid did not use native vertical scrolling. | Partial [ScrollBothAxesInsideAClippedColumn](../behavior/layout.fpas). Wheel and geometry in a column, no scrolling grid. |
| Layout.485 | Window.SetReducedMotion(true); | Spacer layout did not open. | Linux [FixedGapsAndFlexibleSpaceOnBothAxes](../behavior/layout.fpas). Gaps, one-point separator and spacer extents. |
| Layout.486 | — | Spacer layout did not reach a stable frame. | Partial [FixedGapsAndFlexibleSpaceOnBothAxes](../behavior/layout.fpas). Two clean frames without a redraw deadline check. |
| Layout.491 | — | The row did not preserve its fixed gaps, equal spacer widths and one-point divider. | Partial [FixedGapsAndFlexibleSpaceOnBothAxes](../behavior/layout.fpas). Row gaps and spacers, no vertical divider. |
| Layout.496 | — | The horizontal divider did not reserve one point. | Linux [FixedGapsAndFlexibleSpaceOnBothAxes](../behavior/layout.fpas). Gaps, one-point separator and spacer extents. |
| Layout.503 | — | The column did not preserve its fixed gaps and equal spacer heights. | Linux [FixedGapsAndFlexibleSpaceOnBothAxes](../behavior/layout.fpas). Gaps, one-point separator and spacer extents. |
| Layout.513 | A.Send(Session, State.Msg.Show(State.Page.Layout)); | A spacer in a vertically scrolling row painted outside its native zero-height extent. | Linux [ZeroHeightSpacerDoesNotPaint](../behavior/layout.fpas) compares draw geometry and includes a positive-height control. |
| Layout.534 | — | Layout gallery closed. | Linux [Layout](../support/chrome.fpas). Present Layout. |
| Layout.560 | Window.SetReducedMotion(true); Step(Session); | The native layered children do not overlap. | Partial [LayoutMatchesReviewedLinuxFrame](../pixels.fpas). Reviewed layered content. |
| Layout.564 | — | LTR row was mirrored. | [Linux evidence](../support/chrome.fpas), Windows pending |
| Layout.568 | — | RTL row did not mirror. | [Linux evidence](../support/chrome.fpas), Windows pending |
| Layout.584 | A.Send(Session, State.Msg.Shared(Shared.Msg.SetAppearance(Switchers.Selection.Dark))); Step(Session); Step(Session); Step(Session); Step(Session); | The layout page did not scroll. | Partial [ReselectAndReturnRequestTheTop](../behavior/retained.fpas). Scroll Buttons and check the request for offset zero, not host execution. |
| Layout.586 | A.Send(Session, State.Msg.Show(State.Page.Layout)); | Reselecting the active page kept its old scroll position. | Partial [ReselectAndReturnRequestTheTop](../behavior/retained.fpas). Scroll Buttons and check the request for offset zero, not host execution. |
| Layout.592 | A.Send(Session, State.Msg.Show(State.Page.Overview)); A.Send(Session, State.Msg.Show(State.Page.Layout)); | Returning to the page did not start at the top. | Partial [ReselectAndReturnRequestTheTop](../behavior/retained.fpas). Scroll Buttons and check the request for offset zero, not host execution. |
