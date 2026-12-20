# Fixture checks 6 — 90

See the [reading guide](README.md).

## [TreemapContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TreemapContract.fpas)

Figures → ChartsChanged. Checks: 6. [Native checks and limits](phase-4.md#editing-and-movement).

Routines by line — View:25 Verify:44 Update:45 Inject:60 Bounds:69 Step:80 Click:85

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| Treemap.77 | — | raise new Sys.InvalidOperationException('Missing treemap bounds: ' + Id); | Harness. Failure helper. |
| Treemap.82 | — | Treemap session closed. | Host. Standalone treemap callback fixture. |
| Treemap.109 | Step(Session); Step(Session); Step(Session); Step(Session); | The requested renderer fell back. | Host. Standalone treemap callback fixture. |
| Treemap.125 | Window.SetReducedMotion(true); Step(Session); Step(Session); Click(Session, 'inspect'); | Activation without selection was lost. | Host. Standalone treemap callback fixture. |
| Treemap.131 | Click(Session, 'select'); | Selection must reach Update before activation. | Host. Standalone treemap callback fixture. |
| Treemap.136 | Click(Session, 'select'); | Activation must report the clicked index when selection toggles off. | Host. Standalone treemap callback fixture. |

## [TypewriterObservationContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/TypewriterObservationContract.fpas)

Feedback → Feedback and Motion → Motion. Checks: 13. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — Check:20 Lifetime:27 View:28 Verify:67 Completed:68 Draw:74

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| TypewriterObservation.23 | — | raise new Sys.InvalidOperationException(Reason); | Harness. Failure helper. |
| TypewriterObservation.53 | Window.SetReducedMotion(true); | The initial typewriter must complete once. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.54 | — | Applying completion must not notify again. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.56 | discard Session.Post(false); | Removal must not notify. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.58 | discard Session.Post(true); | Reappearing with the same revision must complete again. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.95 | — | The typewriter observation window closed. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.108 | Window.SetReducedMotion(false); | An unfinished animation must not complete. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.110 | Window.SetReducedMotion(true); | A cached resize must not invoke the completion factory. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.114 | — | The next covered owner frame must deliver completion consumed by a cached resize. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.118 | — | A completed revision must notify once. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.122 | — | A replay revision must complete independently. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.126 | — | Replacement text must complete independently. | Host. CLR completion callback and cached paint state. |
| TypewriterObservation.130 | — | Closing painting must not invoke the completion factory. | Host. CLR completion callback and cached paint state. |

## [ValidationBoundaryContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/ValidationBoundaryContract.fpas)

Public host and widget validation. Checks: 43. [Native checks and limits](phase-4.md#window-and-boundary).

Routines by line — Reject:32 GraphicalStyles:47 IconColors:60 Timeline:76 FinalTimelineDay:84 ChartData:91 Chart:122 RankedAndScaledCharts:131 CandleSeries:180 HeatAndPartToWholeCharts:216 FilterIdentities:276 Verify:292

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| ValidationBoundary.38 | — | raise new Sys.InvalidOperationException('Unexpected preflight failure: ' + Error.Message); | Harness. Rejection helpers. |
| ValidationBoundary.44 | — | raise new Sys.InvalidOperationException('Expected preflight rejection: ' + Reason); | Harness. Rejection helpers. |
| ValidationBoundary.55 | — | Reject(Node, Profile, 'Graphical'); | Host. CLR cached target or presentation validation. |
| ValidationBoundary.66 | — | Reject( Icons.Icon of int( Glyphs.FileText, Color := new G.Color(0, 0, 0, 0), ThemeColor := Themes.ColorToken.Accent ), V.Target.Graphical, 'one explicit color' ); | Host. CLR cached target or presentation validation. |
| ValidationBoundary.88 | — | Reject(Timeline(new Sys.DateOnly(9999, 12, 31), 2), V.Target.Graphical, 'day range'); | Host. CLR cached target or presentation validation. |
| ValidationBoundary.103 | — | Reject(Sk.Sankey of int('flow', Nodes, &#91;Edge&#93;), V.Target.Graphical, 'different valid'); | Host. CLR cached target or presentation validation. |
| ValidationBoundary.106 | — | Reject( (E.Element of int).RadarChart('radar', &#91;&#93;, &#91;'x', 'y'&#93;, new Radar.Options(), null), V.Target.Graphical, 'at least three axes' ); | Host. CLR cached target or presentation validation. |
| ValidationBoundary.112 | — | Reject( Radar.RadarChart of int('radar', &#91;Valid, new Charts.Series('short', &#91;1.0F, 2.0F&#93;)&#93;, Axes), V.Target.Graphical, 'axis count' ); | Host. CLR cached target or presentation validation. |
| ValidationBoundary.116 | — | Reject( Radar.RadarChart of int('radar', &#91;new Charts.Series('invalid', &#91;0.0F, float.NaN, 1.0F&#93;)&#93;, Axes), V.Target.Graphical, 'finite visualization sample' ); | Host. CLR cached target or presentation validation. |
| ValidationBoundary.127 | — | Reject(Node, V.Target.Graphical, Error); | Host. CLR cached target or presentation validation. |
| ValidationBoundary.134 | — | Chart(Bars.BarList of int('bars', &#91;Item&#93;)); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.135 | — | Chart(Bars.BarList of int('bars', &#91;Item, Item&#93;), 'unique'); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.136 | — | Chart(Bars.BarList of int('bars', &#91;&#93;, new Bars.Options(MaximumRows := -1)), 'row limit'); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.137 | — | Chart(Rings.ActivityRings of int('rings', &#91;Item, Item, Item, Item, Item, Item, Item, Item&#93;)); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.138 | — | Chart( Rings.ActivityRings of int('rings', &#91;Item, Item, Item, Item, Item, Item, Item, Item, Item&#93;), 'eight' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.143 | — | Chart(Scatter.ScatterChart of int('scatter', &#91;new Scatter.Series('a', &#91;Point&#93;, &#91;0.0F&#93;)&#93;)); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.144 | — | Chart( Scatter.ScatterChart of int('scatter', &#91;new Scatter.Series('a', &#91;Point&#93;, &#91;0.0F, 1.0F&#93;)&#93;), 'match' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.148 | — | Chart( Scatter.ScatterChart of int( 'scatter', &#91;new Scatter.Series('a', &#91;new Scatter.Point(float.NaN, 0.0F)&#93;)&#93; ), 'finite' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.156 | — | Chart( Gauges.RadialGauge of int( 'dial', 1.0F, 0.0F, 1.0F, new Gauges.Options(Sweep := 300.0F, Bands := &#91;Band&#93;) ) ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.165 | — | Chart(Gauges.RadialGauge of int('dial', 1.0F, -float.MaxValue, float.MaxValue), 'finite radial'); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.166 | — | Chart( Gauges.RadialGauge of int('dial', 1.0F, 0.0F, 1.0F, new Gauges.Options(Sweep := 301.0F)), 'sweep' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.170 | — | Chart( Gauges.RadialGauge of int('dial', 1.0F, 0.0F, 1.0F, new Gauges.Options(Target := float.NaN)), 'target' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.174 | — | Chart( Gauges.RadialGauge of int('dial', 1.0F, 0.0F, 1.0F, new Gauges.Options(Bands := &#91;Band, Band&#93;)), 'thresholds' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.184 | — | Chart( Candles.Candlestick of int( 'c', &#91;Period&#93;, new Candles.Options(Labels := &#91;'day'&#93;, Overlays := &#91;Gap&#93;) ) ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.191 | — | Chart(Candles.Candlestick of int('c', &#91;new Candles.Candle(2.0F, 1.0F, 1.0F, 1.0F)&#93;), 'OHLC'); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.192 | — | Chart( Candles.Candlestick of int('c', &#91;Period&#93;, new Candles.Options(Labels := &#91;'a', 'b'&#93;)), 'labels' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.196 | — | Chart( Candles.Candlestick of int( 'c', &#91;Period&#93;, new Candles.Options(Overlays := &#91;Gap, Gap, Gap, Gap, Gap&#93;) ), 'four' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.204 | — | Chart(Candles.Candlestick of int('c', &#91;&#93;, new Candles.Options(Overlays := &#91;Gap&#93;)), 'outgrow'); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.205 | — | Chart( Candles.Candlestick of int( 'c', &#91;Period&#93;, new Candles.Options( Overlays := &#91; new Charts.Series('unbounded', &#91;float.PositiveInfinity&#93;) &#93; ) ), 'NaN gaps' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.218 | — | Chart( Heat.Heatmap of int( 'heat', &#91;-1.0F&#93;, 1, 1, new Heat.Options(Range := new Charts.ValueRange(-1.0F, 0.0F)) ) ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.227 | — | Chart(Heat.Heatmap of int('heat', &#91;&#93;, int.MaxValue, int.MaxValue), 'rows times columns'); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.228 | — | Chart( Heat.Heatmap of int('heat', &#91;0.0F&#93;, 1, 1, new Heat.Options(RowLabels := &#91;'a', 'b'&#93;)), 'match' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.232 | — | Chart( Heat.Heatmap of int( 'heat', &#91;0.0F&#93;, 1, 1, new Heat.Options(Range := new Charts.ValueRange(0.0F, 0.0F)) ), 'increasing' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.242 | — | Chart(CalendarHeat.CalendarHeatmap of int('days', Sys.DateOnly.MaxValue, &#91;1.0F&#93;)); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.243 | — | Chart( CalendarHeat.CalendarHeatmap of int('days', Sys.DateOnly.MaxValue, &#91;1.0F, 1.0F&#93;), 'dates exceed' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.251 | — | Chart( Trees.Treemap of int( 'tree', Items, Selected := 1, OnSelect := function(Index: int): int => Index ) ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.259 | — | Chart(Trees.Treemap of int('tree', Items, Selected := 0), 'callback'); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.260 | — | Chart(Funnels.Funnel of int('funnel', Items)); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.261 | — | Chart(Splits.SplitBar of int('split', Items)); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.262 | — | Chart(Waffles.Waffle of int('waffle', Items, new Waffles.Options(Rows := 1, Columns := 60))); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.263 | — | Chart( Waffles.Waffle of int('waffle', Items, new Waffles.Options(Columns := 61)), 'one through 60' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.267 | — | Chart( Splits.SplitBar of int( 'split', &#91;new Charts.Item('a', float.MaxValue), new Charts.Item('b', float.MaxValue)&#93; ), 'finite' ); | Host. CLR chart constructor and invalid series contracts. |
| ValidationBoundary.284 | — | Reject( E.Column of int(Bar, Buttons.Button of int(Id, 'Duplicate', 0)), V.Target.Graphical, 'Duplicate ID ' + Id ); | Host. CLR chart constructor and invalid series contracts. |

## [VoiceAiContract.fpas](https://github.com/tobiasbick/functional-pascal/blob/3a9e43eb64a25cb654c884470c2264143f1611c7/tests/Fixtures/gui-host/VoiceAiContract.fpas)

Voice → Voice and Conversation → Conversation. Checks: 28. [Native checks and limits](phase-4.md#timers-media-and-display).

Routines by line — CheckRecordingLimit:23 Run:44 Update:45 Inject:52 Step:72 Click:79 Press:92 CheckVoice:99 CheckAi:140 Verify:244

| ID | Input cues in source order | Source assertion or failure condition | Status |
| --- | --- | --- | --- |
| VoiceAi.32 | — | The recorder must retain its first thirty seconds after a long clock step. | Linux [VoiceKeepsTheIncomingNoteAndSevenRecentTakes](../voice.fpas). Retain the first 600 and last 240 samples respectively. |
| VoiceAi.38 | — | The call timeline must keep only its latest twelve seconds. | Linux [VoiceKeepsTheIncomingNoteAndSevenRecentTakes](../voice.fpas). Retain the first 600 and last 240 samples respectively. |
| VoiceAi.75 | — | The gallery closed. | Linux [Clip](../support/media.fpas). Require usable frame. |
| VoiceAi.82 | — | A.Check(Bounds.Width > 0.0F and Bounds.Height > 0.0F, 'Missing native bounds for ' + Id); | Linux [Clip](../support/media.fpas). Require usable frame. |
| VoiceAi.102 | Click(Session, 'voice-note-0/play'); | Play did not start the note. | Partial [Verify](../reference/voicepage.fpas). Direct voice replay. |
| VoiceAi.104 | Click(Session, 'voice-note-0/speed'); | Speed did not advance to 1.5×. | Partial [Verify](../reference/voicepage.fpas). Direct voice replay. |
| VoiceAi.106 | Click(Session, 'voice-note-0/seek', 0.75F); | The note did not seek. | Partial [Verify](../reference/voicepage.fpas). Direct voice replay. |
| VoiceAi.110 | Click(Session, 'voice-clip', 0.6F); Press(Session, 8); | Clip click and Right must seek. | Partial [Clip](../support/media.fpas). Pointer seek to halfway without a Right key step. |
| VoiceAi.115 | Click(Session, 'voice-composer/record'); | Record did not enter recorder mode. | Partial [Verify](../reference/voicepage.fpas). Direct voice replay. |
| VoiceAi.118 | A.Send(Session, G.Msg.Voice(VoicePage.Msg.Tick(0.25F))); Press(Session, 3); | Escape did not discard the take. | Partial [VoiceKeepsTheIncomingNoteAndSevenRecentTakes](../voice.fpas). Cancel message without keyboard input. |
| VoiceAi.125 | Click(Session, 'voice-composer/record'); A.Send(Session, G.Msg.Voice(VoicePage.Msg.Tick(0.25F))); Click(Session, 'voice-composer/send'); | Sending a take did not add a resampled voice note. | Partial [Verify](../reference/voicepage.fpas). Direct voice replay. |
| VoiceAi.133 | Click(Session, 'voice-call/mute'); | Mute did not update the microphone state. | Partial [Verify](../reference/voicepage.fpas). Direct voice replay. |
| VoiceAi.135 | Click(Session, 'voice-call/end'); | End did not reset the timeline. | Partial [Verify](../reference/voicepage.fpas). Direct voice replay. |
| VoiceAi.137 | Click(Session, 'voice-orb'); | The legacy orb did not activate. | Product. The native [Voice page](../../src/pages/voice/view.fpas) has no legacy listening orb. |
| VoiceAi.143 | Click(Session, 'ai-reasoning/toggle'); | Reasoning did not open. | Linux [ReasoningAndToolPayload](../behavior/details.fpas) opens the reasoning summary and verifies that web_search reveals Input and Output. The custom-painted code is not inspected. |
| VoiceAi.145 | Click(Session, 'ai-search/toggle'); | Tool payload did not open. | Linux [ReasoningAndToolPayload](../behavior/details.fpas) opens the reasoning summary and verifies that web_search reveals Input and Output. The custom-painted code is not inspected. |
| VoiceAi.149 | Click(Session, 'ai-search/toggle'); Click(Session, 'ai-reasoning/toggle'); Click(Session, 'ai-suggestions/0'); | The suggestion did not seed the draft. | Partial [Verify](../reference/aiinput.fpas). Direct composer and stop replay. |
| VoiceAi.155 | Click(Session, 'ai-composer/editor'); Press(Session, 2, 1); | Shift+Enter did not add a line. | Partial [Verify](../reference/aiinput.fpas). Direct composer and stop replay. |
| VoiceAi.161 | Input := 'é'; Step(Session); | The composer lost UTF-8 input. | Partial [Verify](../reference/aiinput.fpas). Direct composer and stop replay. |
| VoiceAi.163 | Press(Session, 2); | Enter did not send the draft. | Partial [Verify](../reference/aiinput.fpas). Direct composer and stop replay. |
| VoiceAi.164 | — | The busy agent status is missing. | Partial [Verify](../reference/aiinput.fpas). Direct composer and stop replay. |
| VoiceAi.166 | Click(Session, 'ai-composer/send'); | Stop did not clear the busy state. | Partial [Verify](../reference/aiinput.fpas). Direct composer and stop replay. |
| VoiceAi.168 | Click(Session, 'ai-response/up'); | The response vote was not recorded. | Partial [Verify](../reference/aiinput.fpas). Direct composer and stop replay. |
| VoiceAi.170 | Click(Session, 'ai-response/regenerate'); | Regenerate did not start a response. | Partial [Verify](../reference/aiinput.fpas). Direct composer and stop replay. |
| VoiceAi.175 | Click(Session, 'ai-model'); Press(Session, 10); Press(Session, 10); Press(Session, 2); | The native model picker did not commit a keyboard selection. | Partial [Activate](../support/menus.fpas). Native model selection. |
| VoiceAi.186 | — | Regenerate restarted an active response. | Linux [Conversation](../support/media.fpas). Regeneration retains the active elapsed time. |
| VoiceAi.193 | — | The AI response did not finish away from its page. | Product. Native response time advances on visible widget ticks only. |
| VoiceAi.216 | — | The requested renderer fell back. | Host. Renderer selection. |
