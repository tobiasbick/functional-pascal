# Fixture checks 4 — 247

See the [reading guide](README.md).

## [MediaContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/MediaContract.fpas)

Social → Social. Checks: 18. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — Verify:24 Update:25 Inject:40 Step:60 Bounds:67 Move:93 Drag:100 Click:109

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Media.63 | — | The gallery closed. | Linux [Sale](../support/media.fpas). Require usable media frame. |
| Media.71 | — | A.Check(Box.Width > 0.0F and Box.Height > 0.0F, 'Missing native bounds for ' + Id); | Linux [Sale](../support/media.fpas). Require usable media frame. |
| Media.90 | Step(Session, 1); Step(Session, 3); | raise new Sys.InvalidOperationException('Could not scroll the media control into view: ' + Id); | Harness. Lookup helper. |
| Media.124 | Move(Session, Box.X + Box.Width * 0.5F, Box.Y + Box.Height * 0.5F); Drag(Session, 0.0F, 0.0F); | The requested renderer fell back. | Host. Renderer selection. |
| Media.135 | Window.SetReducedMotion(true); Step(Session, 9); Click(Session, 'social-comment-1/like'); | Unliking the first comment did not update its count. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.140 | Click(Session, 'social-comment-1/like'); | Liking the first comment did not restore its count. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.145 | Click(Session, 'social-sale'); | The sale did not increase the counter. | Linux [Sale](../support/media.fpas). Check sale state. |
| Media.146 | — | The original ARM64 slide is missing. | Partial [Sale](../support/media.fpas) renders the page. The offscreen carousel's ARM64 caption is not asserted. |
| Media.148 | Click(Session, 'social-tour/dot-2'); | The third dot did not select the third slide. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.154 | Move(Session, Tour.X + Tour.Width * 0.5F, Tour.Y + Tour.Height * 0.5F); Drag(Session, 0.0F, 0.0F); Step(Session); | Left did not select the previous slide. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.160 | Move(Session, Viewer.X + Viewer.Width * 0.5F, Viewer.Y + Viewer.Height * 0.5F); Step(Session); | The image viewer did not zoom with the wheel. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.163 | Drag(Session, 45.0F, 0.0F); | Dragging did not pan the zoomed image. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.166 | Step(Session); | Zero did not fit the image. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.179 | Move( Drag(Session, -30.0F, -30.0F); | The corner drag did not shrink the crop and keep it square. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.188 | Move(Session, Compare.X + Compare.Width * 0.45F, Compare.Y + Compare.Height * 0.5F); Drag(Session, Compare.Width * 0.24F, 0.0F); | The divider did not follow the drag. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.194 | Step(Session); | Right did not move the divider. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.201 | Move(Session, Top.X + Top.Width * 0.5F, Top.Y + Top.Height * 0.5F); Drag(Session, 0.0F, 0.0F); Step(Session, 8); | Right did not save the top card. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |
| Media.209 | Move(Session, Next.X + Next.Width * 0.5F, Next.Y + Next.Height * 0.5F); Drag(Session, -Next.Width * 0.55F, 0.0F); Step(Session, 8); | Dragging left did not skip the top card. | Partial [Verify](../reference/socialinput.fpas). Direct media gestures only. |

## [ModalCompositionContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ModalCompositionContract.fpas)

Overlay → ShowOverlay or CloseOverlay. Checks: 7. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:29 Find:36 Control:47 VerifyContainer:57 Assert:58 View:63 Inject:129 VerifyScopedDialogs:200 Component:201 View:213 Verify:243

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| ModalComposition.32 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Exception helpers. |
| ModalComposition.51 | — | raise new Sys.InvalidOperationException('Missing composed modal control ' + Id); | Harness. Exception helpers. |
| ModalComposition.60 | — | Check(Condition, 'Container kind ' + Kind.ToString() + ': ' + Reason); | Harness. Exception helpers. |
| ModalComposition.232 | — | The left dialog did not present. | Host. Independent CLR window scopes. |
| ModalComposition.233 | — | The left dialog lost its scoped focus target. | Host. Independent CLR window scopes. |
| ModalComposition.236 | discard Session.Post(false); | The right dialog did not present. | Host. Independent CLR window scopes. |
| ModalComposition.237 | — | The right dialog lost its scoped focus target. | Host. Independent CLR window scopes. |

## [ModalPreflightContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ModalPreflightContract.fpas)

Overlay → ShowOverlay or CloseOverlay. Checks: 6. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:22 Modal:29 ReasoningScope:59 CachedScopes:87 Build:88 Factory:117 Row:118 GridRow:128 View:139 Verify:188

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| ModalPreflight.25 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Exception helper. |
| ModalPreflight.72 | — | Reasoning must reject modal declarations even when closed. | Host. Cached modal validation and view realization. |
| ModalPreflight.109 | — | Cached modal scopes must be rechecked without rebuilding the cached subtree. | Host. Cached modal validation and view realization. |
| ModalPreflight.176 | — | The realized factory session closed. | Host. Cached modal validation and view realization. |
| ModalPreflight.181 | — | Only open realized modal scopes must fail preflight. | Host. Cached modal validation and view realization. |
| ModalPreflight.182 | — | Modal preflight must preserve native virtualization. | Host. Cached modal validation and view realization. |

## [MoneyDecimalContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/MoneyDecimalContract.fpas)

Smart → Smart and Fields → Edit. Checks: 10. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Check:31 Validation:38 Verify:78 Update:80 View:105 Inject:123 Steps:138 Replace:144

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| MoneyDecimal.34 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helper. |
| MoneyDecimal.53 | — | The prepared view accepted invalid decimal precision. | Product. Native money fields use float64. No decimal round trip. |
| MoneyDecimal.65 | — | The prepared view silently rounded a model amount. | Product. Native money fields use float64. No decimal round trip. |
| MoneyDecimal.141 | — | The decimal session closed. | Product. Native money fields use float64. No decimal round trip. |
| MoneyDecimal.165 | — | Unexpected renderer. | Product. Native money fields use float64. No decimal round trip. |
| MoneyDecimal.170 | discard Session.Post(Msg.Focus); | The FPAS money path lost decimal precision. | Product. Native money fields use float64. No decimal round trip. |
| MoneyDecimal.178 | — | Inspection lost the exact decimal value. | Product. Native money fields use float64. No decimal round trip. |
| MoneyDecimal.184 | — | Excess fractional precision changed the model. | Product. Native money fields use float64. No decimal round trip. |
| MoneyDecimal.188 | discard Session.Post(Msg.Reject); | A rejected proposal replaced the model. | Product. Native money fields use float64. No decimal round trip. |
| MoneyDecimal.192 | discard Session.Post(Msg.Accept); | The decimal field did not recover from a rejected proposal. | Product. Native money fields use float64. No decimal round trip. |

## [NativeBoxContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/NativeBoxContract.fpas)

Layout page → ViewportChanged. Checks: 12. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Verify:24 Child:25 AutoRow:30 ResponsiveCard:47 View:58 IsMirrored:121 VerifyReadingDirection:126 DirectionView:127

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| NativeBox.159 | — | The reading direction fixture did not open. | Linux [AutomaticDirectionUsesTextOrInherits](../behavior/layout.fpas). Hebrew, Latin and neutral text inside opposite or inherited directions. |
| NativeBox.160 | — | The window direction must mirror inherited layout. | Host. Window direction and explicit text-node overrides. |
| NativeBox.164 | — | Auto must skip explicitly directed text nodes. | Host. Window direction and explicit text-node overrides. |
| NativeBox.176 | — | The native box fixture did not open. | Linux [FixedGapsAndFlexibleSpaceOnBothAxes](../behavior/layout.fpas). Present nested containers. |
| NativeBox.180 | — | A horizontally stretched overlay must keep its height and bottom alignment. | Host. Standalone overlay and horizontal scrolling fixture. |
| NativeBox.188 | — | A scrolling row must preserve the native fit height of a child box. | Host. Standalone overlay and horizontal scrolling fixture. |
| NativeBox.196 | — | Nested width and height sizing must preserve both bounds. | Partial [FixedGapsAndFlexibleSpaceOnBothAxes](../behavior/layout.fpas). Nested fixed bounds on separate axes. |
| NativeBox.204 | — | The wrapping row must respect the native minimum and maximum card widths. | Partial [WrappingPreservesEdgePaddingAndLineGap](../behavior/layout.fpas). Intrinsic buttons in a wrapping row, no card limits. |
| NativeBox.211 | — | An intrinsic button must stay at its natural width and start edge in a stretched column. | Partial [WrappingPreservesEdgePaddingAndLineGap](../behavior/layout.fpas). Intrinsic buttons in a wrapping row, no card limits. |
| NativeBox.216 | — | Auto must mirror Hebrew text inside an LTR parent. | Linux [AutomaticDirectionUsesTextOrInherits](../behavior/layout.fpas). Hebrew, Latin and neutral text inside opposite or inherited directions. |
| NativeBox.217 | — | Auto must use LTR for Latin text inside an RTL parent. | Linux [AutomaticDirectionUsesTextOrInherits](../behavior/layout.fpas). Hebrew, Latin and neutral text inside opposite or inherited directions. |
| NativeBox.221 | — | Auto must inherit RTL when all scanned text is neutral. | Linux [AutomaticDirectionUsesTextOrInherits](../behavior/layout.fpas). Hebrew, Latin and neutral text inside opposite or inherited directions. |

## [NavigationContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/NavigationContract.fpas)

Navigation → Navigation and Page → SelectPage. Checks: 42. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:23 Reject:30 Validate:42 Verify:100 Update:101 Inject:113 Exercise:127 Step:128 Find:132 Control:142 HasText:151 Notification:161 Click:171 FocusControl:184 Dismiss:191 Key:201

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Navigation.26 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Rejection or lookup helper. |
| Navigation.39 | — | Check(Rejected, 'Expected navigation preflight failure: ' + Reason); | Harness. Rejection or lookup helper. |
| Navigation.55 | — | Reject( Tabs.Tabs of int('icons', &#91;new Tabs.Item('Account', IconOnly := true)&#93;, 0, Change), Profile, 'requires an icon' ); | Host. CLR target or duplicate ID preflight. |
| Navigation.59 | — | Reject(Tabs.Tabs of int('tabs', Choices, 1, Change), Profile, 'selected index'); | Host. CLR target or duplicate ID preflight. |
| Navigation.60 | — | Reject( E.Column of int( Tabs.Tabs of int('tabs', Choices, 0, Change), Tabs.Tabs of int('tabs/0', Choices, 0, Change) ), Profile, 'Duplicate' ); | Host. CLR target or duplicate ID preflight. |
| Navigation.78 | — | Reject(Stepper, V.Target.Portable, 'Graphical profile'); | Host. CLR target or duplicate ID preflight. |
| Navigation.79 | — | Reject(Stepper, V.Target.Terminal, 'Graphical profile'); | Host. CLR target or duplicate ID preflight. |
| Navigation.84 | — | Reject( Paginations.Pagination of int('invalid', 12, 12, function(Value: int): int => Value), V.Target.Graphical, 'valid page index' ); | Linux [Layout](../support/chrome.fpas). Invalid page and current step rejected. |
| Navigation.88 | — | Reject( Steppers.Stepper of int('invalid', &#91;'Only'&#93;, 2), V.Target.Graphical, 'between zero and the step count' ); | Linux [Layout](../support/chrome.fpas). Invalid page and current step rejected. |
| Navigation.130 | — | The Navigation gallery closed. | Linux [Navigate](../support/interaction.fpas). Require frames. |
| Navigation.146 | — | raise new Sys.InvalidOperationException('Missing control: ' + Id + '/' + Key); | Harness. Rejection or lookup helper. |
| Navigation.195 | — | raise new Sys.InvalidOperationException('Missing toast: ' + Title); | Harness. Rejection or lookup helper. |
| Navigation.199 | Click(Item.Id + '/dismiss'); | The close button must dismiss the toast. | Linux [TabsAndFinishNotice](../behavior/details.fpas) checks tab focus, Analytics content, spacing, Finish and toast lifetime across Back and close. |
| Navigation.211 | Step(); Step(); Step(); Click('navigation', 'navigation'); Step(); | The original navigation defaults must select Overview, Account and page one. | Linux [Navigate](../support/interaction.fpas). First tabs and page, second step. |
| Navigation.216 | — | The workflow starts at Workspace. | Linux [Navigate](../support/interaction.fpas). First tabs and page, second step. |
| Navigation.226 | — | Each section must use the native card inset. | Partial [NavigationPageMatchesCuiPixelForPixel](../pixels.fpas). Image at three widths, no exact inset measurement. |
| Navigation.232 | — | The pagination and stepper cards must use the native 18-point gap. | Partial [NavigationPageMatchesCuiPixelForPixel](../pixels.fpas). Image at three widths, no exact inset measurement. |
| Navigation.237 | — | Back and Next must share a row with an eight-point gap. | Linux [TabsAndFinishNotice](../behavior/details.fpas) checks tab focus, Analytics content, spacing, Finish and toast lifetime across Back and close. |
| Navigation.244 | — | Focusing a strip should reach its selected tab. | Linux [TabsAndFinishNotice](../behavior/details.fpas) checks tab focus, Analytics content, spacing, Finish and toast lifetime across Back and close. |
| Navigation.246 | Key(8); | Right should select Analytics and update its content. | Linux [TabsAndFinishNotice](../behavior/details.fpas) checks tab focus, Analytics content, spacing, Finish and toast lifetime across Back and close. |
| Navigation.251 | Click('pill-tabs', '2'); | The pill tabs must change independently. | Linux [NavigationControlsKeepIndependentValues](../pageupdates.fpas). Independent pill value. |
| Navigation.256 | — | The current location should be informational. | Linux [BreadcrumbFocusAndFeedback](../behavior/details.fpas) checks the ordered trail, inert current location and focused ancestor toast with Enter and Space. |
| Navigation.258 | Click('breadcrumbs', '3'); | The current breadcrumb must ignore clicks. | Linux [BreadcrumbFocusAndFeedback](../behavior/details.fpas) checks the ordered trail, inert current location and focused ancestor toast with Enter and Space. |
| Navigation.260 | — | An ancestor must accept a focus request. | Linux [BreadcrumbFocusAndFeedback](../behavior/details.fpas) checks the ordered trail, inert current location and focused ancestor toast with Enter and Space. |
| Navigation.262 | Key(2); | Enter must show the focused ancestor as a toast. | Linux [BreadcrumbFocusAndFeedback](../behavior/details.fpas) checks the ordered trail, inert current location and focused ancestor toast with Enter and Space. |
| Navigation.264 | — | The trail must show the original CUI path. | Linux [BreadcrumbFocusAndFeedback](../behavior/details.fpas) checks the ordered trail, inert current location and focused ancestor toast with Enter and Space. |
| Navigation.267 | Key(cast Keys.Key.Space as int); | Space must show the focused ancestor as a toast. | Linux [BreadcrumbFocusAndFeedback](../behavior/details.fpas) checks the ordered trail, inert current location and focused ancestor toast with Enter and Space. |
| Navigation.271 | Click('pages', '-2'); | Next must advance by one page. | Partial [NavigationControlsKeepIndependentValues](../pageupdates.fpas). Page value only, no pager hit targets. |
| Navigation.272 | — | Next must retain its native focus after advancing. | Partial [NavigationControlsKeepIndependentValues](../pageupdates.fpas). Page value only, no pager hit targets. |
| Navigation.274 | Key(2); | Enter must activate the focused Next button. | Partial [NavigationControlsKeepIndependentValues](../pageupdates.fpas). Page value only, no pager hit targets. |
| Navigation.276 | — | Focusing the pager should reach its current page. | Partial [NavigationControlsKeepIndependentValues](../pageupdates.fpas). Page value only, no pager hit targets. |
| Navigation.278 | Click('pages', '11'); | The last numbered button must select page twelve and disable Next. | Partial [NavigationControlsKeepIndependentValues](../pageupdates.fpas). Page value only, no pager hit targets. |
| Navigation.283 | Click('pages', '-1'); | Previous must go back one page. | Partial [NavigationControlsKeepIndependentValues](../pageupdates.fpas). Page value only, no pager hit targets. |
| Navigation.286 | Click('workflow-steps'); | The stepper displays progress without accepting clicks. | Partial [TabsAndFinishNotice](../behavior/details.fpas) checks progress via the model. The stepper itself has no registered hit target. |
| Navigation.291 | Click('step-back'); | Back must stop at the first step. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Navigation.297 | Click('step-next'); | Next must advance exactly one step. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Navigation.303 | — | The final step must relabel Next to Finish while keeping focus. | Linux [TabsAndFinishNotice](../behavior/details.fpas) checks tab focus, Analytics content, spacing, Finish and toast lifetime across Back and close. |
| Navigation.308 | Key(2); | Finish must show a toast on the final step. | Linux [TabsAndFinishNotice](../behavior/details.fpas) checks tab focus, Analytics content, spacing, Finish and toast lifetime across Back and close. |
| Navigation.313 | Click('step-back'); | Going back must change the step while the toast stays visible. | Linux [TabsAndFinishNotice](../behavior/details.fpas) checks tab focus, Analytics content, spacing, Finish and toast lifetime across Back and close. |
| Navigation.325 | discard Session.Post(State.Msg.Navigation(SliceNavigation.Msg.SetPageIndex(5))); Step(); | Compact pagination must keep the first, current and last numbered buttons. | Linux [CompactAndWidePagination](../behavior/layout.fpas) checks page numbers before and after resize and bounds of the compact stepper. |
| Navigation.334 | — | The native stepper must remain inside the compact window. | Linux [CompactAndWidePagination](../behavior/layout.fpas) checks page numbers before and after resize and bounds of the compact stepper. |
| Navigation.345 | Step(); | Widening pagination must restore nearby buttons and keep the current page. | Linux [CompactAndWidePagination](../behavior/layout.fpas) checks page numbers before and after resize and bounds of the compact stepper. |

## [PickerFieldsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/PickerFieldsContract.fpas)

Fields → Edit and Pickers → Picker. Checks: 27. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:20 Find:27 Control:38 Reject:48 Validate:60 Verify:103 Inject:104 Step:124 Click:128 TypeText:140 Key:146

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| PickerFields.23 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Rejection helper. |
| PickerFields.45 | — | raise new Sys.InvalidOperationException('Missing picker ' + Id); | Harness. Rejection helper. |
| PickerFields.53 | — | Check(Error.Message.Contains(Expected), Error.Message); | Harness. Rejection helper. |
| PickerFields.57 | — | Picker preflight accepted an invalid view. | Harness. Rejection helper. |
| PickerFields.65 | — | Reject(S.Select of string('select', Items, 1, Pick), V.Target.Graphical, 'valid index'); | Host. CLR picker option validation. |
| PickerFields.68 | — | Reject(S.Select of string('select', Items, 1, Pick), Profile, 'valid index'); | Host. CLR picker option validation. |
| PickerFields.74 | — | Reject(Sized, V.Target.Terminal, 'Graphical profile'); | Host. CLR picker option validation. |
| PickerFields.76 | — | Reject( N.NumberField of string('number', Sys.Double.NaN, 0.0, 99.0, Edit), V.Target.Graphical, 'finite value' ); | Host. CLR picker option validation. |
| PickerFields.83 | — | Reject(Number, V.Target.Portable, 'terminal or graphical profile'); | Host. CLR picker option validation. |
| PickerFields.92 | — | Reject( N.NumberField of string('number', 0.25, -1.0, 1.0, Edit, Precision), V.Target.Graphical, 'native display capacity' ); | Host. CLR picker option validation. |
| PickerFields.126 | — | The Pickers page closed. | Linux [Pickers](../support/editing.fpas). Require picker frames. |
| PickerFields.131 | — | Check(Box.Width > 0 and Box.Height > 0, 'The picker action must be visible: ' + Id); | Linux [Pickers](../support/editing.fpas). Require picker frames. |
| PickerFields.177 | Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Step(Session); | The original pickers must retain their positions and initial values. | Partial [Inputs](../support/editing.fpas). Initial field state only. |
| PickerFields.188 | Click(Session, 'input-country'); Click(Session, S.OptionId('input-country', 4)); | Picking a country by mouse must close the popup and restore trigger focus. | Failure [RestoreCountryFocusAfterPointerSelection](../diagnostics/country.fpas). Clicking Japan selects and closes but leaves the trigger unfocused. |
| PickerFields.194 | Key(Session, 6); | Space must open the plain select. | Linux [Pickers](../support/inspection.fpas) opens the select with Space, picks the previous country and restores swatch focus on Escape. |
| PickerFields.197 | Key(Session, 9); Key(Session, 2); | Up and Enter must select the previous country. | Linux [Pickers](../support/inspection.fpas) opens the select with Space, picks the previous country and restores swatch focus on Escape. |
| PickerFields.204 | Click(Session, 'input-language'); TypeText(Session, 'zzz'); | Filtering with no match must hide all choices and show No results. | Partial [Rust](../support/menus.fpas). Filter and choose a language. |
| PickerFields.210 | Key(Session, 3); | Escape must return focus to the searchable trigger. | Partial [RemoveOneLanguage](../support/selection.fpas). Selection state only. |
| PickerFields.216 | Key(Session, 2); TypeText(Session, 'ru'); | Filtered choices must retain their original indices. | Partial [Rust](../support/menus.fpas). Filter and choose a language. |
| PickerFields.224 | Key(Session, 10); Key(Session, 2); | Keyboard selection must choose the filtered language and close the popup. | Partial [Rust](../support/menus.fpas). Filter and choose a language. |
| PickerFields.231 | Click(Session, N.IncreaseId('input-seats')); | Increase must apply the step. | Linux [Inputs](../support/editing.fpas). Plus, minus, Shift+Up and clamped direct entry. |
| PickerFields.233 | Click(Session, N.DecreaseId('input-seats')); | Decrease must apply the step. | Linux [Inputs](../support/editing.fpas). Plus, minus, Shift+Up and clamped direct entry. |
| PickerFields.236 | Click(Session, 'input-seats'); Key(Session, 9, 1); | Shift+Up must apply ten steps. | Linux [Inputs](../support/editing.fpas). Plus, minus, Shift+Up and clamped direct entry. |
| PickerFields.240 | Key(Session, 15, Primary); TypeText(Session, '999'); Key(Session, 2); | Direct entry must clamp to the upper bound and disable Increase. | Linux [Inputs](../support/editing.fpas). Plus, minus, Shift+Up and clamped direct entry. |
| PickerFields.249 | Key(Session, 15, Primary); TypeText(Session, '42abc'); Key(Session, 2); | A partial parse must not replace the model value. | Linux [Inputs](../support/editing.fpas). Reject partial numeric text. |
| PickerFields.256 | Key(Session, 15, Primary); TypeText(Session, 'nan'); Key(Session, 2); | Nonfinite input must preserve the last finite model value. | Linux [SeatsRejectNonfiniteText](../behavior/retained.fpas). Reject nan and keep the last finite value. |
| PickerFields.263 | discard Session.Post(State.Msg.Inputs(SliceInputs.Msg.SetSeats(7.0))); Step(Session); TypeText(Session, '1'); | A model replacement must refresh a focused number draft. | Failure [FocusedNumberAcceptsExternalReplacement](../diagnostics/number.fpas). Typing after replacement appends to the stale draft. |

## [PlanningInteractionContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/PlanningInteractionContract.fpas)

Planning → Planning. Checks: 17. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Check:60 Verify:70 Update:72 View:123 Inject:167 Steps:185 Post:191 Key:196 Point:201

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| PlanningInteraction.63 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helper. |
| PlanningInteraction.98 | — | Calendar navigation lost its selection flag. | Host. Standalone calendar navigation fixture. |
| PlanningInteraction.188 | — | The interaction window closed. | Linux [Planning](../support/editing.fpas). Require presentation. |
| PlanningInteraction.205 | — | Check(Item.Bounds.Width > 0 and Item.Bounds.Height > 0, 'Empty bounds: ' + Id); | Linux [Planning](../support/editing.fpas) checks the Standup hit rectangle before dragging. |
| PlanningInteraction.214 | — | raise new Sys.InvalidOperationException('Missing control: ' + Id); | Harness. Failure helper. |
| PlanningInteraction.260 | Window.SetReducedMotion(true); Key(Session, Keys.Key.PageDown); | PageDown must select leap day. | Partial [Verify](../reference/planninginput.fpas). Direct calendar replay. |
| PlanningInteraction.266 | Key(Session, Keys.Key.Space); | Space picked the day under the pointer. | Partial [Verify](../reference/planninginput.fpas). Direct calendar replay. |
| PlanningInteraction.275 | Key(Session, Keys.Key.Enter); | Enter must activate the selected day under keyboard navigation. | Partial [Verify](../reference/planninginput.fpas). Direct calendar replay. |
| PlanningInteraction.283 | — | A real pointer click must select its own day. | Partial [Verify](../reference/planninginput.fpas). The day replay requires a selection, no exact day assertion. |
| PlanningInteraction.295 | — | Week drag proposed the wrong appointment. | Linux [Planning](../support/editing.fpas). Drag and verify both times. |
| PlanningInteraction.307 | — | Interrupted week drag resumed. | Partial [Verify](../reference/planninginput.fpas). Direct schedule replay. |
| PlanningInteraction.315 | Key(Session, Keys.Key.Right); | Gantt edit lost task identity or duration. | Partial [Verify](../reference/planninginput.fpas). Direct schedule replay. |
| PlanningInteraction.323 | Key(Session, Keys.Key.Right); | Read-only Gantt proposed an edit. | Partial [Verify](../reference/planninginput.fpas). Direct schedule replay. |
| PlanningInteraction.325 | Key(Session, Keys.Key.Enter); | Read-only Gantt lost activation. | Partial [Verify](../reference/planninginput.fpas). Direct schedule replay. |
| PlanningInteraction.335 | — | The disabled branch changed expansion. | Partial [Tree](../support/editing.fpas). Tree expansion only. |
| PlanningInteraction.342 | — | The chevron must toggle the branch at its new model index. | Partial [Tree](../support/editing.fpas). Tree expansion only. |
| PlanningInteraction.352 | — | The tree cell lost its expansion callback. | Partial [Tree](../support/editing.fpas). Tree expansion only. |

## [PopoverContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/PopoverContract.fpas)

Overlay → ShowOverlay or CloseOverlay. Checks: 24. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:21 Validate:28 Reject:29 Verify:74 Inject:75 Update:89 Exercise:112 Find:113 Control:123 Step:132 Key:136 Click:142 Select:150

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Popover.24 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Exception or lookup helper. |
| Popover.34 | — | Check(Error.Message.Contains(Reason), Error.Message); | Harness. Exception or lookup helper. |
| Popover.38 | — | Popover preflight accepted an invalid view. | Harness. Exception or lookup helper. |
| Popover.49 | — | Reject( P.Popover of int('panel', Trigger, &#91;Text&#93;, false, 0, new P.Options(Gap := float.NaN)), V.Target.Graphical, 'finite nonnegative dimensions' ); | Host. CLR profile and duplicate ID validation. |
| Popover.53 | — | Reject( P.Popover of int('panel', Trigger, &#91;Text&#93;, false, 0), V.Target.Terminal, 'Graphical profile' ); | Host. CLR profile and duplicate ID validation. |
| Popover.58 | — | Reject( Q.ConfirmPopover of int('panel', Trigger, false, new Q.Options('Continue?'), 1, 0), V.Target.Portable, 'Graphical profile' ); | Host. CLR profile and duplicate ID validation. |
| Popover.66 | — | Reject(P.Popover of int('panel', Text, &#91;Text&#93;, false, 0), V.Target.Graphical, 'button trigger'); | Host. CLR profile and duplicate ID validation. |
| Popover.127 | — | raise new Sys.InvalidOperationException('Missing popover control ' + Id); | Harness. Exception or lookup helper. |
| Popover.134 | — | The popover gallery closed. | Linux [Overlays](../support/interaction.fpas). Require frames. |
| Popover.162 | Click(); Step(); | The filter panel must fit below the trigger at its requested width. | Partial [Overlays](../support/interaction.fpas). Filter visibility and focus return. |
| Popover.167 | — | The Apply button must align with the right inset. | Partial [Overlays](../support/interaction.fpas). Filter visibility and focus return. |
| Popover.173 | — | The native popover gap must apply between direct controls. | Partial [Overlays](../support/interaction.fpas). Filter visibility and focus return. |
| Popover.180 | discard Session.Post(State.Msg.Preview); Step(); | The focus command must enter the open popover. | Partial [Overlays](../support/interaction.fpas). Filter visibility and focus return. |
| Popover.182 | Key(6); | The checkbox must receive its native activation. | Partial [Overlays](../support/interaction.fpas). Filter visibility and focus return. |
| Popover.187 | Key(3); | Escape must close and return focus. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Popover.193 | — | Reopening must retain the model filter value. | Partial [Overlays](../support/interaction.fpas). Reopen after Escape, no checkbox state inspection. |
| Popover.198 | — | Apply must close the panel through the application update. | Linux [Overlays](../support/interaction.fpas). Close via Apply, trigger and outside press. |
| Popover.201 | — | The trigger must also close the panel. | Linux [Overlays](../support/interaction.fpas). Close via Apply, trigger and outside press. |
| Popover.206 | Click(); | A press outside must close the nonmodal panel. | Linux [Overlays](../support/interaction.fpas). Close via Apply, trigger and outside press. |
| Popover.212 | discard Session.Post(State.Msg.Show(State.Page.Disclosure)); Step(); discard Session.Post(State.Msg.Preview); Step(); | The branch trigger must accept focus. | Linux [Disclosure](../support/inspection.fpas) focuses the branch trigger and checks Escape without deletion. |
| Popover.214 | Key(2); | Opening with Enter must focus the native action without answering the question. | Partial [Disclosure](../support/inspection.fpas) verifies Enter opens the right panel without deleting. Initial action focus remains open. |
| Popover.219 | — | Cancel must close without confirming. | Partial [Overlays](../support/interaction.fpas). Confirmation dialog via Cancel, Escape and Delete instead of a branch popover. |
| Popover.226 | Key(3); | Escape must cancel without confirming. | Linux [Disclosure](../support/inspection.fpas) focuses the branch trigger and checks Escape without deletion. |
| Popover.232 | Key(2); | The affirmative action must dispatch exactly once. | Partial [Overlays](../support/interaction.fpas). Confirmation dialog via Cancel, Escape and Delete instead of a branch popover. |

## [PublishedGallery.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/PublishedGallery.fpas)

Page → SelectPage, Drawer → OpenDrawer, Theme → SelectTheme. Checks: 31. [Native checks and limits](phase-4.md#interaction).

Routines by line — Open:85 VerifyDesktop:99 VerifyDrawer:181 VerifySnapshotReentry:198 Update:199 Verify:233 Encoded:309 Observe:314 Run:360

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| PublishedGallery.102 | — | Gallery did not present. | [Linux evidence](../support/journeys.fpas), Windows pending |
| PublishedGallery.103 | — | Unexpected renderer. | Partial [Probe](../window.fpas). The test window must use the [requested renderer](../../docs/verification.md#choose-a-window-renderer). |
| PublishedGallery.104 | — | Overview is the initial page. | Linux [Edit](../support/journeys.fpas). Overview renders the palette on startup. |
| PublishedGallery.105 | — | The gallery brand is missing. | Linux [Overview](../support/interaction.fpas) checks the brand and places the accent row below the theme selector. |
| PublishedGallery.113 | — | All gallery destinations should be present. | [Linux evidence](../support/interaction.fpas), Windows pending |
| PublishedGallery.114 | — | The Pickers, Audio or Capture destination is missing. | Partial [Overview](../support/interaction.fpas). Destination count, order and bounds. |
| PublishedGallery.123 | — | The sidebar starts below the gallery brand. | Partial [Overview](../support/interaction.fpas). Destination count, order and bounds. |
| PublishedGallery.127 | — | Gallery navigation is in page order. | [Linux evidence](../support/interaction.fpas), Windows pending |
| PublishedGallery.128 | — | Gallery navigation uses the desktop sidebar width. | Partial [Overview](../support/interaction.fpas). Destination count, order and bounds. |
| PublishedGallery.132 | — | The sidebar needs the full-width Light and Dark selector. | Partial [Overview](../support/interaction.fpas) checks the captions and sidebar bounds. Full-width equality remains open. |
| PublishedGallery.138 | — | The accent row belongs below the appearance selector. | Linux [Overview](../support/interaction.fpas) checks the brand and places the accent row below the theme selector. |
| PublishedGallery.145 | A.Send(Session, State.Msg.Show(State.Page.Buttons)); | Button sections are missing. | Partial [Actions](../support/interaction.fpas). Button samples, no section labels. |
| PublishedGallery.149 | — | Confirmed button examples are missing. | Partial [Actions](../support/interaction.fpas). Button samples, no section labels. |
| PublishedGallery.153 | — | Disabled example accepts input. | [Linux evidence](../support/interaction.fpas), Windows pending |
| PublishedGallery.154 | — | Icon actions are missing. | Partial [Actions](../support/interaction.fpas). Button samples, no section labels. |
| PublishedGallery.158 | — | The hold button is missing. | [Linux evidence](../support/interaction.fpas), Windows pending |
| PublishedGallery.163 | A.Send(Session, State.Msg.Shared(SliceShared.Msg.SetAccent(Themes.Accent.Violet))); A.Send(Session, State.Msg.Shared(SliceShared.Msg.SetAppearance(Switchers.Selection.Dark))); | Theme did not change. | [Linux evidence](../support/journeys.fpas), Windows pending |
| PublishedGallery.164 | — | Dark discarded the accent. | Partial [Browse](../support/journeys.fpas). Theme after resizing. |
| PublishedGallery.170 | A.Send(Session, State.Msg.Show(State.Page.Overlays)); A.Send(Session, State.Msg.Overlays(SliceOverlays.Msg.SetSheet(true))); | The sheet close action owns focus. | Partial [Browse](../support/journeys.fpas). Escape instead of close affordance. |
| PublishedGallery.171 | — | The sheet did not disable the page. | Partial [Browse](../support/journeys.fpas). Escape instead of close affordance. |
| PublishedGallery.174 | A.Send(Session, State.Msg.Overlays(SliceOverlays.Msg.SetSheet(false))); A.Send(Session, State.Msg.Show(State.Page.Actions)); | The actions page is missing. | Linux [Split](../support/inspection.fpas) opens the Actions page split menu and selects a command. |
| PublishedGallery.175 | — | Both halves of the split button must be interactive. | Partial [Split](../support/inspection.fpas) addresses the menu half. Verify both actions by pointer. |
| PublishedGallery.184 | — | Compact gallery did not present. | [Linux evidence](../support/journeys.fpas), Windows pending |
| PublishedGallery.185 | — | The narrow gallery needs a drawer. | [Linux evidence](../support/journeys.fpas), Windows pending |
| PublishedGallery.187 | A.Send(Compact, State.Msg.SetDrawer(true)); | The drawer close action owns focus. | Partial [Browse](../support/journeys.fpas). Drawer has focus, no close control ID. |
| PublishedGallery.188 | — | The drawer did not disable the page. | Linux [DrawerConsumesOutsideClick](../behavior/retained.fpas). Click behind the drawer dismisses it without opening a page. |
| PublishedGallery.190 | — | The drawer must keep its accent controls visible. | Failure [DrawerKeepsAccentsVisible](../diagnostics/drawer.fpas). At 740 × 820 the footer starts below the sheet viewport. [DrawerScrollReachesAccents](../behavior/details.fpas) reaches it with the wheel. |
| PublishedGallery.195 | A.Send(Compact, State.Msg.Show(State.Page.Overlays)); | The drawer did not select the destination. | [Linux evidence](../support/journeys.fpas), Windows pending |
| PublishedGallery.227 | — | The initial frame was not presented. | Host. CLR snapshot callback reentry. |
| PublishedGallery.230 | A.Send(Session, State.Msg.Preview); | Snapshot must reject reentry from an update callback. | Host. CLR snapshot callback reentry. |
| PublishedGallery.368 | — | Unknown renderer. | Harness. Unknown renderer guard. |

## [ReaderContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ReaderContract.fpas)

Reader → Reader. Checks: 13. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — VerifyAnchorScopes:21 RejectAnchor:22 Verify:66 Inject:67 Step:87 CheckActive:94 CheckJump:112

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Reader.27 | — | A.Check(Error.Message.Contains(Reason), Error.Message); | Harness. Rejection helper. |
| Reader.31 | — | Expected scroll anchor validation to reject the view. | Harness. Rejection helper. |
| Reader.90 | — | The Reader page closed unexpectedly. | Linux [Reader](../support/display.fpas). Require presentation. |
| Reader.96 | — | A.Check( A.Control(Session, Outline).Value = Anchor, 'The outline did not select ' + Anchor + ', active is ' + A.Control(Session, Outline).Value ); | Linux [Reader](../support/display.fpas) checks Install selection, bounds and focus, the 560-point viewport and both scroll offsets. |
| Reader.101 | — | Exactly the active outline entry must be marked. | Linux [Reader](../support/display.fpas) checks Install selection, bounds and focus, the 560-point viewport and both scroll offsets. |
| Reader.116 | — | A.Check( Sys.Math.Abs(Destination.Y - Viewport.Y - 12.0F) < 1.0F, 'The jump did not bring ' + Anchor + ' to the reader inset. Actual Y: ' + Destination.Y.ToString() ); | Linux [Reader](../support/display.fpas) checks the install anchor against the reader inset after layout. |
| Reader.121 | — | The surrounding page should stay in place. | Linux [Reader](../support/display.fpas) checks Install selection, bounds and focus, the 560-point viewport and both scroll offsets. |
| Reader.149 | Window.SetReducedMotion(true); Step(Session, 3); | The original reader needs a 560-point viewport. | Linux [Reader](../support/display.fpas) checks Install selection, bounds and focus, the 560-point viewport and both scroll offsets. |
| Reader.151 | — | The first article anchor must be an invisible zero-height, full-width destination. | Partial [Reader](../support/display.fpas). Navigate and return to top without anchor inspection. |
| Reader.159 | — | The Install entry has no native hit area. | Linux [Reader](../support/display.fpas) checks Install selection, bounds and focus, the 560-point viewport and both scroll offsets. |
| Reader.184 | Step(Session); Step(Session); Step(Session, 4); Step(Session); Step(Session, 4); | Wheel input must move the inner article. | Linux [Reader](../support/display.fpas) checks Install selection, bounds and focus, the 560-point viewport and both scroll offsets. |
| Reader.188 | — | Wheel input moved the surrounding page. | Linux [Reader](../support/display.fpas) checks Install selection, bounds and focus, the 560-point viewport and both scroll offsets. |
| Reader.195 | — | Install lost its native keyboard focus. | Linux [Reader](../support/display.fpas) checks Install selection, bounds and focus, the 560-point viewport and both scroll offsets. |

## [RulerHistogramContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/RulerHistogramContract.fpas)

Pickers → Picker and Fields → Edit. Checks: 11. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Verify:19 Update:20 Inject:36 Step:58 Aim:63 Release:74 Focus:83 Key:91

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| RulerHistogram.60 | — | The Pickers page closed unexpectedly. | Linux [Pickers](../support/editing.fpas). Require picker frame and usable target. |
| RulerHistogram.66 | — | A.Check( Track.Width > 18.0F and Track.Height > 0.0F, 'Missing native slider geometry for ' + Id ); | Partial [Pickers](../support/editing.fpas). Require usable target without the 18-point threshold. |
| RulerHistogram.88 | A.Send(Session, State.Msg.Preview); | A.Check(A.Control(Session, Id).Focused, 'Focus did not reach ' + Id); | Linux [FocusRangeAndRuler](../behavior/details.fpas) checks range focus, Enter, Escape, ruler focus and four ticks with Shift+Right. |
| RulerHistogram.129 | Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Step(Session); | The gallery must use the original ruler and price values. | Partial [Pickers](../support/editing.fpas). Temperature and price drags, no endpoint focus inspection. |
| RulerHistogram.145 | Focus(Session, Temperature); Key(Session, 2); Step(Session); Release(Session); | Pointer input must move the lower price endpoint. | Partial [Pickers](../support/editing.fpas). Temperature and price drags, no endpoint focus inspection. |
| RulerHistogram.152 | Key(Session, 6); Key(Session, 12); | Space must switch to the upper price endpoint. | Partial [Pickers](../support/editing.fpas). Temperature and price drags, no endpoint focus inspection. |
| RulerHistogram.162 | Step(Session); Step(Session); Release(Session); | Dragging the lower endpoint cannot cross the upper one. | [Linux evidence](../support/editing.fpas), Windows pending |
| RulerHistogram.169 | Focus(Session, Temperature); Key(Session, 8, 1); | Shift+Right must advance four half-degree ticks. | Linux [FocusRangeAndRuler](../behavior/details.fpas) checks range focus, Enter, Escape, ruler focus and four ticks with Shift+Right. |
| RulerHistogram.179 | Step(Session); Step(Session); Step(Session); | Dragging the tape by one tick must add half a degree. | Partial [Pickers](../support/editing.fpas). Temperature and price drags, no endpoint focus inspection. |
| RulerHistogram.189 | Release(Session); Step(Session); Step(Session); | The page must leave vertical wheel input for the ruler. | Partial [Pickers](../support/editing.fpas). Temperature and price drags, no endpoint focus inspection. |
| RulerHistogram.196 | Step(Session); Step(Session); | The ruler must also accept horizontal wheel input. | Partial [Pickers](../support/editing.fpas). Temperature and price drags, no endpoint focus inspection. |

## [ScrollOptionsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ScrollOptionsContract.fpas)

Layout page → ViewportChanged. Checks: 15. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Verify:20 Changed:21 View:33 Inject:62 SetPosition:70

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| ScrollOptions.27 | — | GUI scroll proposals must use logical points. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.74 | — | The viewport closed during a position request. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.91 | Window.SetReducedMotion(true); | Scroll options did not open. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.95 | — | Native viewport extents did not survive composition. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.99 | — | Native viewport padding was lost. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.100 | — | Native gap between direct children was lost. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.104 | — | Reveal changed an offset before a layout existed. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.105 | — | The viewport closed during the first reveal. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.107 | — | A reveal must scroll just enough to make the bottom edge visible. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.113 | — | The viewport closed after revealing a row. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.114 | — | Revealing a fully visible row must not move it or report another change. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.119 | — | A row owned by a nested viewport must not move its enclosing viewport. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.124 | — | Revealing a row taller than the viewport must align its top. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.131 | — | The viewport closed during wheel input. | Host. Standalone scroll proposal, reveal and viewport ownership. |
| ScrollOptions.132 | — | The wheel proposal did not preserve fractional logical points. | Host. Standalone scroll proposal, reveal and viewport ownership. |

## [SegmentedContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/SegmentedContract.fpas)

Choices → Choose. Checks: 14. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:15 Control:22 Verify:38 Update:39 Inject:54 Key:62

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Segmented.18 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helpers. |
| Segmented.30 | — | raise new Sys.InvalidOperationException('Missing segment: ' + Id + '/' + Key); | Harness. Failure helpers. |
| Segmented.65 | — | The segment frame closed. | Linux [Actions](../support/interaction.fpas). Require segment frames. |
| Segmented.66 | — | The selection update closed. | Linux [Actions](../support/interaction.fpas). Require segment frames. |
| Segmented.88 | Window.SetReducedMotion(true); | The segment gallery did not present. | Linux [Actions](../support/interaction.fpas). Require segment frames. |
| Segmented.89 | — | Medium segments must retain CUI height. | Linux [Actions](../support/interaction.fpas). Check heights in logical points. |
| Segmented.90 | — | Small segments must retain CUI height. | Linux [Actions](../support/interaction.fpas). Check heights in logical points. |
| Segmented.91 | — | Upstream labels are missing. | Linux [Segments](../support/inspection.fpas) checks labels, focus, Board, the Timeline boundary and the independent Week selection. |
| Segmented.101 | discard Session.Post(State.Msg.Preview); | Focus request failed. | Linux [Segments](../support/inspection.fpas) checks labels, focus, Board, the Timeline boundary and the independent Week selection. |
| Segmented.103 | — | A segment focus request was lost. | Linux [Segments](../support/inspection.fpas) checks labels, focus, Board, the Timeline boundary and the independent Week selection. |
| Segmented.105 | Key(Session, 8); | Right must select Board. | Linux [Segments](../support/inspection.fpas) checks labels, focus, Board, the Timeline boundary and the independent Week selection. |
| Segmented.111 | Key(Session, 8); Key(Session, 8); | Right must stop at Timeline. | Linux [Segments](../support/inspection.fpas) checks labels, focus, Board, the Timeline boundary and the independent Week selection. |
| Segmented.118 | Key(Session, 7); discard Session.Post(State.Msg.Preview); | Range focus request failed. | Linux [Segments](../support/inspection.fpas) checks labels, focus, Board, the Timeline boundary and the independent Week selection. |
| Segmented.121 | Key(Session, 8); | Independent model choices must persist. | Linux [Segments](../support/inspection.fpas) checks labels, focus, Board, the Timeline boundary and the independent Week selection. |
