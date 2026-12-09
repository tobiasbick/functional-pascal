# Verification coverage

This map identifies tests to read or select for a behavior. It describes checked
contracts, not support for every .NET signature or deferred language feature.
Commands and configuration selection belong in the
[development workflow](../docs/build/development.md).

## Test harness

[Directory.Build.targets](Directory.Build.targets) includes the shared C#
helpers and records the reference-assembly directory from the resolved
`System.Runtime` reference. `TestEnvironment` reads that metadata so direct
compiler probes use the same framework as the test build.

`TemporaryDirectory` gives each test an isolated scratch directory. By default,
the directories are in a shared `fpas tests` folder in the system temp
directory. That folder holds a copy of the repository's `global.json`, so
`dotnet` in a test project uses the .NET 10 SDK and not the newest installed
SDK. FPAS does not support the .NET 11 SDK yet; see the
[.NET 11 gap](../docs/future/dotnet11-debugger-gap.md). A test that writes its
own `global.json` overrides the shared copy.

`ProcessRunner` captures the streams and exit status of bounded subprocess
tests. `AssemblyInspection` and `FileHash` let tests examine emitted metadata
and compare output bytes independently of the command's report.

## Toolchain environment

EnvironmentCommandTests owns the [environment inspection](../docs/pascal/tools/environment.md)
CLI contract: actual SDK selection, package/cache identity and bounds, unavailable
components, argument JSON, external version probes and owned interruption.

## Measurements and diagnostic artifacts

CLI-facing acceptance is owned by DiagnosticsWorkflowTests (profile/dump
commands and collector cleanup), TracepointCliTests (detached repeated values
and hit limits), TerminalWorkflowTests (real native PTY/ConPTY input, Unicode,
resize, natural exit and descendant reaping), ReportSchemaTests (independent
validation of actual report bytes) and MaintenanceTests (SDK restore/clean).
TestingPlatformTests owns FPAS MTP execution, native JSON identities, TRX,
filter/extension transport and timeout reaping. FrameworkExtensionTests covers
imported custom data providers and actual Code Coverage output;
ExternalAdapterTests verifies an external native adapter against a real FPAS
method, including a no-adapter negative control.

Profiling.DiagnosticsWorkflowTests is the primary owner of the
[measurement](../docs/pascal/tools/benchmarks.md) and
[diagnostic](../docs/pascal/tools/diagnostic-workflows.md) application workflows.
It builds the checked-in FPAS sources through a newly packaged SDK and drives the
manifest-pinned Microsoft tools. Independent arithmetic expectations verify the
CPU/allocation results. Sample counts, fresh-file ownership, rejected child
output and deadline/reaping checks protect the timing boundary and failure path.
Actual nettrace decoding checks GC starts and allocation ticks; topN resolves the
FPAS CPU kernel and counter CSVs contain positive allocation/collection metrics.
Heap dump analysis recovers managed frames and the held exception after target
exit; the original portable-PDB stack includes source lines. Native Windows/WSL
Debug/Release acceptance runs the same contracts without platform skips.

## Native GUI

The [upstream reference crops](Fixtures/gui-gallery-reference/README.md) check position, control shape and color on eight gallery pages. The [planning interaction contract](Fixtures/gui-host/PlanningInteractionContract.fpas) drives month and week calendars, Gantt and a reordered tree table through FPAS messages. The [preflight contract](Fixtures/gui-host/ValidationBoundaryContract.fpas) checks chart dimensions, Sankey and treemap indices, candle overlays, finite samples, and bounded scales before rendering. The [image contract](Fixtures/gui-host/DrawingResourcesContract.fpas) checks invalid regions and chained RGBA updates. The [canvas tests](Fpas.Ui.Gui.Cui.Tests/Display/CuiCanvasInputTests.cs) exercise recovery from input callback failures and X11 window focus.

`GuiHostTests` builds the real GUI gallery with a fresh SDK and runs the
gallery contract under software and OpenGL. It checks the desktop sidebar,
the drawer at 740 logical points, and modal sheet focus. The
[Buttons contract](Fixtures/gui-host/ButtonsContract.fpas) drives loading,
reset, passive actions, both segmented controls and hold confirmation.
Native keyboard input drives
the split button's main action, menu highlight, selection, Escape and focus
return. The Actions page also exercises both toggle group modes, including
single-step arrow focus, model rejection and repeated activation of the
selected alignment. The morphing examples check two-step confirmation and
the automatic Busy, Saved and Idle transitions through native keyboard
input. The theme previews share one row at desktop width and update the
same application appearance as the header selector.
The reaction pills check pointer and keyboard proposals for the active flag and
count. The account menu checks native pointer and keyboard selection, Escape,
focus return and popup retirement on navigation. The contract captures the
Actions page with the account menu closed and open.
The extended Actions and Pickers contract checks mouse dragging, horizontal
wheel reveal, speed dial selection and focus return, and searchable
multi-selection. It captures the original examples at rest and while open
or revealed. The Windows native swipe test exercises `WM_MOUSEHWHEEL` through
CUI's window procedure inside a vertically scrollable view.
The Selection page checks native checkbox, switch and radio input, the
graphical preflight boundary and the two-column and stacked layouts. It also
checks pointer and keyboard selection in the radio cards, stepped slider
input, preservation of a model value between steps, and pointer and keyboard
adjustment of both range endpoints. The last section checks chip wrapping,
independent pointer and keyboard toggles, and selecting and clearing a rating.
Data display checks that clicking a table header moves the selected record
in both sort directions while its stable row ID remains selected.
Navigation checks independent tab selections, ancestor activation and the informational final
breadcrumb, keyboard page selection, page boundaries and the compact pager.
It also exercises Back, Next and Finish around the read-only stepper. The
contract captures the Buttons, Selection, Navigation and Actions pages, the
compact Navigation layout, the open split menu and the saved status feedback.
The Overlays contract captures the native toast stack and checks hover
expansion, exactly-once Undo, dismissal and expiry in an idle event loop.
Navigation exercises the breadcrumb and Finish toast commands.
The Tooltips toolbar checks graphical preflight, delayed hover in the idle
event loop, immediate handoff to a neighboring icon, and dismissal without
interfering with button activation. The capture shows the native shortcut keys.
The Filters example checks placement, keyboard activation, Escape, outside
dismissal and retained values after reopening. Disclosure checks that Enter
opens the question without confirming, Cancel and Escape close it, and the
affirmative button dispatches once. Both open popovers are captured.
The Inputs and Smart inputs pages cover native Unicode editing, undo, model
replacement, validation text, affixes and password masking in snapshots.
The same host contract checks UTF-8 capacity, edit-before-submit ordering,
the clear action, read-only editing and the disabled password reveal button.
The complete Text fields card is captured at desktop and compact widths.
The gallery checks Search's native clear action and focus restoration, LF
insertion and visual-line movement in About, and wheel routing between the
text area and its viewport. Enter in Search and Ctrl+Enter in the text area
submit the edited values with their affixes excluded.
The next Inputs card checks committing Unicode tags, keyboard and pointer
removal, and filtering and completing verification codes. Edits in either
password field update the validation and strength meter. Both password values
stay redacted in snapshots. The workspace form reflects name and email edits
from Inputs.
The native tag input boundary test covers a comma-delimited event that
would otherwise exceed the configured count.
Pickers exercises country selection by mouse and keyboard, language filtering
and focus return, numeric step buttons and Shift+Up, bounds, invalid input,
and replacement of a focused numeric draft.
The Inputs date contract checks the Due date cell, day selection,
a cleared selection, month navigation across
a year boundary, and popup dismissal and focus return. Captures cover the
closed field, open popup and visible keyboard focus.
The color and emoji gallery contract checks brand presets, hue edits after
a model update, alpha preservation and focus return. Smart inputs exercises
group navigation, tone selection, keyboard search and insertion of a full
emoji sequence, and verifies that recent emoji and tone persist on reopening.
The Windows captures include both closed and open pickers and the color
field's keyboard focus.
The date range contract exercises native presets, month browsing, selection
across the year boundary, and shared partial ranges across the picker and
inline calendar. It checks Escape and focus return and captures the section
at rest and with each popup open.
The time picker contract exercises minute steps, AM/PM, Escape and focus
return. The same Pickers session verifies wheel keyboard wrapping, scroll
and drag input, plus the dial's hour-to-minute transition and keyboard
selection of the hour mode. It captures the page and both time popups.
The focused-wheel capture checks that the focus ring leaves the selected
month visible.
The completed Pickers page checks both ruler wheel axes, tape dragging,
Shift+arrow, and the price range's pointer and keyboard endpoints. It
captures the original sections at rest, with the ruler focused and after
a price adjustment. The native ruler boundary test checks that the displayed
value stays within bounds when the maximum falls between ticks.
The @jonas section checks the native hover delay, movement onto the card,
dismissal by leaving or Escape, and keyboard and pointer link activation.
The gallery captures the card at rest, open and with keyboard focus on the link.
The native avatar test checks that a Unicode image path replaces initials and
that clearing the path restores them.
Overview and Feedback verify native grid row sizing and responsive reflow.
Feedback checks Around justification for the Goals rings, badges, the avatar
group, and the Empty state action and resulting toast. Captures include
wide and narrow layouts and dark Feedback.
The gallery drives the workspace form, the shared project deletion dialog from
Buttons and Overlays, the three Notifications switches and Disclosure's timed
Undo. It checks that the form and switches share values with other pages,
exercises cancel, confirm and Undo, and captures the native examples.
Reader verifies a pointer jump to Install, the active entry changing to With
CMake after wheel input, and a keyboard jump back to Install. It checks
that the outer page stays in place and samples the painted rail marker in the
Software and OpenGL captures.
Disclosure verifies banner activation, dismissal and reopening, live countdown
updates, checklist completion by keyboard and action buttons, and the original
examples in both renderers. The focused capture checks that the completed
circle retains its check when CUI adds the keyboard focus ring.
Capture checks the original layout and the drawn and cleared signature in
both native renderers. The native snapshot test checks detached points and
stroke boundaries. Windows tests post shell drops, check filtered paths and
avatar replacement with a Unicode filename, and select and cancel in the
owner window's real file dialog.
Audio checks the original synth and mixer values, the logarithmic cutoff reset,
pan dragging, focused fader wheel and keyboard input, and the lifetime of the
demo signal across navigation. The gallery captures both card layouts.
The native clip test checks the latched indicator and its click-to-clear event.
Edit profile checks centered dialog geometry, right-aligned footer spacing,
focus return, consecutive Escape presses from a text field, Cancel, close,
scrim dismissal and the Save changes toast. The dialog options case checks a
narrow viewport, persistent dismissal and initial focus without a close button.
`ModalCompositionContract` checks nested modal ownership, focus, Escape and
background admission through composed containers, including hidden/disabled
Veil, Kanban and NodeEditor bodies. `ModalPreflightContract` checks Reasoning
and realized virtual/grid content restrictions without defeating virtualization.
`TypewriterObservationContract` checks completion across cached repaint,
covered/closing frames, replay, replacement and removal. `TourContract` checks
count-format preflight. `CanvasBarsContract` includes displaced-node Fit bounds
and runs `BoardContract` with both renderers. `BoardContract` checks selection
reports, edits, context menus, dragging, connection drops, zoom and Start over.
The CUI reference crop checks the trip board's secondary text.
`TitleBarContract` checks the two App chrome segments and their tool messages
at both gallery widths. `DesktopChromeContract` checks the docked scene tree
through its control identity when the native panel closes and reopens.
`CuiVeilScopeTests` checks nested covered/revealed bodies and sibling focus after
their native scopes close, under both renderers.

`GuiPublishingTests` uses the same gallery contract from a package-only
consumer. It checks all five delivery modes, the bundled or transitive CUI
assets, extraction for single-file, and static linking for Native AOT. The
Linux X11 case sends native pointer, resize, Escape and window-close events
to the gallery. Run GUI tests under Xvfb on headless Linux. Window tests skip
on Linux without `DISPLAY`.

The desktop commands contract checks that explicit focus, initial dialog focus
and focus restoration survive frames with pending host results. The real desktop
example also checks saved appearance, accent and split on the first frame,
defaults for invalid settings, edits made during a save and visible write errors.
It releases timed worker replies on the idle native host and checks the visible
progress, cancellation of a held tick, restart, completion and failure feedback.

The native suite also checks renderer and frame ownership, capture, weighted
layout, scroll offsets, and native wakeup. The link-and-render test drives
the copy button against a local clipboard callback, including repeated
activation, confirmation expiry and retained focus. It also checks the native
split button's distinct focus stops, menu selection and disabled input. The Win32 resize test
checks live-resize callback registration and detachment. The toggle group
binding checks literal captions and the 32nd selection flag.

`FpasProjectTests` exercises project-reference delivery, native asset and
notice copying, execution from a separate directory, and package publishing
and signing. The probe presents a button through both renderers.

## Terminal UI

`TuiGalleryTests` checks the two rounded panels, the sidebar’s live examples
and keyboard scrolling at 80 × 25. It follows the shared profile through Overview,
Inputs and Edit profile, checks both text-field layouts and exercises the button
states, workspace and notification checkboxes, shared preferences across Selection and both overlays, deletion confirmation, focus and resize. It verifies
the progress values, compact sortable table and editor status actions,
along with theme switching and Ctrl+Q.
It clears the project search and checks focus return, edits and steps the Seats
field through invalid input and bounds, and dismisses the storage alert across
resize and page navigation.
It also exercises both segmented controls with keyboard selection and one tab
stop per group. The shared terminal contract checks segment allocation and
rejects GUI toggle groups in the terminal profile.
The rendering contract checks spinner ink and stable headless frames, and
sparkline normalization, empty and flat series, and fixed-width plots on one row.
The terminal expandable card contract checks keyboard and pointer toggles, hidden and disabled content, and focus restoration when an offscreen header needs to be revealed. The gallery checks the shared Security example.
The dropdown contract checks scoped input, disabled commands, keyboard selection, pointer dismissal, empty menus, constrained placement and focus across a confirmation dialog. The gallery verifies the shared Options commands.
The terminal text area contract checks word wrapping, caret movement, model-declined edits, paste normalization, Unicode limits, read-only fields, height and scroll handoff. The gallery checks editing the shared About description.
The terminal tabs contract checks one focus stop per strip, keyboard and pointer selection, model-declined changes, disabled strips, full-width pills and focus across both scroll axes. The gallery checks that the shared Navigation examples respond to input on wide and narrow terminals.
The terminal select contract checks filtered original indices, focus return, pointer dismissal, disabled controls, Unicode backspace, constrained viewports and removing the open trigger. The gallery checks the shared Country and Language examples in wide and stacked layouts.
The radio-group contract covers one tab stop per group, wrapping past disabled options, pointer selection, model-declined changes and focus across a scroll boundary. The gallery also checks that the save-frequency selection survives page navigation.
The terminal selection-list contract checks validation, one tab stop, rejected selection proposals, keyboard and pointer selection, scrolling, and Enter activation. The gallery checks the original CUI list's initial selection, details, and activation independently of later selection changes.

The [terminal filter-bar contract](Fixtures/tui/FilterBar.fpas) checks the UTF-8 search capacity, reserved IDs, keyboard and pointer selection, focus return, disabled controls and clearing all criteria.

The [terminal multi-select contract](Fixtures/tui/MultiSelect.fpas) checks search and unfiltered IDs, independent toggles, bulk changes, focus return, and width-aware selection summaries.
The [terminal file picker contract](Fixtures/tui/FilePicker.fpas) checks modal input and focus return, directory traversal, filters and unreadable folders, save-name editing after resize, folder selection, and local and custom listing sources.

The [terminal pagination contract](Fixtures/tui/Pagination.fpas) checks numbered and compact layout, page proposals, boundary buttons, focus after resize or disabling, and scrolling a pager into view.

The [terminal breadcrumb contract](Fixtures/tui/Breadcrumb.fpas) checks ancestor activation, passive current captions, overflow keyboard input, focus through resize and card collapse, and narrow and scrolled layouts.
The [terminal widgets contract](Fixtures/tui/TerminalWidgets.fpas) checks appending while following and reading older log messages, palette filtering and focus return, tree expansion and file activation, and keyboard panning of wide tables. The text field and area contracts also check selection and replacing text.
The gallery DAP test sends the same shortcuts through the private terminal
and checks that resizing and changing themes produce the expected frames.

The terminal CUI fixture checks the four sheet edges, pinned header, button
options and focus, shared theme colors, and cell allocation. It also checks
that graphical-only actions and dividers pass graphical preflight and are
rejected by the portable and terminal profiles. `TerminalBoundaryTests` builds it without GUI
assets and checks the generated assembly references.

`HeadlessTuiTests` checks frame updates, bounded input, cached views and
modified arrow shortcuts alongside plain-arrow focus navigation. Effect
coverage includes completion, cancellation and cleanup, and checks that a host
request which closes a session skips subsequent commands. `TerminalModeTests` checks
restoration of native terminal modes after exit and output failure.
The text-field fixture checks grapheme editing, horizontal scrolling, pointer
placement, bounded single-line paste, read-only and disabled fields, and
external replacement on submission. The rendering fixture checks sanitized orphan Unicode clusters against actual
cells and output positions.
The composition fixture also checks graphical outline validation, including
anchor order and scope boundaries for dialogs, popovers, tables and Kanban cards.

## Workflows

`WorkflowTests` covers cleanup failure preserving completed outcomes, throwing
cancellation callbacks, late resource acquisition after scope closure, and
deadline/caller/unrelated cancellation precedence. It also verifies UTF-8
decoding on both captured process streams.

## Language and metadata

ForeignHabitDiagnosticsTests verifies targeted Pascal/Delphi/Ada guidance,
exact operator edits, compile/analysis parity and preservation of valid `Result`
storage and comment-like text in literals. DiagnosticCliTests checks the JSON
guidance and output preservation; CheckFixTests applies the Ada inequality edit
through a fresh SDK consumer and rechecks the corrected project.

Syntax.TokenBoundaryTests varies every declared boundary individually and all
boundaries together across complete programs: empty gaps where permitted,
spaces/tabs, LF/CRLF/CR, Unicode whitespace, inline/standalone/detached comments.
The independently listed language atoms cover generics next to `=`/`=>`, type
suffixes, arrays/indexes, qualified/member dots, numeric ranges, call/formal lists,
escaped names, literals and word/punctuation operators. Checks preserve raw token
spellings, parsing, compilation, analysis and idempotent formatting.
Syntax.AtomicBoundaryTests splits every internal boundary of compound operators,
comment/quote escapes, numeric/character literals, escaped names and keywords;
both compiler and formatter must reject those inputs. Explicit word-separator
cases prevent merging named endings. TokenBoundaryExecutionTests verifies actual
before/after execution, including `notValue` versus `not Value`, adjacent signs
and division followed by a comment (`/ //` versus `///`).

Formatting tests exercise the fixed source style, comment/documentation and
literal preservation, display-width wrapping, parser diagnostics, cancellation,
idempotence and unchanged method bodies. FormatCorpusTests covers every complete
handbook source and copied FPAS fixture, plus actual before/after execution with
mutable captures, exceptions/cleanup, case expressions and numeric literals.
FormatCliTests covers check/list/stdout/JSON, exact-byte UTF-8 publication,
unchanged timestamps/permissions, recursive exclusions, links, argument errors
and parsing all sources before writing. FormatProjectTests verifies evaluated
Compile conditions/exclusions/links and solution selection without building.

Compiler tests bind through FpasCompiler and inspect diagnostics/metadata.
Execution tests invoke the actual CLI and .NET host. Topic-specific MsBuildTests
build mixed FPAS/C# consumers and compare exported contracts with .NET behavior.

| Area | Compiler/metadata tests | Execution and mixed-build tests |
| --- | --- | --- |
| Analysis without output, completion, cancellation and compile diagnostic parity | AnalysisTests, AnalysisDocumentationTests, AnalysisCancellationTests | Existing CLI/execution/SDK regressions exercise shared preparation |
| Structured expectations/fixes/related locations, UTF-16 ends, bounded recovery and absent setup locations | RichDiagnosticsTests | DiagnosticCliTests, DiagnosticWorkspaceTests (including actual MSBuild error events) |
| Detached spans, declaration ownership/source slices, flow/callable/generic identities and expression policies | SemanticSnapshotTests, DeclarationContextTests, SemanticConstructTests, SemanticPolicyTests | SemanticDocumentationTests |
| Evaluated contexts, explicit preparation/existing-input policies, mapped/mixed graphs, generators, stale binaries and snapshots | | AnalysisContextTests, AnalysisPreparationTests, ExistingInputTests, AnalysisCompatibilityTests, AnalysisBoundsTests, SourceQueryTests |
| Immutable unsaved text/version identity, checked edits, shared publication/recheck and typed rename validation | | TextSnapshotTests, DiagnosticFixPlanTests, FileWorkspaceTests, RenameSemanticTests, RenameGraphTests |
| Private reference images, live document versions/revisions, current source dependencies, passive evaluation, stale foreign metadata, reuse and lifecycle | MetadataImageTests | LiveDocumentTests, LiveWorkspaceTests, LiveGraphTests, LiveCancellationTests, PassivePreparationTests |
| Partial semantic coverage, syntax/body recovery, incomplete declarations, conservative dependency boundaries and strict rename | PartialAnalysisTests | PartialQueryTests, QueryCliTests, LspDiagnosticsTests |
| Stdio LSP lifecycle, versioned UTF-16 document diagnostics, watched inputs, message limits and EOF/shutdown cleanup | — | LspLifecycleTests, LspDiagnosticsTests, LspCancellationTests (Windows/Linux owned-process acceptance) |
| LSP navigation, complete bounded searches, checked versioned rename, fixed-style formatting and stale/cancelled requests | — | LspFeatureTests, LspRenameBehaviorTests, LspScopeTests, LspRequestLifecycleTests (Windows/Linux process acceptance) |
| Check/query JSON, source coverage, no execution, preserved outputs and cancellation | | CheckTests, QueryCliTests, AnalysisSignalTests |
| Init preservation/preview, project/solution build and start selection, source/DLL execution, inherited streams, JSON, automatic original-failure reports and process/cancellation ownership | | InitTests, BuildRunTests, SourceRunTests, FailureReportTests, RunOwnershipTests, ProjectSignalTests |
| Literal declaration search/paging and exact bounded inspection with direct types | DeclarationContextTests | SourceQueryTests, QueryCliTests |
| Source-body ownership, checked call/reference sites, dispatch and protocol exclusions | SourceOperationTests, SemanticPolicyTests | CallQueryTests, QueryCliTests, SourceQueryTests |
| Parsing, annotations, locations, return/unused-result rules | DiagnosticsTests, ExpressionDiagnosticsTests, RoutineTests | CompilerCliTests, PrimitiveExecutionTests, ControlFlowExecutionTests |
| Numeric widths, promotions, real division of integrals, checked/unchecked, native/decimal | ScalarDiagnosticsTests, ScalarMetadataTests | NumericExecutionTests, ScalarExecutionTests, MsBuildTests.Scalars |
| Mixed logical operator grouping and evaluation | ExpressionDiagnosticsTests, FormatterTests | ControlFlowExecutionTests, ExpressionInspectionTests |
| Multiline string values, source spans and formatting | DiagnosticsTests, FormatterTests | MultilineStringExecutionTests |
| Lifted nullable operators, explicit null safety and CLR eligibility | NullableOperatorDiagnosticsTests | MsBuildTests.NullableOperators (C# result/exception matrix, numeric widths, domains, generic calls, evaluation order and await), LanguageSpecificationTests (NullableArithmetic) |
| Units, visibility, source/reference conflicts, deterministic ordering | MultiSourceTests, EmissionTests | MultiSourceCliTests, MsBuildTests.MultiSource |
| CLR members, boxing, nullable flow, struct storage, cleanup | InteropDiagnosticsTests, NullableEffectTests | InteropExecutionTests, MsBuildTests.Interop |
| Prefix array types, nullable and jagged shapes, UTF-16, indexers, enumeration | CollectionsDiagnosticsTests | CollectionsExecutionTests, MsBuildTests.Collections/NestedTypes |
| Delegates, shared captures, callbacks, method groups | CallableDiagnosticsTests, CallableMetadataTests | CallableExecutionTests, MsBuildTests.Callables |
| Records, private members by default, defaults/copy helpers, equality, imported metadata | RecordTests, RecordMetadataTests | RecordExecutionTests, MsBuildTests.Records |
| Variants, payload patterns, guards, coverage, imported cases | VariantTests, CaseCoverageTests, VariantMetadataTests | VariantExecutionTests, CaseExecutionTests, MsBuildTests.Variants |
| Generic constraints, closures, type/method parameter identity | GenericRoutineTests, GenericRoutineMetadataTests, GenericTypeTests, GenericTypeMetadataTests | GenericRoutineExecutionTests, GenericTypeExecutionTests, MsBuildTests.GenericRoutines/GenericTypes |
| Nested CLR type paths, enclosing arguments, constraints and identities | | MsBuildTests.NestedTypes |
| Constrained generic operators, checked dispatch, static members/defaults | GenericRoutineTests | MsBuildTests.GenericMath, LanguageSpecificationTests |
| Complete record/interface graph before field and alias constraints | GenericTypeTests, ScalarDiagnosticsTests | MsBuildTests.Baseline |
| Inference, variance, contextual arrays/variants, overload evidence | InferenceTests | InferenceExecutionTests, MsBuildTests.Inference |
| Contracts, ref/out/in, optional/params/named calls | ContractDiagnosticsTests, ParameterDiagnosticsTests | ContractExecutionTests, ParameterExecutionTests, MsBuildTests.ContractsAndParameters/ParameterDiagnostics |
| Source overloads and CLR interface implementation/defaults | OverloadAndInterfaceDiagnosticsTests | OverloadExecutionTests, MsBuildTests.Overloads/Interfaces |
| Source interface declarations, inheritance, constraints, metadata and XML IDs | SourceInterfaceTests | MsBuildTests.SourceInterfaces, LanguageSpecificationTests (InterfaceSources) |
| Async faults, cancellation, references, contexts, disposal | AsyncDiagnosticsTests | AsyncExecutionTests, MsBuildTests.Async |
| Portable PDBs, sequence points, scopes, closures, async metadata | PortableDebugInfoTests, AsyncDebugInfoTests | DebugSymbolsCliTests, MsBuildTests.DebugSymbols |
| Standard debugger attributes, typed views and symbol/JIT policy | DebuggerAttributeTests | DebugSymbolsCliTests, MsBuildTests.DebugSymbols |
| Direct native CoreCLR launch/callbacks, source breakpoint/local/step, early-host failure and registered-start cancellation | PortableDebugInfoTests | NativeCoreTests (Windows/WSL, Debug/Release) |
| Deployed native shim selection, missing/incompatible/ARM64 negative assets and refusal to substitute an external library | — | NativeAssetTests (Windows/WSL, Debug/Release) |
| Supervised debugger session/stop identities, control races, bounded output, native/worker failures, actual exit status and owned cleanup | NativeCoreTests | CoreSessionTests (Windows/WSL, Debug/Release) |
| Own debugger source/PDB and loaded-module identities, native path cases, recursion/shadowing, library frames, paging and stale frames | PortableDebugInfoTests | SymbolContextTests (Windows/WSL, Debug/Release) |
| Own debugger entry/configuration, source breakpoint/module lifecycle and synchronous source stepping | PortableDebugInfoTests, LoopTests | SourceControlTests (Windows/WSL, Debug/Release) |
| Own debugger exception policies, stored messages, throw/current stacks, passive overrides and omission bounds | PortableDebugInfoTests | ExceptionInspectionTests (Windows/WSL, Debug/Release) |
| Own debugger await families, nested/generic entry, repeated suspension, real thread/instance identity, logical callers, optimized mappings and step cleanup | AsyncDebugInfoTests | AsyncControlTests (Windows/WSL, Debug/Release) |
| Own debugger passive scalar/decimal/enum data, UTF-16, paged bindings, fully optimized first-JIT maps and per-breakpoint limits | DebuggerAttributeTests | ScalarInspectionTests (Windows/WSL, Debug/Release) |
| Own debugger raw stored objects, generic identities, boxed values, actual array bounds, cycles and bounded stale references | — | CompoundInspectionTests (Windows/WSL, Debug/Release) |
| Own debugger static fields, generic/thread context, metadata literals and passive uninitialized types | — | StaticInspectionTests (Windows/WSL, Debug/Release) |
| Source capture metadata, marked cells, ordinary/async closures, lexical initialization and shadowing | CaptureStorageMetadataTests | CaptureInspectionTests (Windows/WSL, Debug/Release) |
| Passive record/variant/domain source views, exact decoded/default ranges and independent invalid presentation | — | SourceProjectionTests (Windows/WSL, Debug/Release) |
| Passive FPAS expressions, scalar promotion, stored indexes, short-circuit type checks, resource bounds and expired frames | — | ExpressionInspectionTests (Windows/WSL, Debug/Release) |
| Content-derived module IDs for reference-driven emission, deterministic identical output and real preflight/file replacement | — | ModuleContentIdentityTests (Windows/WSL, Debug/Release) |
| Batch/DAP exact scalar and expression-failure parity at the same source stop | — | FrontendParityTests (Windows/WSL, Debug/Release) |
| Canonical rectangular CLR array signatures and calls in both C# interop directions; rejected noncanonical bounds/sizes | — | RectangularInteropTests (Windows/WSL, Debug/Release) |
| Own CLR source control, values, captures, async, exceptions, batch and DAP | CallableMetadataTests, AsyncDebugInfoTests | NativeCoreTests, CoreSessionTests, AsyncControlTests, BatchDebuggerTests, DapDebuggerTests |
| Comments, XML IDs, public boundaries, warning policy | DocumentationTests | DocumentationCliTests, MsBuildTests.Documentation/DocumentationIds |
| Global fields, visibility, initialization, nullable metadata | GlobalTests | GlobalExecutionTests, MsBuildTests.Globals |
| Local helper placement, recursion, capture initialization, generic/async environments | NestedRoutineTests | NestedRoutineExecutionTests, MsBuildTests.NestedRoutines |
| Typed/repeat loops, extreme endpoints, flow, iteration captures | LoopTests | LoopExecutionTests, MsBuildTests.Loops |
| Event metadata/accessors, storage, delegates, nullable captures | EventTests, EventMetadataTests | MsBuildTests.Events/EventDiagnostics |
| Type tokens, generic identity, initialization effects | TypeOfTests | TypeOfExecutionTests, MsBuildTests.TypeOf |
| Attribute constants, targets, usage, flags | AttributeTests | MsBuildTests.Attributes/AttributeDiagnostics |
| CLR operators, overloads, checked and lifted calls, array-to-span arguments, unmanaged generic constraints, and unsupported signatures | ComparisonOperatorTests, SpanArgumentTests | ComparisonExecutionTests, MsBuildTests.Comparisons/ImportedOperators/SignatureLimits, LanguageSpecificationTests (TimeAndDuration) |

Files live in [compiler tests](Fpas.Compiler.Tests/) and
[integration tests](Fpas.IntegrationTests/). MsBuildTests uses topic-based partial
files; the shared fixture owns packaging and process setup.

Compiler files are grouped in Analysis, Types, Routines, ControlFlow, and Metadata;
integration files in Cli, Execution, Documentation, ApiDocumentation, Debugging,
Processes, Build and Workspaces.
Shared setup lives in each topic's Support directory.

## Behavioral checks

Refactoring compares bindings before/after speculative source edits. Tests reject
valid-but-captured names, group source interface implementations, retain overloads,
preserve unrelated strings/comments, and cover types/fields/parameters, generic
constraints, aliases, unit import prefixes and linked source owners. CLI cases
validate reviewed plans, explicit apply, altered/stale inputs, output preservation
and fresh final checks. Cross-DLL cases rebuild and execute the renamed program.

Editing covers automatic diagnostic edit ownership, original UTF-16 ranges,
overlap/duplicate handling, UTF-8 BOM/line endings, permissions, staging/cleanup,
stale bytes/context and cancellation. CheckFixTests uses fresh packaged SDK
consumers to verify preview/apply/recheck, parser and type hints, review-only
proposals, incomplete contexts and idempotence. WindowsPublicationTests protects
explicit Windows access rules during replacement and rollback. AnalysisSignalTests
interrupts check --fix during owned dependency preparation on Windows and Linux.

ApiDocumentation exercises `fpas doc` through actual SDK consumers and the public
workspace service. C#-generated XML is the oracle for constructors, overloads,
nested generics, parameter modes, arrays, indexers, fields, events and conversions.
Source inspection supplies Markdown; project/reference scopes preserve origins.
Tests cover framework APIs unused by source, XML budgets/identity/entities,
changed XML snapshots, missing text, paging, diagnostics, deadlines and packaged
CLI execution. AnalysisSignalTests verifies console interruption and owned
preparation cleanup on Windows and Linux.

CompilerCliTests and ArgumentParsingTests cover generated help/aliases, version
output, required/allowed/duplicate options, repeatable references, literal source
paths after `--`, stdin, JSON response files, and structured argument errors.
StandaloneSdkGuideTests executes consumers using only the packaged compiler and
its dependencies in Debug and Release.

Arithmetic checks include signed/unsigned extremes, IEEE NaN, checked overflow,
division failures, decimal behavior, and short-circuit/evaluation order. Loop
checks cover empty/reversed ranges, every primitive width, native endpoints,
subranges, per-iteration cells, repeat effects, out flow, and real async suspension.
The SDK builds Mandelbrot and compares every output character with an independent
System.Numerics.Complex calculation.

Resource fixtures record acquisition, filter, body, and cleanup events across
normal completion, return, break/continue, failed acquisition, throwing cleanup,
and faults/cancellation. They check CLR filter ordering and stack-preserving
rethrow. Async fixtures use controlled completion and synchronization contexts,
including ConfigureAwait(false), rather than timing-only assumptions.

Capture checks cover escaping delegates, sibling mutable cells, per-iteration
values, struct method-group snapshots, conservative nullable facts, and premature
lexical environment construction. Generic checks inspect TypeSpec/MethodSpec and
!n/!!n signatures, constraints, nullable annotations, and cross-assembly consumers.

BatchDebuggerTests verifies detached one-shot reports, exact observations, input, output and limits. DapDebuggerTests drives the product adapter through an independent framed client: configuration, control, values, stale handles, cancellation, EOF and backpressure. Required native cases run on Windows and Linux without opt-in backend settings. See [frontend tests](README.md#batch-and-dap-frontends).

FailureReportTests exercises `run --failure-report` through the real CLI: original
exception/local capture without replay, inherited Unicode input and both output
modes, natural crash/nonzero exits, handled exceptions, storage/symbol rejection
before side effects, and deadline cleanup.

Aggregate checks cover constructor/default order, private state, copy helpers,
equality/hash behavior, recursive generic variants, and corrupted versioned
contracts. Variant coverage has an independent truth-table oracle. Scalar-domain
tests check full-width offsets, valid defaults, checked bounds, nullable
conversions, and identity. Global tests cover parallel first access, forward/cyclic
reads, cached initializer failures, readonly storage, and type tokens avoiding
initialization.

Event tests include independent missing/inaccessible accessors and unconventional
accessor names. Execution covers inherited/generic/static/virtual/interface events,
duplicate removal, operand/accessor exceptions, writable/read-only structs, and
async suspension. Attribute tests instantiate actual .NET metadata with generic
classes, unsigned enums, null/boxed/array values, type tokens, async kickoff
placement, and supported pseudo-flags. A throwing attribute constructor does not
execute during compilation.

CLR operator tests exercise both operand owners, ambiguity, once-only evaluation,
checked and lifted dispatch, and safe nullable flow. Signature-limit builds
check methods, method groups,
delegates, fields, properties, and indexers against a real C# reference with
unsupported ref returns, pointers, byref-like types, or required modifiers.
Supported overloads remain usable; excluded ones produce identifying diagnostics.
The same builds pass arrays and array literals to span method and constructor
parameters and call `unmanaged` generics, rejecting reference and
reference-containing type arguments with the constraint diagnostic. Span
argument tests also execute BCL span-only APIs, inference, ReadOnlySpan
preference and a later awaited argument, and reject span results, locals and
method groups.

Nullable-effect regressions check ref/out writes, repeated conditions, catch
filters, case guards, deferred arguments, and captured writes. Unsafe stale facts
must produce FP3013; revalidation and saved-value controls remain accepted.
CompilerOutputOwnershipTests invokes the CLI with reference assemblies placed at
assembly/PDB/runtime-configuration output paths and checks rejection without
modifying their bytes, including disabled-sidecar cleanup.

## Documentation acceptance

DocExamplesFixture builds [the FPAS checker](../apps/doc-examples/) with a freshly
packaged SDK and verifies application SDK/compiler identities. The checker
compiles all Pascal fences from the copied [README](../README.md) and
[handbook](../docs/pascal/README.md), including explicit fragment contexts and
Markdown includes. LanguageSpecificationTests uses the resulting PDB/XML/assemblies
for existing metadata and runtime assertions. Units compile independently with
their unit companions; new complete programs require execution assertions.

DocExamplesBehaviorTests verifies the application boundary with valid and broken
markers, fences, IDs, contexts/includes, paths, companions, expected compiler errors
and runtime results. Manifest cases build the unmodified .fpasproj and sources.
Context/companion errors cannot pass as primary example errors. Controlled
nonterminating examples and descendants verify timeout and console-cancellation
cleanup before harness cleanup on Windows and Linux.

File examples run in isolated directories and cover success/missing-file cleanup.
The HTTP example uses a local rejecting proxy to exercise exception handling
without external network access. Timer examples do not require exact tick counts.
Domain and contract examples also exercise expected failures.
The [process recipe](../docs/pascal/libraries/processes.md) compiles directly from
Markdown. MsBuildTests.ProcessRecipe calls that exact unit from C# in Debug/Release,
checking argument/environment/cwd isolation, stdin EOF, nonzero exit, bounded
concurrent stdout/stderr capture, timeout/cancellation cleanup, and launch failure.
The environment/time and numeric/random recipes also compile and execute directly
from Markdown. Environment cases cover an absent setting, accepted integer bounds,
whitespace/signs, invalid text, and overflow in isolated child environments. Fixed
offsets and invariant formats make time/numeric output deterministic; elapsed time
has no exact timing assertion. Seeded rolls are compared with a C# Random on the
current runtime, while unseeded generators have range/size checks.
The [HTTP recipe](../docs/pascal/libraries/http.md) has a local rejecting-proxy
Markdown check and Debug/Release SDK cases. A real loopback exchange verifies
GET headers and UTF-8 text; controlled handlers/streams check exact/oversized
limits, invalid UTF-8, status errors, cancellation while sending/reading, disposal
of request/content/body, and continued use of the caller's client.
The [task coordination](../docs/pascal/libraries/task-coordination.md) and
[channel](../docs/pascal/libraries/channels.md) recipes execute from Markdown,
including shared updates, WhenAny/WhenAll outcomes, bounded writer backpressure,
and drained completion. MsBuildTests.CoordinationRecipes calls the exact units
in Debug/Release, checking permit ownership, awaited/faulted/canceled work,
producer and consumer failures, overflow, active cancellation, and enumerator
disposal before a pipeline completes. Controlled signals replace timing races.

AgentReferenceTests checks the compact reference's policy, complete/unique
examples, local links, and exact o200k_base budgets using packaged vocabulary.
HandbookTests checks topic hubs, related navigation, repository documentation
links/anchors (including .agents/.claude skills), explicit syntax fragments, and
exact copied Markdown inputs.
Deleted articles cannot remain as stale fixtures. See
[example conventions](../docs/pascal/tools/documentation-examples.md).

## Build acceptance

See also [native test frameworks](#native-test-frameworks) for test-library SDK consumers.

The mixed-language SDK fixture pairs [the FPAS bridge](Fixtures/msbuild/Game/Bridge.fpas)
with a referenced C# library and a C# consumer. The fixture is also used by
workspace tests that issue queries at fixed positions inside the bridge.

Projects.PublishingTests owns [application publishing](../docs/build/publishing.md).
Native Windows x64 and WSL Linux x64 runs use Debug/Release tool builds and targets
through Native AOT, single-file, self-contained, apphost and managed DLL modes.
Mixed FPAS/C# programs exercise Core metadata, generics, closures, contracts and
async entry points. Independent deliveries execute without source/compiler/feed;
AOT and single-file cases copy only the executable and disable .NET host search.
Solution/standalone selection, no-build reuse, output conflicts, mode changes,
failure preservation and deadline cleanup are checked through real processes.
Signing cases compare public keys with C# metadata, independently verify RSA
signatures, change keys/modes and reject invalid keys. FPAS and C# AOT hosts use
PFX certificates with environment-only passwords; independent CMS checks and the
SDK verification target reject changed output and unexpected certificates.

LocalDeploymentTests runs the platform's actual dist script twice in an isolated
checkout/cache, from a different working directory. It verifies a matching
launcher/SDK through find/inspect, development-version cache refresh, preservation
of other package versions and unrelated deployed files, and first-run bootstrap.
Only the executable is copied into a fresh delivery directory. With the build
checkout hidden and .NET host search disabled, concurrent first starts compile
real sources, return JSON diagnostics and export the matching embedded SDK.
The exported SDK contains a loadable CUI shared library, a static archive and
all six notices for the host RID. Packing for a supported RID whose assets are
absent reports the missing RID and leaves no package.
The same test checks export conflicts, explicit replacement, executable-local
asset-cache hashes, repair, recreation after deletion and an explicit cache override,
SDK invocation through the executable and rejection of different compiler bytes.
The copied launcher also publishes, certificate-signs and executes an external
application through its matching exported SDK, exercising bundled cryptography.
Both delivered LSP entry points negotiate capabilities and perform diagnostics,
definition, search and versioned rename against a fresh external consumer. File
hashes and timestamps prove no implicit source/output writes. LspCliParityTests
compares CLI/LSP results and failures over identical snapshots; environment tests
verify passive server identity reporting. Language-server acceptance covers Debug
and Release on native Windows and WSL Linux, with evaluation exit checked before
harness cleanup. Symbolic-link and Windows ACL cases run on their applicable platform.

LspDocumentationTests compares CLI lookup, real LSP hover, resolved completion and
signature help for the same source comments under LF, CRLF and CR. It checks
selected overloads and declarations after the call site, Markdown headings,
nested lists and indented code, plus literal rendering of
imported XML text without changing the CLI's XML payload.

SDK packaging verifies the own debugger, exact native RID asset paths and licenses,
managed dependencies and working packaged help. Native Windows x64 and WSL2 Linux
x64 acceptance covers Debug and Release tool builds with Debug and optimized
targets, native startup/control/values, process cleanup, batch/DAP parity and
delivered launchers without checkout/feed/cache access. See
[debugger tests](README.md#batch-and-dap-frontends).

StandaloneSdkGuideTests materializes the exact project/configuration/source blocks
from the [standalone SDK walkthrough](../docs/build/standalone-sdk.md) outside the
checkout. Debug/Release cases first reject a missing local SDK package, then
restore it into a fresh explicit cache and build C# Shared → FPAS Messages →
FPAS App/C# Host. They execute both consumers, copy complete outputs, rename the
source/feed/cache directory, and execute the deployed DLLs again. Assertions cover
the expected text and required Core/project/runtime/symbol/documentation files.

MsBuildTests exercises the net10.0/AnyCPU contract using the current locally
packaged SDK. Each test uses an isolated feed/cache identity and fixture directory;
it does not depend on a previously installed development package.

The Shared.csproj → Game.fpasproj → Host.csproj fixture and separate FPAS consumers
verify mixed project/solution edges, framework/assembly/NuGet references, transitive
runtime dependencies, public signatures, and nullable warnings as errors.
MsBuildTests.Baseline also builds FSharpShared.fsproj → Game.fpasproj → C# and F#
hosts in the same solution for Debug/Release. It restores FSharp.Core from the
installed SDK's explicit offline package source into an isolated package directory
and verifies execution with transitive assets in each host output.
Examples build through their actual projects, including units, file/collection
tasks, records/variants, generic pipelines/trees, and lexical helpers.

Incremental checks edit/add/remove sources and references, change compiler/task
assets/options, and delete/corrupt requested outputs. They verify no-change skips,
source diagnostics, input/output protection, prior-output preservation, and
publication rollback. Documentation cases cover custom paths, XML IDs compared
with C#, cached warnings, comment-only edits, generation toggles, C# sidecar
propagation, and Clean retaining unrelated XML.

MsBuildTests.Acceptance covers parallel configurations and independent projects,
GetTargetFrameworks/GetTargetPath, reference-list invalidation, and assembly/PDB/XML
equivalence after a clean rebuild. Debug/Release and portable/none symbols are
covered. Other frameworks/platforms remain outside this verified scope; see
[language gaps](../docs/future/language-gaps.md). Editor workflows have their own
[VS Code verification](../src/VSCode/verification.md).

## Native test frameworks

Integration Testing/ uses fresh packaged FPAS SDK consumers and the actual VSTest
adapters for xUnit 2, MSTest and NUnit. NativeFrameworkTests runs generated
templates through dotnet test and checks library/runtime/dependency outputs.
TestCliTests executes real FPAS fixtures covering data rows, Task-returning tests,
setup/cleanup, skips, failing assertions, user exceptions and captured output.
xUnit adds MemberData, IAsyncLifetime/IClassFixture and a compiler formatter API
test written in FPAS. Assertions remain the frameworks' own APIs.

TestTemplateTests covers dry-run/idempotence/conflicts, framework arguments,
library source validation and unsupported MTP mode. TestCommandErrors covers
argument/build failures, non-test inputs and explicit reuse of previous artifacts.
TestSolutionTests covers enabled test selection, configuration mappings, explicit
project selection and a mixed FPAS/C# test solution. TestCliTests also verifies
native discovery, filters, runsettings, zero matches and unique result directories.
TrxReportTests protects skips, nested data results and invalid native reports.
TestReportLimitTests checks a real native result above the JSON budget, preserving
the TRX artifact and returning one bounded failure. Native TRX run messages retain
framework warning/error semantics without parsing localized console diagnostics.
TestLifetimeTests verifies deadline cleanup of an actual waiting test host, plus
console interruption on native Windows and SIGINT on Linux.

## Native Windows CLI acceptance

Projects, Processes, Testing, ApiDocumentation, Editing, Refactoring, Formatting
and Diagnostics run against native Windows processes and freshly packaged SDK
consumers. They cover project templates, mixed-solution configuration/start-project
selection, native test frameworks/discovery/TRX/runsettings, source/metadata/XML
documentation, checked corrections and rename families, linked owners and DLL
boundaries, stale plans, read-only files, rollback and process deadlines.

BuildRunTests checks UTF-8 piped input, separate stdout/stderr, working directories,
Unicode/space arguments, empty/quoted arguments, trailing backslashes and exit codes
in inherited and JSON capture modes. WindowsConsoleTests drives an isolated ConPTY
session and verifies actual console handles, Unicode input/output, exit codes and
Ctrl+C while a program waits for console input.

ProjectSignalTests, AnalysisSignalTests and TestLifetimeTests use the same scenarios
on Windows and Linux. Windows uses ConPTY input to deliver Ctrl+C with separate
redirected protocol streams; Linux sends SIGINT to an owned process group. They
require one JSON response, exit 130 and child exit before test-harness cleanup,
including cancellation after correction/rename publication. ConPTY tests require
Windows 10 version 1809 or newer; they do not open a visible console window.

## Native Linux CLI acceptance

[LinuxConsoleTests](Fpas.IntegrationTests/Projects/LinuxConsoleTests.cs)
sends Ctrl+C through a controlling Linux PTY while `build`, `check`, `run`
and `test` have a live child. The test covers `run` with and without failure
capture. Standard output and error are captured separately from terminal echo.
Each command must exit with code 130, emit one JSON report with status
`cancelled`, and reap the observed child before the terminal is disposed.

## See also

- [Test organization](README.md)
- [Compiler architecture](../docs/architecture/README.md)
- [CLR mapping](../docs/specs/clr-mapping.md)
- [MSBuild contract](../docs/build/msbuild.md)

## Source files

<details>
<summary>Browse 53 source files</summary>

- `tests/Fixtures/gui-host/`
  - [ButtonsContract.fpas](Fixtures/gui-host/ButtonsContract.fpas)
  - [GalleryHostAssertions.fpas](Fixtures/gui-host/GalleryHostAssertions.fpas)
  - [GalleryModelContract.fpas](Fixtures/gui-host/GalleryModelContract.fpas)
  - [PublishedGallery.fpas](Fixtures/gui-host/PublishedGallery.fpas)
  - [ValidationBoundaryContract.fpas](Fixtures/gui-host/ValidationBoundaryContract.fpas)
- `tests/Fixtures/testing/`
  - [mstest.fpas](Fixtures/testing/mstest.fpas)
  - [nunit.fpas](Fixtures/testing/nunit.fpas)
  - [xunit.fpas](Fixtures/testing/xunit.fpas)
- `tests/Fixtures/tui/`
  - [CuiContract.fpas](Fixtures/tui/CuiContract.fpas)
- `tests/Fpas.Compiler.Tests/`
  - [Fpas.Compiler.Tests.csproj](Fpas.Compiler.Tests/Fpas.Compiler.Tests.csproj)
- `tests/Fpas.Compiler.Tests/Support/`
  - [TestCompilation.cs](Fpas.Compiler.Tests/Support/TestCompilation.cs)
- `tests/Fpas.IntegrationTests/Build/`
  - [MsBuildTests.Acceptance.cs](Fpas.IntegrationTests/Build/MsBuildTests.Acceptance.cs)
  - [MsBuildTests.Baseline.cs](Fpas.IntegrationTests/Build/MsBuildTests.Baseline.cs)
  - [MsBuildTests.cs](Fpas.IntegrationTests/Build/MsBuildTests.cs)
  - [SdkPackageFixture.cs](Fpas.IntegrationTests/Build/SdkPackageFixture.cs)
- `tests/Fpas.IntegrationTests/Build/Support/`
  - [WaitingBuild.cs](Fpas.IntegrationTests/Build/Support/WaitingBuild.cs)
- `tests/Fpas.IntegrationTests/Documentation/`
  - [SemanticDocumentationTests.cs](Fpas.IntegrationTests/Documentation/SemanticDocumentationTests.cs)
- `tests/Fpas.IntegrationTests/`
  - [Fpas.IntegrationTests.csproj](Fpas.IntegrationTests/Fpas.IntegrationTests.csproj)
- `tests/Fpas.IntegrationTests/Profiling/`
  - [DiagnosticsFixture.cs](Fpas.IntegrationTests/Profiling/DiagnosticsFixture.cs)
  - [DiagnosticsWorkflowTests.Cli.cs](Fpas.IntegrationTests/Profiling/DiagnosticsWorkflowTests.Cli.cs)
  - [DiagnosticsWorkflowTests.Dumps.cs](Fpas.IntegrationTests/Profiling/DiagnosticsWorkflowTests.Dumps.cs)
  - [DiagnosticsWorkflowTests.Measurements.cs](Fpas.IntegrationTests/Profiling/DiagnosticsWorkflowTests.Measurements.cs)
  - [DiagnosticsWorkflowTests.Traces.cs](Fpas.IntegrationTests/Profiling/DiagnosticsWorkflowTests.Traces.cs)
- `tests/Fpas.IntegrationTests/Support/`
  - [ProgramExecution.cs](Fpas.IntegrationTests/Support/ProgramExecution.cs)
  - [UnixTestAttributes.cs](Fpas.IntegrationTests/Support/UnixTestAttributes.cs)
- `tests/Fpas.IntegrationTests/Testing/`
  - [ExternalAdapterTests.cs](Fpas.IntegrationTests/Testing/ExternalAdapterTests.cs)
  - [FrameworkExtensionTests.cs](Fpas.IntegrationTests/Testing/FrameworkExtensionTests.cs)
  - [NativeFrameworkTests.cs](Fpas.IntegrationTests/Testing/NativeFrameworkTests.cs)
  - [TestCliTests.cs](Fpas.IntegrationTests/Testing/TestCliTests.cs)
  - [TestCommandErrors.cs](Fpas.IntegrationTests/Testing/TestCommandErrors.cs)
  - [TestLifetimeTests.cs](Fpas.IntegrationTests/Testing/TestLifetimeTests.cs)
  - [TestProjectFixture.cs](Fpas.IntegrationTests/Testing/TestProjectFixture.cs)
  - [TestReportLimitTests.cs](Fpas.IntegrationTests/Testing/TestReportLimitTests.cs)
  - [TestSolutionTests.cs](Fpas.IntegrationTests/Testing/TestSolutionTests.cs)
  - [TestTemplateTests.cs](Fpas.IntegrationTests/Testing/TestTemplateTests.cs)
  - [TestingPlatformTests.cs](Fpas.IntegrationTests/Testing/TestingPlatformTests.cs)
  - [TrxReportTests.cs](Fpas.IntegrationTests/Testing/TrxReportTests.cs)
- `tests/Fpas.IntegrationTests/Tui/`
  - [HeadlessTuiTests.cs](Fpas.IntegrationTests/Tui/HeadlessTuiTests.cs)
  - [TerminalBoundaryTests.cs](Fpas.IntegrationTests/Tui/TerminalBoundaryTests.cs)
  - [TerminalModeTests.cs](Fpas.IntegrationTests/Tui/TerminalModeTests.cs)
  - [TuiFixture.cs](Fpas.IntegrationTests/Tui/TuiFixture.cs)
  - [TuiGalleryTests.cs](Fpas.IntegrationTests/Tui/TuiGalleryTests.cs)
  - [TuiGalleryTests.Actions.cs](Fpas.IntegrationTests/Tui/TuiGalleryTests.Actions.cs)
  - [TuiGallerySession.cs](Fpas.IntegrationTests/Tui/TuiGallerySession.cs)
- `tests/Fpas.Ui.Gui.Cui.Tests/`
  - [DeferredPaint.cs](Fpas.Ui.Gui.Cui.Tests/DeferredPaint.cs)
  - [Fpas.Ui.Gui.Cui.Tests.csproj](Fpas.Ui.Gui.Cui.Tests/Fpas.Ui.Gui.Cui.Tests.csproj)
  - [GuiAttributes.cs](Fpas.Ui.Gui.Cui.Tests/GuiAttributes.cs)
  - [PngAssertions.cs](Fpas.Ui.Gui.Cui.Tests/PngAssertions.cs)
  - [TestImages.cs](Fpas.Ui.Gui.Cui.Tests/TestImages.cs)
  - [gui.runsettings](Fpas.Ui.Gui.Cui.Tests/gui.runsettings)
- `tests/Fpas.Ui.Gui.Cui.Tests/Resources/`
  - [FontFixture.cs](Fpas.Ui.Gui.Cui.Tests/Resources/FontFixture.cs)
- `tests/TestSupport/`
  - [AssemblyInspection.cs](TestSupport/AssemblyInspection.cs)
  - [FileHash.cs](TestSupport/FileHash.cs)
  - [ProcessRunner.cs](TestSupport/ProcessRunner.cs)
  - [TemporaryDirectory.cs](TestSupport/TemporaryDirectory.cs)
  - [TestEnvironment.cs](TestSupport/TestEnvironment.cs)

</details>
