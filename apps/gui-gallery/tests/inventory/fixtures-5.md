# Fixture checks 5 — 247

See the [reading guide](README.md).

## [SelectionContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/SelectionContract.fpas)

Choices → Choose. Checks: 50. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:29 Control:36 Validate:47 Reject:48 Verify:221 Update:222 Inject:241 Step:255 Press:259 Release:266 Click:274 FocusControl:279

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Selection.32 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Rejection helper. |
| Selection.44 | — | raise new Sys.InvalidOperationException('Missing selection control: ' + Id); | Harness. Rejection helper. |
| Selection.57 | — | Check(Rejected, 'Expected selection preflight failure: ' + Reason); | Harness. Rejection helper. |
| Selection.84 | — | Reject( E.Column of int( Group, Checkboxes.Checkbox of int( Radios.ItemId('group', 1), 'Duplicate', true, function(Value: bool): int => 1 ) ), Profile, 'Duplicate' ); | Host. CLR target, IDs, options or format validation. |
| Selection.97 | — | Reject( Radios.RadioGroup of int('invalid', Items, 2, function(Value: int): int => Value), Profile, 'selected index' ); | Host. CLR target, IDs, options or format validation. |
| Selection.103 | — | Reject( Checkboxes.Checkbox of int( 'check', ' ', false, function(Value: bool): int => 1, HideLabel := true ), Profile, 'accessible label' ); | Host. CLR target, IDs, options or format validation. |
| Selection.114 | — | Reject(E.Column of int(CheckBox, CheckBox), Profile, 'Duplicate'); | Host. CLR target, IDs, options or format validation. |
| Selection.116 | — | Reject( Switches.Switch of int('switch', ' ', false, function(Value: bool): int => 2), Profile, 'accessible label' ); | Host. CLR target, IDs, options or format validation. |
| Selection.121 | — | Reject(E.Column of int(Toggle, Toggle), Profile, 'Duplicate'); | Host. CLR target, IDs, options or format validation. |
| Selection.142 | — | Reject(Node, V.Target.Terminal, 'Graphical profile'); | Host. CLR target, IDs, options or format validation. |
| Selection.143 | — | Reject(Node, V.Target.Portable, 'Graphical profile'); | Host. CLR target, IDs, options or format validation. |
| Selection.146 | — | Reject( S.Slider of int('invalid', 'Slider', 0.0F, 0.0F, 0.0F, function(Value: float): int => 4), V.Target.Graphical, 'finite increasing bounds' ); | Host. CLR target, IDs, options or format validation. |
| Selection.157 | — | Reject( S.Slider of int( 'invalid', 'Slider', 0.0F, 0.0F, 1.0F, function(Value: float): int => 4, new S.Options(ShowValue := true, Format := Format) ), V.Target.Graphical, 'floating-point conversion' ); | Host. CLR target, IDs, options or format validation. |
| Selection.165 | — | Reject( R.RangeSlider of int( 'invalid', 'Range', new R.Interval(1.0F, 0.0F), 0.0F, 1.0F, function(Value: R.Interval): int => 5 ), V.Target.Graphical, 'ordered endpoints' ); | Linux [Layout](../support/chrome.fpas). Reject reversed endpoints. |
| Selection.176 | — | Reject( Ratings.Rating of int('invalid', 'Rating', 6, function(Value: int): int => Value), V.Target.Graphical, 'value within that range' ); | Host. CLR target, IDs, options or format validation. |
| Selection.200 | — | Reject( Ratings.Rating of int( 'invalid', 'Rating', 17, function(Value: int): int => Value, Maximum := 30 ), V.Target.Graphical, 'value within that range' ); | Host. CLR target, IDs, options or format validation. |
| Selection.210 | — | Reject( E.Column of int(new L.Flow(Wrap := true), E.Text of int('Invalid')), V.Target.Graphical, 'Wrapping requires a row' ); | Host. CLR target, IDs, options or format validation. |
| Selection.257 | — | The Selection gallery closed. | Linux [Selection](../support/interaction.fpas). Require frames. |
| Selection.310 | discard Session.Post(State.Msg.Preview); Step(Session); Window.SetReducedMotion(true); Step(Session); | The native defaults are checked and on. | Linux [Selection](../support/interaction.fpas). Model defaults and distinct columns. |
| Selection.314 | — | The desktop checkbox and switch cards should share a row. | Linux [Selection](../support/interaction.fpas). Model defaults and distinct columns. |
| Selection.318 | — | The default radio choice is Every 5 minutes. | Linux [Selection](../support/interaction.fpas). Model defaults and distinct columns. |
| Selection.322 | — | Selection must show the native card and slider defaults. | Linux [Selection](../support/interaction.fpas). Model defaults and distinct columns. |
| Selection.330 | — | The original chip defaults and four-star rating must be shown. | Linux [Selection](../support/interaction.fpas). Model defaults and distinct columns. |
| Selection.335 | — | The six chips fit in one row at desktop width. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Selection.339 | Click(Session, 'newsletter'); | Clicking the checkbox caption must toggle it. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Selection.344 | Click(Session, 'disabled-option'); | A disabled checkbox must ignore clicks. | Linux [Selection](../support/interaction.fpas). Disabled click, switch focus, Space and radio reselection. |
| Selection.350 | — | The switch lost its requested keyboard focus. | Linux [Selection](../support/interaction.fpas). Disabled click, switch focus, Space and radio reselection. |
| Selection.354 | Step(Session); Step(Session); | Space must change the focused switch independently. | Linux [Selection](../support/interaction.fpas). Disabled click, switch focus, Space and radio reselection. |
| Selection.360 | Click(Session, 'save-frequency/0'); | Choosing Every change must clear the previous radio selection. | Linux [Selection](../support/interaction.fpas). Disabled click, switch focus, Space and radio reselection. |
| Selection.366 | Click(Session, 'save-frequency/0'); | Activating the selected radio must propose nothing. | Linux [Selection](../support/interaction.fpas). Disabled click, switch focus, Space and radio reselection. |
| Selection.369 | Click(Session, 'places', '0'); | Clicking the card must select This computer. | Linux [Selection](../support/interaction.fpas). First card, middle star and clear. |
| Selection.374 | — | Focusing the group must focus its selected card. | Partial [Selection](../support/interaction.fpas). Right moves selection, no individual card focus ID. |
| Selection.381 | Step(Session); Step(Session); | Right must move both selection and focus by one card. | Partial [Selection](../support/interaction.fpas). Right moves selection, no individual card focus ID. |
| Selection.389 | discard Session.Post(State.Msg.Shared(SliceShared.Msg.SetBrightness(43.0F))); Step(Session); Step(Session); | Painting a stepped slider must preserve the model value. | Linux [Selection](../support/interaction.fpas). Stable brightness value and focus. |
| Selection.394 | — | The brightness track must accept focus. | Linux [Selection](../support/interaction.fpas). Stable brightness value and focus. |
| Selection.398 | Step(Session); Step(Session); | Right must adjust brightness using its ten-point step. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Selection.408 | discard Session.Post(State.Msg.Show(State.Page.Overlays)); discard Session.Post(State.Msg.Shared(SliceShared.Msg.SetBrightness(43.0F))); Step(Session); discard Session.Post(State.Msg.Show(State.Page.Selection)); Step(Session); | Entering Selection must snap the shared filter value to the native brightness step. | Product. Selection and overlay filters have separate values. |
| Selection.416 | Press(Session, Track, 1.0F / Track.Width); Step(Session); | Pressing the left end must move the lower price. | Linux [Selection](../support/interaction.fpas). Endpoints, clamp, keyboard and chip focus. |
| Selection.423 | Step(Session); Release(Session); | A dragged endpoint cannot cross the other endpoint. | Linux [Selection](../support/interaction.fpas). Endpoints, clamp, keyboard and chip focus. |
| Selection.429 | Press(Session, Track, 1.0F - 1.0F / Track.Width); Release(Session); | Pressing the right end must move the upper price. | Linux [Selection](../support/interaction.fpas). Endpoints, clamp, keyboard and chip focus. |
| Selection.436 | Step(Session); Step(Session); | Left must adjust the upper endpoint after a pointer adjustment. | Linux [Selection](../support/interaction.fpas). Endpoints, clamp, keyboard and chip focus. |
| Selection.445 | Step(Session); Step(Session); Step(Session); | Space must switch the active endpoint so Up adjusts the lower value. | Linux [Selection](../support/interaction.fpas). Endpoints, clamp, keyboard and chip focus. |
| Selection.451 | Click(Session, 'category-engineering'); | Clicking a chip must change only its selection. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Selection.457 | — | A chip must accept keyboard focus. | Linux [Selection](../support/interaction.fpas). Endpoints, clamp, keyboard and chip focus. |
| Selection.461 | Step(Session); Step(Session); | Space must toggle the focused chip. | [Linux evidence](../support/interaction.fpas), Windows pending |
| Selection.467 | Click(Session, 'rating'); | Clicking the middle star must set a three-star rating. | Linux [Selection](../support/interaction.fpas). First card, middle star and clear. |
| Selection.472 | Click(Session, 'rating'); | Clicking the selected star again must clear the rating. | Linux [Selection](../support/interaction.fpas). First card, middle star and clear. |
| Selection.487 | Step(Session); | Two columns must fit at the minimum grid width. | Partial [InputAndSelectionCardsStackOnNarrowSurfaces](../behavior/layout.fpas). Two columns at 740 points, no exact threshold assertion. |
| Selection.489 | — | The checkbox and switch cards must stack below the minimum grid width. | Linux [InputAndSelectionCardsStackOnNarrowSurfaces](../behavior/layout.fpas). Switches below checkboxes. |
| Selection.496 | — | At compact width, the last chip must wrap below the first. | Linux [InputAndSelectionCardsStackOnNarrowSurfaces](../behavior/layout.fpas). Last chip moves below the first. |

## [SkeletonContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/SkeletonContract.fpas)

Feedback → Feedback and Motion → Motion. Checks: 21. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — Validate:22 Reject:23 Verify:95 View:96 Near:130

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Skeleton.28 | — | A.Check(Error.Message.Contains(Reason), Error.Message); | Harness. Rejection helper. |
| Skeleton.32 | — | Skeleton sizing accepted an invalid view. | Harness. Rejection helper. |
| Skeleton.35 | — | Reject(Skel.Skeleton of int('s'), V.Target.Terminal, 'Graphical profile'); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.36 | — | Reject(Skel.Skeleton of int('s'), V.Target.Portable, 'Graphical profile'); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.37 | — | Reject(Skel.Skeleton of int('s', L.Extent.Content), V.Target.Graphical, 'content'); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.38 | — | Reject( Skel.Skeleton of int('s', L.Extent.Fixed(L.Measure.Cells(4))), V.Target.Graphical, 'terminal' ); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.43 | — | Reject( E.Column of int(Skel.Skeleton of int('same'), Spin.Spinner of int('same')), V.Target.Graphical, 'Duplicate' ); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.50 | — | Reject(Skel.Skeleton of int('s', Extent), V.Target.Graphical, 'percentage'); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.51 | — | Reject( Buttons.Button of int('b', 'Example', 0, new Buttons.Options(Width := Extent)), V.Target.Graphical, 'percentage' ); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.56 | — | Reject( E.Size of int(E.Text of int('text'), new L.Flex(Basis := Extent)), V.Target.Graphical, 'percentage' ); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.64 | — | Reject((E.Element of int).Skeleton('s', L.Extent.Fill, Value), V.Target.Graphical, 'finite'); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.68 | — | Reject( E.Size of int(E.Text of int('text'), new L.Flex(Basis := L.Extent.Percent(50.0F))), Profile, 'Graphical profile' ); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.73 | — | Reject( Buttons.Button of int( 'b', 'Example', 0, new Buttons.Options(Width := L.Extent.Percent(50.0F)) ), Profile, 'Graphical profile' ); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.85 | — | Reject( E.Size of int(E.Text of int('text'), new L.Flex(Basis := L.Extent.Percent(50.0F), Grow := 1)), V.Target.Graphical, 'cannot grow' ); | Host. CLR extent, target, ID and size preflight. |
| Skeleton.132 | — | A.Check( Sys.Math.Abs(Actual - Expected) < 0.6F, Reason + ': ' + Actual.ToString() + ' expected ' + Expected.ToString() ); | Linux [SkeletonResizeAndRemoval](../behavior/indicators.fpas) checks fixed, percentage and fill geometry, passivity, removal and reinsertion. |
| Skeleton.146 | Window.SetReducedMotion(true); | Skeleton session closed after resize. | Linux [SkeletonResizeAndRemoval](../behavior/indicators.fpas) checks fixed, percentage and fill geometry, passivity, removal and reinsertion. |
| Skeleton.147 | — | Skeleton session closed while settling resize. | Linux [SkeletonResizeAndRemoval](../behavior/indicators.fpas) checks fixed, percentage and fill geometry, passivity, removal and reinsertion. |
| Skeleton.162 | — | Skeleton must remain passive. | Linux [SkeletonResizeAndRemoval](../behavior/indicators.fpas) checks fixed, percentage and fill geometry, passivity, removal and reinsertion. |
| Skeleton.166 | — | Skeleton must not invent content. | Linux [SkeletonResizeAndRemoval](../behavior/indicators.fpas) checks fixed, percentage and fill geometry, passivity, removal and reinsertion. |
| Skeleton.170 | A.Send(Session, State.Msg.SetDrawer(true)); | Removed skeletons left inspection controls. | Linux [SkeletonResizeAndRemoval](../behavior/indicators.fpas) checks fixed, percentage and fill geometry, passivity, removal and reinsertion. |
| Skeleton.172 | A.Send(Session, State.Msg.SetDrawer(false)); | Reinserted skeleton did not render. | Linux [SkeletonResizeAndRemoval](../behavior/indicators.fpas) checks fixed, percentage and fill geometry, passivity, removal and reinsertion. |

## [SourceToolsContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/SourceToolsContract.fpas)

Code → Code and More → InspectTools. Checks: 4. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — CapturePage:19 Inject:20 Observe:41 Draw:59 Verify:154

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| SourceTools.61 | — | Source tools gallery closed. | Linux [Source](../support/display.fpas). Require frames. |
| SourceTools.126 | Window.SetReducedMotion(true); A.Send(Session, State.Msg.Preview); Input := '-- '; | The gallery must retain SQL edited through the native input. | Product. The native Code page has no editable SQL example. |
| SourceTools.131 | — | The Files page must show the project hierarchy. | Linux [FilesShowProjectChildren](../behavior/details.fpas) scrolls to the tree and checks src and its three source files. |
| SourceTools.146 | A.Send(Session, State.Msg.Preview); Input := 'echo example output'; | The terminal command must reach the Files model. | [Linux evidence](../support/media.fpas), Windows pending |

## [TableGroupContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TableGroupContract.fpas)

Grid → GridChanged and Data → DataChanged. Checks: 13. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Rows:27 Data:32 View:54 Verify:80 Update:81 Inject:92 Step:107 Control:112 Shows:123 Click:133

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| TableGroup.109 | — | Table group session closed. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.120 | — | raise new Sys.InvalidOperationException('Missing table control: ' + Id); | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.136 | — | A.Check(Area.Width > 0.0F and Area.Height > 0.0F, 'Table control is not visible: ' + Id); | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.165 | Step(Session); Step(Session); Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Step(Session); | The open group header must be an enabled table-group control. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.169 | — | An open group must show its rows. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.172 | Click(Session, 'fruit'); | A click on the group header must propose one fold. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.173 | — | The group must follow the model. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.174 | — | A closed group must hide its rows. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.177 | Click(Session, 'other'); | A data row must stay selectable. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.178 | — | Selecting a data row must not fold the group. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.183 | Step(Session); Step(Session); | Enter on a focused data row must not fold the group. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.186 | Click(Session, 'groups/fruit'); | A mapped group header must deliver its fold. | Host. Standalone grouped table with mapped group callbacks. |
| TableGroup.187 | — | The mapped fold must reopen the group. | Host. Standalone grouped table with mapped group callbacks. |

## [TextAreaContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TextAreaContract.fpas)

Fields → Edit. Checks: 9. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Control:20 Check:31 Verify:42 Update:43 Build:54 Inject:73 Step:97

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| TextArea.28 | — | raise new Sys.InvalidOperationException('Missing multiline fixture control ' + Id); | Harness. Failure helper. |
| TextArea.34 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helper. |
| TextArea.99 | — | The text area fixture closed. | Host. Custom scrolling viewport and submit handler. |
| TextArea.152 | Window.SetReducedMotion(true); Step(Session); Step(Session); | The text area must keep its native dimensions and initial autofocus. | Host. Custom scrolling viewport and submit handler. |
| TextArea.162 | Step(Session); Step(Session); | The textarea must receive the wheel before the enclosing viewport. | Host. Custom scrolling viewport and submit handler. |
| TextArea.166 | — | The wheel point must be inside the text area. | Host. Custom scrolling viewport and submit handler. |
| TextArea.175 | Step(Session); Step(Session); Step(Session); Step(Session); | Check( Edited.StartsWith( 'First' + cast 10 as char, Sys.StringComparison.Ordinal ) and Edited.Contains('!'), 'Clicking at the top after scrolling must edit a later line. Marker index ' + Edited.IndexOf('!').ToString() + ', focused ' + Control( Session, 'area' ).Focused.ToString() + '.' ); | Host. Custom scrolling viewport and submit handler. |
| TextArea.189 | Step(Session); Step(Session); | Ctrl+Enter must submit the text without a line break or the displayed affixes. | Host. Custom scrolling viewport and submit handler. |
| TextArea.201 | Step(Session); Step(Session); Step(Session); | The outer viewport must receive the wheel at the end of the text area. | Host. Custom scrolling viewport and submit handler. |

## [TextFieldContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TextFieldContract.fpas)

Fields → Edit. Checks: 44. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Check:23 Control:30 HasLabel:41 Validate:52 Reject:53 VerifyGallery:142 Inject:143 Exercise:163 Step:164 Key:168 TypeText:175 Click:181 VerifyOptions:361 Update:362 Build:376 Inject:410 Exercise:427 Step:428 Click:432 VerifyCompact:534 Verify:570

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| TextField.26 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Rejection helper. |
| TextField.38 | — | raise new Sys.InvalidOperationException('Missing text field control ' + Id); | Harness. Rejection helper. |
| TextField.58 | — | Check(Error.Message.Contains(Reason), Error.Message); | Harness. Rejection helper. |
| TextField.62 | — | Text field preflight accepted an invalid view. | Harness. Rejection helper. |
| TextField.67 | — | Reject( F.TextField of string('field', '', Identity, new F.Options(Password := true)), V.Target.Terminal, 'Graphical profile' ); | Host. CLR input node and target preflight. |
| TextField.72 | — | Reject( F.TextField of string('field', '', Identity, new F.Options(Autofocus := true)), V.Target.Terminal, 'Graphical profile' ); | Host. CLR input node and target preflight. |
| TextField.77 | — | Reject( F.TextField of string('field', '', Identity, new F.Options(Width := L.Extent.Percent(101.0F))), V.Target.Graphical, 'between zero and 100' ); | Host. CLR input node and target preflight. |
| TextField.84 | — | Reject(Search, V.Target.Portable, 'terminal or graphical profile'); | Host. CLR input node and target preflight. |
| TextField.85 | — | Reject( SearchFields.SearchField of string( 'query', '', Identity, new SearchFields.Options(Password := true) ), V.Target.Terminal, 'Graphical profile' ); | Host. CLR input node and target preflight. |
| TextField.105 | — | Reject( TextAreas.TextArea of string('about', '', Identity, new TextAreas.Options(Prefix := 'About:')), V.Target.Terminal, 'Graphical profile' ); | Host. CLR input node and target preflight. |
| TextField.109 | — | Reject( TextAreas.TextArea of string('about', '', Identity, new TextAreas.Options(Password := true)), V.Target.Terminal, 'Graphical profile' ); | Host. CLR input node and target preflight. |
| TextField.117 | — | Reject( TextAreas.TextArea of string('about', 'line' + cast 13 as char, Identity), V.Target.Graphical, 'LF line endings' ); | Host. CLR input node and target preflight. |
| TextField.122 | — | Reject( TextAreas.TextArea of string( 'about', '', Identity, new TextAreas.Options(Height := float.PositiveInfinity) ), V.Target.Graphical, 'height must be finite' ); | Host. CLR input node and target preflight. |
| TextField.132 | — | Reject( F.TextField of string('field', 'é', Identity, new F.Options(MaxUtf8Bytes := 1)), V.Target.Graphical, 'exceeds its UTF-8 capacity' ); | Host. CLR input node and target preflight. |
| TextField.136 | — | Reject( F.TextField of string('field', 'line' + Sys.Environment.NewLine, Identity), V.Target.Graphical, 'single-line' ); | Host. CLR input node and target preflight. |
| TextField.166 | — | The text field gallery closed. | Linux [Inputs](../support/editing.fpas). Require presentation. |
| TextField.197 | Step(); Step(); Step(); Step(); Step(); | The original text fields must use two columns with the email hint. | Linux [Inputs](../support/editing.fpas) verifies field geometry, hint, edited text, password validation and redaction. |
| TextField.209 | — | The complete original card must place Search beside Password and About across both columns. | Linux [Inputs](../support/editing.fpas) verifies field geometry, hint, edited text, password validation and redaction. |
| TextField.217 | Click('input-search'); TypeText('rain'); | Search must retain the edited query. | Linux [Inputs](../support/editing.fpas) verifies field geometry, hint, edited text, password validation and redaction. |
| TextField.222 | Click(SearchFields.ClearId('input-search')); | The native search clear action must empty the query and return editor focus. | Partial [Inputs](../support/editing.fpas) clears Search with Backspace. The clear decoration is not targeted. |
| TextField.238 | Click('input-about'); Key(15, Primary); TypeText('Alpha'); Key(2); TypeText('Béta'); Key(9); Key(12); TypeText('!'); | Check( Control of State.Msg(Session, 'input-about').Value = 'Alpha!' + cast 10 as char + 'Béta', 'Enter must insert LF and Up and End must edit the previous visual line.' ); | Partial [Inputs](../support/editing.fpas). Unicode textarea editing, no multiline caret probe. |
| TextField.246 | Click('input-name'); Key(15, Primary); TypeText('Zoë 🐱'); | Typing must preserve UTF-8. | Linux [Inputs](../support/editing.fpas). Unicode input, Backspace and undo. |
| TextField.251 | Key(4); | Backspace must remove the complete code point. | Linux [Inputs](../support/editing.fpas). Unicode input, Backspace and undo. |
| TextField.256 | Key(40, Primary); | Undo must restore the edited text. | Linux [Inputs](../support/editing.fpas). Unicode input, Backspace and undo. |
| TextField.265 | Key(15, Primary); TypeText('x'); discard Session.Post(State.Msg.Shared(SliceShared.Msg.SetName('éZ'))); Step(); TypeText('!'); | A model replacement must reset stale UTF-8 offsets. | Host. External model replacement. |
| TextField.273 | Click('input-password'); TypeText('sample'); | The password must report its error without exposing its value. | Linux [Inputs](../support/editing.fpas) verifies field geometry, hint, edited text, password validation and redaction. |
| TextField.279 | Click(Reveal); | Revealing the password must change the native action without exposing its value in the snapshot. | Linux [PasswordVisibilityAndRedaction](../behavior/targets.fpas) checks both eye icons and keeps the value out of observations. |
| TextField.288 | Click(Reveal); | The eye must mask the password again. | Linux [PasswordVisibilityAndRedaction](../behavior/targets.fpas) checks both eye icons and keeps the value out of observations. |
| TextField.299 | Click('input-email'); Key(15, Primary); TypeText('maya+inputs@example.com'); discard Session.Post(State.Msg.Show(State.Page.Overview)); Step(); Step(); | Editing Full name and Email in Inputs must update the shared workspace fields. | Partial [Edit](../support/journeys.fpas). Full name edit and focus. |
| TextField.308 | discard Session.Post(State.Msg.Show(State.Page.SmartInputs)); Step(); Step(); | The original affixes and field widths must be visible. | Partial [Inputs](../support/editing.fpas). Unicode textarea editing, no displayed value. |
| TextField.318 | Click('input-url'); Key(15, Primary); TypeText('example.com'); | The displayed prefix must remain outside the value. | Partial [Inputs](../support/editing.fpas). Unicode textarea editing, no displayed value. |
| TextField.430 | — | The text field options fixture closed. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.447 | Step(); Step(); Step(); Step(); Step(); | The first enabled autofocus, fixed width and percentage width must reach CUI. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.458 | Step(); Step(); | Capacity must preserve UTF-8 and Enter must follow the edit with the same text. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.463 | Click(F.ClearId('edit')); | The native clear action must update the model. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.472 | Click('read-only'); Step(); Step(); | A read-only field must allow focus without editing. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.478 | discard Session.Post(Msg.Focus); Step(); | A later focus request must find the editor by its stable ID. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.483 | Click(F.RevealId('disabled')); | A disabled password field must disable its reveal action. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.489 | — | Search must use its native width. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.491 | Click(Reveal); | A masked search field must have a working native reveal button. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.500 | Click('query'); Step(); Step(); | Search must submit its query without affixes and omit the password from the snapshot. | Host. Standalone capacity, read-only and masked search fixture. |
| TextField.551 | — | The compact text field gallery closed. | Linux [InputAndSelectionCardsStackOnNarrowSurfaces](../behavior/layout.fpas). Compare field positions at two widths. |
| TextField.552 | — | The compact text field layout did not settle. | Linux [InputAndSelectionCardsStackOnNarrowSurfaces](../behavior/layout.fpas). Compare field positions at two widths. |
| TextField.557 | — | The text fields must stack at compact widths. | Linux [InputAndSelectionCardsStackOnNarrowSurfaces](../behavior/layout.fpas). Compare field positions at two widths. |

## [TimePickersContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TimePickersContract.fpas)

Pickers → Picker and Fields → Edit. Checks: 19. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Verify:21 Update:22 Inject:38 Step:58 Aim:63 Leave:76 Click:83 Key:98 Focus:105 HasControl:113

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| TimePickers.60 | — | Time pickers gallery closed unexpectedly. | Linux [Pickers](../support/editing.fpas). Require frames. |
| TimePickers.71 | — | A.Check(Box.Width > 0 and Box.Height > 0, 'Missing native geometry for ' + Id); | Linux [Pickers](../support/editing.fpas). Require frames. |
| TimePickers.110 | A.Send(Session, State.Msg.Preview); | A.Check(A.Control(Session, Id).Focused, 'Focus did not reach ' + Id); | Linux [TimePickerLabelsAndPeriod](../behavior/details.fpas) checks captions, focus, period conversion, Enter and Escape. |
| TimePickers.156 | Window.SetReducedMotion(true); Step(Session); Step(Session); | The original fields must display 24-hour and 12-hour time respectively. | Linux [TimePickerLabelsAndPeriod](../behavior/details.fpas) checks captions, focus, period conversion, Enter and Escape. |
| TimePickers.160 | — | Both time fields use the native default width. | Linux [Pickers](../support/editing.fpas) checks picker widths and calendar visibility and focus across Escape. |
| TimePickers.167 | — | The native reel and dial must show the original initial choices. | Partial [Verify](../reference/pickerinput.fpas). Time choices via view replay without individual popup targets. |
| TimePickers.178 | Focus(Session, Month); Key(Session, 8); Click(Session, Start); | The 24-hour popup must offer the default five-minute choices and no period selector. | Partial [TimePickerLabelsAndPeriod](../behavior/details.fpas) checks the visible time and period controls. Minute intervals remain open. |
| TimePickers.186 | Key(Session, 3); Click(Session, Finish); | The 12-hour popup must offer AM and PM and use a fifteen-minute increment. | Partial [TimePickerLabelsAndPeriod](../behavior/details.fpas) checks the visible time and period controls. Minute intervals remain open. |
| TimePickers.197 | Click(Session, P.MinuteId(Finish, 30)); Click(Session, P.PeriodId(Finish, false)); | A period change must preserve the selected hour and minute. | Linux [TimePickerLabelsAndPeriod](../behavior/details.fpas) checks captions, focus, period conversion, Enter and Escape. |
| TimePickers.205 | Key(Session, 3); Focus(Session, Start); Key(Session, 2); | Enter must open the focused time picker. | Linux [TimePickerLabelsAndPeriod](../behavior/details.fpas) checks captions, focus, period conversion, Enter and Escape. |
| TimePickers.207 | Click(Session, P.MinuteId(Start, 35)); | A minute choice must update the model. | Partial [Verify](../reference/pickerinput.fpas). Time choices via view replay without individual popup targets. |
| TimePickers.209 | Key(Session, 3); | Escape must close the native popup and return focus to its trigger. | Linux [TimePickerLabelsAndPeriod](../behavior/details.fpas) checks captions, focus, period conversion, Enter and Escape. |
| TimePickers.216 | Focus(Session, Month); Key(Session, 10); | Down must advance the wheel one choice. | Partial [Pickers](../support/editing.fpas). Wheel drag only. |
| TimePickers.218 | Key(Session, 10); | The month wheel must wrap at the end. | Partial [Pickers](../support/editing.fpas). Wheel drag only. |
| TimePickers.223 | Step(Session); | A vertical wheel line must advance the native reel. | Partial [Pickers](../support/editing.fpas). Wheel drag only. |
| TimePickers.234 | Step(Session); Step(Session); Step(Session); | Dragging the reel one row must update its selected year. | Partial [Pickers](../support/editing.fpas). Wheel drag only. |
| TimePickers.243 | Step(Session); Click(Session, Face, 0.9F, 0.5F); | The outer hour ring must update the hour. | Linux [Pickers](../support/editing.fpas). Change hour and preserve minutes. |
| TimePickers.245 | Click(Session, Face, 0.5F, 0.9F); | Releasing the hours hand must advance to minute selection. | Partial [Verify](../reference/pickerinput.fpas). Direct dial replay. |
| TimePickers.252 | Focus(Session, D.SelectorId(Dial, false)); Key(Session, 2); Click(Session, Face, 0.1F, 0.5F); | Enter on the hour selector must return the dial to hour mode. | Partial [Verify](../reference/pickerinput.fpas). Direct dial replay. |

## [TitleBarContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TitleBarContract.fpas)

Desktop → Desktop and window host. Checks: 5. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — CheckPage:17 Observe:18 Inject:32 Draw:42 ClickTool:48 Verify:119

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| TitleBar.45 | — | The title bar gallery closed. | Host. Native title bar placement and window commands. |
| TitleBar.52 | — | A.Check( Tool.Enabled and Bounds.Width > 0.0F and Bounds.Height > 0.0F and Bounds.X >= Bar.X and Bounds.X + Bounds.Width <= Bar.X + Bar.Width and Bounds.Y >= Bar.Y and Bounds.Y + Bounds.Height <= Bar.Y + Bar.Height, 'The main segment must contain the title bar tool ' + Key + '.' ); | Host. Native title bar placement and window commands. |
| TitleBar.66 | — | A.Check( LastCommand = Key and Clicks = Before + 1, 'The title bar tool must post ' + Key + ' once.' ); | Host. Native title bar placement and window commands. |
| TitleBar.99 | Window.SetReducedMotion(true); | The gallery must present both named title bar segments. | Host. Native title bar placement and window commands. |
| TitleBar.104 | — | Both title bar segments must fit in one visible row. | Host. Native title bar placement and window commands. |

## [ToastContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ToastContract.fpas)

Feedback → Feedback and Motion → Motion. Checks: 15. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:20 Find:27 Card:38 Count:49 Step:61 VerifyIdle:66 Inject:67 VerifyExamples:124 Update:125 Inject:150 Point:158 Click:163 Verify:259

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Toast.23 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helpers. |
| Toast.46 | — | raise new Sys.InvalidOperationException('Missing toast: ' + Title); | Harness. Failure helpers. |
| Toast.63 | — | The toast gallery closed. | Linux [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) checks trigger focus, pause, stack order, expansion, Undo, close and swipe. |
| Toast.105 | Window.SetReducedMotion(true); Step(Session); discard Session.Post( Step(Session); Step(Session); Step(Session); | Hovering must pause the toast beyond its original lifetime. | Linux [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) checks trigger focus, pause, stack order, expansion, Undo, close and swipe. |
| Toast.118 | Step(Session); | A toast must expire while the native event loop is idle after the pointer leaves. | Partial [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) verifies expiry after leaving with simulated time. Native idle wake is separate. |
| Toast.167 | — | raise new Sys.InvalidOperationException('Missing control: ' + Id); | Harness. Failure helpers. |
| Toast.198 | Step(Session); Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); Click(Session, 'toast-save-profile'); | A newly queued toast must leave focus on its trigger. | Linux [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) checks trigger focus, pause, stack order, expansion, Undo, close and swipe. |
| Toast.204 | Step(Session); Step(Session); | Ordinary repaints must not enqueue another notification. | Linux [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) checks trigger focus, pause, stack order, expansion, Undo, close and swipe. |
| Toast.214 | Click(Session, 'toast-upload'); Click(Session, 'toast-archive'); Step(Session); Step(Session); | The older toast must remain in the stack behind the archive toast. | Linux [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) checks trigger focus, pause, stack order, expansion, Undo, close and swipe. |
| Toast.218 | — | The collapsed stack hides older buttons. | Partial [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) verifies expansion. It does not inspect opacity. |
| Toast.222 | Step(Session); | Hovering must expand the older toast controls. | Linux [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) checks trigger focus, pause, stack order, expansion, Undo, close and swipe. |
| Toast.228 | Click(Session, Archived.Id + '/action'); | The archive example must dismiss without a follow-up notification. | Linux [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) checks trigger focus, pause, stack order, expansion, Undo, close and swipe. |
| Toast.236 | discard Session.Post(State.Msg.Preview); Step(Session); Click(Session, Timed.Id + '/action'); | A timed action must dismiss the toast and deliver its mapped message. | Product. [The archive case](../behavior/surfaces.fpas) dismisses on Undo without dispatch. There is no mapped timed action. |
| Toast.241 | Step(Session); | Deliver the action message once. | Product. [The archive case](../behavior/surfaces.fpas) dismisses on Undo without dispatch. There is no mapped timed action. |
| Toast.251 | Click(Session, 'toast-update'); Step(Session); Step(Session); Step(Session); | Swiping right must dismiss the toast. | Linux [ToastStackPauseUndoCloseAndSwipe](../behavior/surfaces.fpas) checks trigger focus, pause, stack order, expansion, Undo, close and swipe. |

## [ToggleGroupContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ToggleGroupContract.fpas)

Choices → Choose. Checks: 21. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:19 Control:26 Validate:37 Change:38 Reject:42 Verify:108 Update:109 Inject:129 Step:143 Click:147 Key:160

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| ToggleGroup.22 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Rejection helper. |
| ToggleGroup.34 | — | raise new Sys.InvalidOperationException('Missing toggle: ' + Id + '/' + Key); | Harness. Rejection helper. |
| ToggleGroup.51 | — | Check(Rejected, 'Expected toggle group preflight failure: ' + Reason); | Harness. Rejection helper. |
| ToggleGroup.64 | — | Reject(Valid, V.Target.Terminal, 'Graphical profile'); | Host. CLR group option validation. |
| ToggleGroup.65 | — | Reject(Valid, V.Target.Portable, 'Graphical profile'); | Host. CLR group option validation. |
| ToggleGroup.66 | — | Reject( Toggles.ToggleGroup of int('align', Items, &#91;true&#93;, Change, Exclusive), V.Target.Graphical, 'one flag per choice' ); | Host. CLR group option validation. |
| ToggleGroup.70 | — | Reject( Toggles.ToggleGroup of int('align', Items, &#91;false, false&#93;, Change, Exclusive), V.Target.Graphical, 'exactly one selected item' ); | Host. CLR group option validation. |
| ToggleGroup.74 | — | Reject( Toggles.ToggleGroup of int('align', Items, &#91;true, true&#93;, Change, Exclusive), V.Target.Graphical, 'exactly one selected item' ); | Host. CLR group option validation. |
| ToggleGroup.91 | — | Reject( Toggles.ToggleGroup of int( 'format', &#91;new Toggles.Item(Caption + 'b', Icon)&#93;, &#91;true&#93;, Change, IconOnly ), V.Target.Graphical, '255 UTF-8 bytes' ); | Host. CLR group option validation. |
| ToggleGroup.145 | — | The toggle group gallery closed. | Linux [Save](../support/interaction.fpas). Require presentation. |
| ToggleGroup.183 | Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); | The icon-only item lost its label or native square layout. | Partial [Toggles](../support/inspection.fpas) checks square geometry. Accessible icon names remain unobserved. |
| ToggleGroup.187 | — | Bold is initially selected. | Linux [Save](../support/interaction.fpas). Initial flags, Italic and center alignment. |
| ToggleGroup.188 | — | Left is initially selected. | Linux [Save](../support/interaction.fpas). Initial flags, Italic and center alignment. |
| ToggleGroup.193 | Step(Session); Click(Session, 'action-format', '1'); | Clicking Italic must preserve Bold. | Linux [Save](../support/interaction.fpas). Initial flags, Italic and center alignment. |
| ToggleGroup.202 | discard Session.Post(State.Msg.Preview); Step(Session); | An item focus request was lost. | Linux [Toggles](../support/inspection.fpas) checks individual focus, arrows, independent formatting and exclusive alignment. |
| ToggleGroup.204 | Key(Session, 7); | Left must move focus without changing a toggle. | Linux [Toggles](../support/inspection.fpas) checks individual focus, arrows, independent formatting and exclusive alignment. |
| ToggleGroup.210 | Key(Session, 7); Key(Session, 8); | One Right press must reach the next toggle. | Linux [Toggles](../support/inspection.fpas) checks individual focus, arrows, independent formatting and exclusive alignment. |
| ToggleGroup.215 | Key(Session, 6); | Space must turn off Italic without clearing Bold. | Linux [Toggles](../support/inspection.fpas) checks individual focus, arrows, independent formatting and exclusive alignment. |
| ToggleGroup.222 | Click(Session, 'action-align', '0'); | Activating the selected alignment must be a no-op. | Partial [Toggles](../support/inspection.fpas) checks unchanged selection. It does not require message suppression. |
| ToggleGroup.224 | Click(Session, 'action-align', '1'); | A rejected alignment proposal must preserve the model selection. | Partial [Toggles](../support/inspection.fpas) exercises accepted changes. Rejection needs a different update handler. |
| ToggleGroup.231 | Key(Session, 2); | Enter must select only Center. | Linux [Toggles](../support/inspection.fpas) checks individual focus, arrows, independent formatting and exclusive alignment. |

## [TooltipContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TooltipContract.fpas)

Overlay → ShowOverlay or CloseOverlay. Checks: 16. [Native checks and limits](phase-4.md#interaction).

Routines by line — Check:22 Find:29 Reject:40 Verify:57 Inject:58 Update:66 Step:79 Point:83

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Tooltip.25 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Rejection helper. |
| Tooltip.45 | — | Check(Error.Message.Contains(Reason), Error.Message); | Harness. Rejection helper. |
| Tooltip.49 | — | Tooltip preflight accepted an invalid view. | Harness. Rejection helper. |
| Tooltip.81 | — | The tooltip gallery closed. | Linux [Actions](../support/interaction.fpas). Require presentation. |
| Tooltip.91 | — | Reject(Tip, V.Target.Terminal, 'Graphical profile'); | Host. CLR tooltip target and content preflight. |
| Tooltip.92 | — | Reject(Tip, V.Target.Portable, 'Graphical profile'); | Host. CLR tooltip target and content preflight. |
| Tooltip.93 | — | Reject( T.Tooltip of int(E.Text of int('Label'), 'Hint'), V.Target.Graphical, 'interactive target' ); | Host. CLR tooltip target and content preflight. |
| Tooltip.106 | — | Reject( Icons.IconButton of int( 'bold', Sys.Char.ConvertFromUtf32($E05D), Caption, 1, new Icons.Options(Shortcut := 'BB') ), V.Target.Graphical, '255 UTF-8 bytes' ); | Host. CLR tooltip target and content preflight. |
| Tooltip.114 | — | Reject( B.Button of int('button', 'Button', 1, new B.Options(Tooltip := Caption, Shortcut := 'BB')), V.Target.Graphical, '255 UTF-8 bytes' ); | Host. CLR tooltip target and content preflight. |
| Tooltip.135 | Window.SetReducedMotion(true); Step(Session); | The tooltip toolbar must contain Bold, Italic and Align left. | Linux [TooltipDelayShortcutAndHandoff](../behavior/surfaces.fpas) checks the toolbar, cold delay, shortcut, warm handoff and activation. |
| Tooltip.143 | Step(Session); | A cold tooltip must wait after pointer entry. | Linux [TooltipDelayShortcutAndHandoff](../behavior/surfaces.fpas) checks the toolbar, cold delay, shortcut, warm handoff and activation. |
| Tooltip.149 | Step(Session); | A cold tooltip must open above its anchor while the host is idle. | Partial [TooltipDelayShortcutAndHandoff](../behavior/surfaces.fpas) checks the deadline and placement above Bold with simulated time. OS idle wake is separate. |
| Tooltip.160 | Step(Session); | Omit the empty shortcut. | Linux [TooltipDelayShortcutAndHandoff](../behavior/surfaces.fpas) checks the toolbar, cold delay, shortcut, warm handoff and activation. |
| Tooltip.164 | Step(Session); | A nearby tooltip must open on warm handoff. | Linux [TooltipDelayShortcutAndHandoff](../behavior/surfaces.fpas) checks the toolbar, cold delay, shortcut, warm handoff and activation. |
| Tooltip.172 | Step(Session); | Pressing the anchor must dismiss its hint. | Partial [TooltipDelayShortcutAndHandoff](../behavior/surfaces.fpas) checks normal activation. It does not time the fade after pressing. |
| Tooltip.177 | Step(Session); Step(Session); | The icon button must still deliver its normal activation. | Linux [TooltipDelayShortcutAndHandoff](../behavior/surfaces.fpas) checks the toolbar, cold delay, shortcut, warm handoff and activation. |

## [TourContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TourContract.fpas)

Overlay → ShowOverlay or CloseOverlay. Checks: 18. [Native checks and limits](phase-4.md#interaction).

Routines by line — CountFormats:14 Tour:15 Selection:22 Reject:30 Verify:67 Reject:68 View:79

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Tour.35 | — | countFormat | Host. CLR template, node and target validation. |
| Tour.39 | — | Invalid count format passed view preflight. | Host. CLR template, node and target validation. |
| Tour.55 | — | Reject(Tour(Format, Current), 'tour-format'); | Host. CLR template, node and target validation. |
| Tour.59 | — | Reject(Selection(Format, Count), 'selection-format'); | Host. CLR template, node and target validation. |
| Tour.63 | — | Reject(Selection('%d %d', 0), 'selection-format'); | Host. CLR template, node and target validation. |
| Tour.73 | — | A.Check(Error.Message.Contains(Reason), Error.Message); | Host. CLR template, node and target validation. |
| Tour.77 | — | Invalid tour was accepted. | Host. CLR template, node and target validation. |
| Tour.90 | — | Reject(View(Steps, -1, Settings), V.Target.Terminal, 'Graphical'); | Host. CLR template, node and target validation. |
| Tour.91 | — | Reject(View(Steps, 0, Settings), V.Target.Portable, 'Graphical'); | Host. CLR template, node and target validation. |
| Tour.92 | — | Reject(View(&#91;&#93;, -1, Settings), V.Target.Graphical, 'needs steps'); | Host. CLR template, node and target validation. |
| Tour.93 | — | Reject(View(Steps, -2, Settings), V.Target.Graphical, 'selected step'); | Host. CLR template, node and target validation. |
| Tour.94 | — | Reject(View(Steps, 1, Settings), V.Target.Graphical, 'selected step'); | Host. CLR template, node and target validation. |
| Tour.95 | — | Reject( View(&#91;new T.Step(Title := 'x' + Sys.Char.MinValue)&#93;, 0, Settings), V.Target.Graphical, 'zero' ); | Host. CLR template, node and target validation. |
| Tour.100 | — | Reject( View(&#91;new T.Step(Body := 'x' + Sys.Char.MinValue)&#93;, 0, Settings), V.Target.Graphical, 'zero' ); | Host. CLR template, node and target validation. |
| Tour.105 | — | Reject( View(&#91;new T.Step(Target := 'x' + Sys.Char.MinValue)&#93;, 0, Settings), V.Target.Graphical, 'zero' ); | Host. CLR template, node and target validation. |
| Tour.110 | — | Reject( View(&#91;new T.Step(Position := cast 255 as M.Placement)&#93;, 0, Settings), V.Target.Graphical, 'placement' ); | Host. CLR template, node and target validation. |
| Tour.116 | — | Reject(View(Steps, 0, new T.Options(Width := Value)), V.Target.Graphical, 'finite'); | Host. CLR template, node and target validation. |
| Tour.117 | — | Reject(View(Steps, 0, new T.Options(Padding := Value)), V.Target.Graphical, 'finite'); | Host. CLR template, node and target validation. |

## [TreeTableMenuContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TreeTableMenuContract.fpas)

Grid → GridChanged and Data → DataChanged. Checks: 12. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — Check:16 Control:23 Verify:38 Update:39 Inject:48 Step:63 Open:67 Key:87

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| TreeTableMenu.19 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helper. |
| TreeTableMenu.31 | — | raise new Sys.InvalidOperationException('Missing tree-table menu control: ' + Id); | Harness. Failure helper. |
| TreeTableMenu.65 | — | The tree-table menu frame closed. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.70 | — | The tree row must be visible. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.82 | Step(Session); Step(Session); Step(Session); | A right click on a row must open its menu. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.114 | Step(Session); Step(Session); Window.SetReducedMotion(true); Step(Session); | The menu must start closed. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.117 | — | The menu must show the entries built for the node under the pointer. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.122 | — | A right click outside the selection must select the row. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.127 | Key(Session, 10); Key(Session, 10); Key(Session, 2); | Choosing Collapse must dispatch the node message once and close. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.133 | Key(Session, 65, 1); | Shift+F10 must open the menu for the cursor row. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.139 | Key(Session, 3); | Escape must close the menu without a command. | Product. Native tree has no per-row context menu. |
| TreeTableMenu.147 | Key(Session, 10); Key(Session, 2); | Open must dispatch for the node the menu was opened for. | Product. Native tree has no per-row context menu. |
