# FPAS for agents

FPAS is a functional-first Pascal language with selected Ada conventions.
Do not assume Delphi or Free Pascal compatibility. FPAS compiles programs to native executables.
Use `fpas` from the SDK on your `PATH`.
In Windows PowerShell, you can also invoke `fpas.exe` by its full path.

<!-- repository-only -->
Start with the [FPAS skill](../../../.agents/skills/fpas/SKILL.md) for ordinary programs and units.
Use the [FPASM skill](../../../.agents/skills/fpasm/SKILL.md) for typed kernels, checked spans, atomic cells and vector instructions.
Each skill includes a runnable example and works with the SDK outside this checkout.
<!-- /repository-only -->

Use `fpas doc Std.Execution.Atomics` for shared integer cells and `fpas doc fpasm` for a kernel that takes a cell.
Read the complete reference with `fpas doc language` or select a topic with `fpas doc language --section "Declarations and calls"`.
Save the reference with `fpas doc language > lang-ref.md`.
Run `fpas doc --topics` to see all offline guides. Read one section with `fpas doc projects --section Namespaces`.
Use `fpas doc NAME` for an API or diagnostic, for example `fpas doc Std.Ui.Gui.Views.View.Button` or `fpas doc FP1201`.
Use `fpas doc fpasm` for checked low-level units, CPU variants and 16-byte or 32-byte vectors.
Search with `fpas doc --search Button --scope Std.Ui.Gui` or `fpas doc --search "working directory" --scope guides`.

<!-- repository-only -->
In a checkout, the build publishes the SDK to `bin/`. Add that directory to your `PATH`.
The [handbook](../README.md) describes language behavior. The [grammar](../../specs/grammar.ebnf) defines the syntax.
<!-- /repository-only -->

## A complete program

Save this UTF-8 source as `main.fpas`.

```pascal run
program AgentStart;

uses Std.Console as Console;

begin
  Console.WriteLn('ok');
end;

end program;

```

```sh
fpas check main.fpas
fpas build main.fpas ./app
./app
```

On Windows, run `fpas build main.fpas app.exe`, then `.\app.exe`.
Use the default development mode for edit and test cycles.
Pass `--release` to `build`, `run` or `test` when you measure program performance.

```text stdout
ok
```

The [hello program](../../../tests/fpas/compiler/hello.fpas) shows both console output routines. <!-- repository-only -->

## Rules to know before writing

- Keywords and identifiers are case-sensitive. Use `//` for comments. Write ordinary strings with single quotes.
- Use [string interpolation](../language/basics/interpolation.md) for inline values such as `$"Price: {Price:F2} EUR"`. Escape literal braces with `{{` and `}}`.
- Give each binding a type and initializer, as in `const Count: int64 := 3;`. Use `var` for reassignment.
- Declare one `uses` clause with an explicit alias per unit. Refer to exports as `Alias.Name`.
- Use parentheses for declarations and calls. Separate parameters with `;` and arguments with `,`.
- End each statement with `;`. Close named constructs with `end if;`, `end function;`, or their other named closers.
- Consume each function result. Write `discard Call();` to ignore the result explicitly.
- Construct records with named fields, as in `Point(X := 1, Y := 2)`. Qualify user-defined variants as `Shape.Circle(3)`.
- In a `when` arm, write the payload type, as in `when Some(const Value: int64):`.
- Use [contracts](../language/functions/contracts.md) to check caller obligations and return guarantees. Omit clauses that always hold.

## Read for the task

The topic guides below include complete programs with assertions.
Run one with `fpas run main.fpas` and check for `ok`.

See [examples by task](../examples/README.md) and [language limits](../../limits.md). <!-- repository-only -->

| Task | Read |
| --- | --- |
| Set up a library, program, workspace, or test suite | [Projects](../program-structure/projects/projects.md) and [testing](../program-structure/cli/testing.md) |
| Build and test a desktop application | [First window](../std/ui/gui/first-app.md) and [GUI tests](../std/ui/gui/testing.md) |
| Mix PCM, stream WAV, MP3 or FLAC files, or simulate audio output | [`fpas doc Std.Audio`](../std/audio.md), [sessions](../std/audio/session.md) and [examples](../std/audio/examples.md) |
| Advance a simulation or replay a turn | [`fpas doc Std.Game`](../std/game.md) and the [headless replay](../std/game.md#run-the-replay-example) |
| Save and resume a game | [`fpas doc Std.Game.Restore`](../std/game.md#save-a-step) and [two portable missions](../std/game/missions-save.md) |
| Select a pose and follow an actor | [`fpas doc Std.Game.Animation.Sequence.Sample`](../std/game/animation.md) and [`fpas doc Std.Game.Camera2D.Follow`](../std/game/camera2d.md) |
| Order sprites, pick a layer or mix a scene | [`fpas doc Std.Game.Scene2D.Prepare`](../std/game/scene2d.md) and the [sound policy](../std/game/sound.md) |
| Project a square or hex map and select a cell | [`fpas doc Std.Game.Tilemap.Projection.Pick`](../std/game/projection.md) and [displayed map input](../std/game/scene2d.md#use-the-displayed-frame) |
| Place a building across regions | [`fpas doc Std.Game.Tilemap.Place`](../std/game/regions.md) and [Lantern Isles](../std/game/isles.md) |
| Move a body and check the landing tick | [`fpas doc Std.Game.Physics2D.World.Step`](../std/game/physics2d.md) and the [Night Mail delivery](../std/game/jump.md) |
| Find a route or highlight a movement range | [`fpas doc Std.Game.Navigation.FindPath`](../std/game/navigation.md) and [Lantern Isles travel mode](../std/game/travel.md) |
| Put game controls over a map | [`fpas doc Std.Game.Ui.Dispatch`](../std/game/ui-input.md) and [Harbor Lights](../std/game/harbor.md) |
| Schedule game updates and worker results | [`fpas doc Std.Game.Host`](../std/game/host.md) and the [host tests](../std/game/testing.md) |
| Run a game with sprites and sound | [`fpas doc Std.Game.Desktop.Run`](../std/game/desktop.md) and [Night Mail](../std/game/courier.md) |
| Drive a native event loop and present a frame | [`fpas doc Std.Ui.Window`](../std/ui/window.md) and [`fpas doc Std.Graphics.Vulkan`](../std/graphics/vulkan.md) |
| Draw sprites and map pointer input to world pixels | [`fpas doc Std.Graphics`](../std/graphics.md) and the [pixel art example](../std/graphics/texture.md) |
| Decode JPEG images without a device | [`fpas doc Std.Graphics.Jpeg`](../std/graphics/jpeg.md) |
| Decode a PNG atlas and draw ordered sprites | [`fpas doc Std.Graphics.Png`](../std/graphics/png.md) and the [harbor example](../std/graphics/harbor.md) |
| Load a local TrueType face and bake a glyph atlas | [`fpas doc Std.Graphics.TrueType`](../std/graphics/truetype.md) |
| Bake a signed distance field for magnified text | [`fpas doc Std.Graphics.TrueType.BakeSdf`](../std/graphics/truetype.md#scale-text-with-a-distance-field) |
| Select nearest or linear sampling for a texture | [`fpas doc Std.Graphics.UploadWithFilter`](../std/graphics.md#supply-pixels) |
| Use a TrueType atlas for game controls | [`fpas doc Std.Game.Ui.FromAtlas`](../std/game/ui.md#use-a-truetype-atlas) |
| Select a desktop renderer | [Window renderers](../std/ui/gui/renderers.md) and [desktop host](../std/ui/gui/host.md) |
| Render while waiting for input | [Share terminal output with one task](../std/console.md#render-while-waiting-for-input) |
| Build and test a terminal application | [First terminal application](../std/ui/tui/first-app.md) and [terminal tests](../program-structure/cli/terminal-testing.md) |
| Validate, transform, save, or process data | [Application patterns](patterns.md) |
| Diagnose a failed build, process launch, or assertion | [Common errors](common-errors.md) |
| Declare values, convert numbers, branch, loop, or use collections | [Basics](basics.md) |
| Calculate roots, logarithms, or trigonometry, or draw reproducible samples | [Math](../std/math.md) |
| Solve dense linear systems, least-squares problems, or runtime-sized matrix operations | [`fpas doc Std.Math.Linear.Dense`](../std/math/linear/dense.md) |
| Integrate, differentiate, find roots, interpolate, solve ODEs, or compute exact fractions | [`fpas doc Std.Math.Numerics`](../std/math/numerics.md), [`fpas doc Std.Math.Rational`](../std/math/rational.md), [`fpas doc Std.Math.Interpolation`](../std/math/interpolation.md) and [`fpas doc Std.Math.DifferentialEquations`](../std/math/differentialequations.md) |
| Compute descriptive statistics, linear regression, uncertainty propagation, or probability distributions | [`fpas doc Std.Math.Statistics`](../std/math/statistics.md) and [`fpas doc Std.Math.Statistics.Distributions`](../std/math/statistics/distributions.md) |
| Compute DFTs, radix-2 FFTs, spectral windows, decibel metrics, or streaming FIR and biquad filters | [`fpas doc Std.Math.Transforms`](../std/math/transforms.md) and [`fpas doc Std.Signal`](../std/signal.md) |
| Convert physical quantities or parse and format values with units | [`fpas doc Std.Units`](../std/units.md) and [`fpas doc Std.Units.Text`](../std/units/text.md) |
| Rotate or transform 2D and 3D physical vectors with units | [`fpas doc Std.Units.Vectors`](../std/units/vectors.md) |
| Compute classical physics with typed SI units | [Constants, mechanics, and gravity](../std/physics.md): `fpas doc Std.Physics.Constants`, `fpas doc Std.Physics.Mechanics`, `fpas doc Std.Physics.Gravity`; [domain physics](../std/physics/domains.md): `fpas doc Std.Physics.Thermodynamics`, `fpas doc Std.Physics.Electricity`, `fpas doc Std.Physics.Fluids`, `fpas doc Std.Physics.Optics`, `fpas doc Std.Physics.Acoustics` |
| Parse formulas, compute molar masses or dilutions, or balance chemical equations | [Chemistry](../std/chemistry.md): `fpas doc Std.Chemistry.Elements`, `fpas doc Std.Chemistry.Isotopes`, `fpas doc Std.Chemistry.Formula`, `fpas doc Std.Chemistry.MolarMass`, `fpas doc Std.Chemistry.Solutions`; [stoichiometry](../std/chemistry/stoichiometry.md): `fpas doc Std.Chemistry.Stoichiometry` |
| Compute spherical great-circle or WGS 84/GRS 80 geodesic distances, bearings, or ECEF positions | [`fpas doc Std.Geography`](../std/geography.md) |
| Convert astronomical time scales, rotate celestial frames, or propagate two-body orbits | [`fpas doc Std.Astronomy`](../std/astronomy.md) |
| Parse numbers or JSON, normalize Unicode, or match a pattern | [Text units](../std/README.md) |
| Write routines, borrow with `var`, capture values, or add contracts | [Functions](functions.md) |
| Define types, including recursive types, or organize them in units | [Types and units](types.md) |
| Declare a constraint, satisfy it with a record, or iterate over your own type | [User-defined constraints](../language/types/constraints.md) |
| Match values, propagate errors, or manage resources | [Patterns, errors and resources](patterns-errors.md) |
| Read or patch independent byte ranges with `File.Share` | [Positional file access](../std/io/fs/file.md#positional-access) |
| Choose parallel math, array generation, bounded files or child processes | [Parallel operations](parallel.md) |
| Generate secure random bytes or hash data and files | [Secure random bytes](../std/crypto/random.md) and [SHA-256](../std/crypto/hash.md) |
| Verify signed callbacks before parsing JSON | [HTTP receiver](../std/net/http/server.md) and [HMAC-SHA-256](../std/crypto/hmac.md) |
| Resolve a host name to numeric IP addresses | [System name resolution](../std/net/dns.md) |
| Exchange TCP bytes or send and receive UDP datagrams | [Sockets and ownership](../std/net/sockets.md) |
| Read and write concurrently | Capture a [shared channel](../std/net/sockets.md#sharing-a-socket-between-tasks) from `ShareTcp` or `ShareUdp`. Join before the owner closes. |
| Connect to an authenticated TLS server | [TLS client streams](../std/net/tls.md) |
| Run one TLS reader and one writer with `Tls.Share` | [Borrowed TLS channels](../std/net/tls.md#duplex-transfers) |
| Exchange duplex messages over ws or wss | [WebSocket client](../std/net/websocket.md) |
| Parse a URI or resolve a relative link | [URI references](../std/net/uri.md) |
| Stream HTTP uploads, handle early responses, time out or cancel requests | [HTTP client and streaming](../std/net/http.md) |
| List models, stream chat, use tools, check JSON answers or embed text | [`Std.Ai.OpenAi`](../std/ai/openai.md) for OpenAI-compatible servers |
| Start, cancel, and join tasks while other code runs | [Task scopes](../std/execution/tasks.md) |
| Handle pending reads, cancellation and partial writes | [Cancellation during I/O](../std/execution/tasks.md#cancellation-during-io) |
| Pass values between tasks | [Mailboxes](../std/execution/mailboxes.md) |
| Share a collection between tasks | [Actors](../std/execution/actors.md) |
| Pump stdin while draining stdout and stderr | [Child.Share](../std/process/child.md#independent-streams). Start both readers first. Close stdin before joining. |
| Use pipes from tasks | [Pipes.Share](../std/io/pipes.md#task-scheduling) for named connections and [Pipes.ShareStream](../std/io/pipes.md#anonymous-streams) for one anonymous end. |
| Start child processes, redirect streams, or attach a pseudoterminal | [Child processes](../std/process/child.md) |
| Connect two child processes or start a program that outlives the caller | [Anonymous streams](../std/io/pipes.md#anonymous-streams) and [detached launch](../std/process/child.md#detached-launch) |
| Handle termination requests | [Process signals](../std/process/signals.md) |
| Refer to a value without keeping it alive, or configure reference counting | [Weak references](../std/memory.md) and [heap settings](../program-structure/compiler/native-heap.md#heap-settings) |
| Verify a GUI or TUI control | [Behavior matrix](../std/ui/behavior.md) <!-- repository-only --> |
| Choose a GUI or TUI control | [UI handbook](../std/ui/README.md) and [widget inventory](../std/ui/inventory.md) <!-- repository-only --> |
| Create a widget or adapt a control to a terminal | [Widget skill](../../../.agents/skills/fpas-widget/SKILL.md) <!-- repository-only --> |
| Audit or integrate a changed CUI API | [CUI update skill](../../../.agents/skills/fpas-cui-update/SKILL.md) <!-- repository-only --> |
| Check or report a CUI defect | [CUI upstream skill](../../../.agents/skills/cui-upstream/SKILL.md) and [bug list](../../future/cui-upstream-bugs.md) <!-- repository-only --> |
| Draw styled terminal text | [TUI](../std/ui/tui.md) |
| Draw a desktop view inside a CUI test frame | [`Std.Test.Gui`](../std/ui/gui/host.md#verification) |
| Step through a real window with direct CUI input | [`Std.Test.Gui.RunWindow`](../std/ui/gui/testing.md#step-through-a-window) |
| Check OS input and focus changes | [`Std.Test.Gui.Window`](../std/ui/gui/testing.md#os-window-tests) |
| Send keys, mouse events, or resize a terminal executable | [`Std.Test.Terminal`](../program-structure/cli/terminal-testing.md) |
| Compose terminal menus, tabs, status bars, tables, panels or charts | [View helpers](../std/ui/tui/compositions.md) |
| Edit one or more lines in a terminal | [Terminal editor](../std/ui/tui/editor.md) |
| Lay out terminal views or inspect rendered cells | [Layout](../std/ui/tui/layout.md) and [frames](../std/ui/tui/frames.md) |
| Drive a model, message queue, and deferred work | [MVU](../std/ui/mvu.md) |
| Run streaming jobs and subscriptions | [MVU runner](../std/ui/mvu/runner.md) |
| Embed a child desktop view and scope its focus | [Desktop views](../std/ui/gui/views.md) |
| Arrange desktop views in boxes, responsive grids, and split panes | [Desktop layout](../std/ui/gui/layout.md) |
| Build a responsive sidebar, drawer, or command palette | [Desktop navigation](../std/ui/gui/navigation.md) |
| Add tabs, ancestor links, page buttons or steps | [Page navigation](../std/ui/gui/navigation.md#page-navigation) |
| Add selection rows, sliders, chips or ratings | [Desktop selection](../std/ui/gui/selection.md) |
| Edit labeled text, tags and codes or pick typed values | [Desktop inputs](../std/ui/gui/inputs.md) |
| Run a desktop MVU session | [Desktop host](../std/ui/gui/host.md) |
| Handle window events and confirm closing | [Desktop window events](../std/ui/gui/subscriptions.md) |
| Run an interactive MVU terminal application | [Terminal host](../std/ui/tui/host.md) |
| Test an MVU model, layout, or focus in process | [`Std.Ui.Tui.Headless`](../std/ui/tui/host.md#headless-sessions) |
| Call a shared C library or choose sources by target | [C imports](../language/functions/c-imports.md) and [target directives](../language/basics/target-directives.md) |
| Pass typed pointers, C structs, or buffers to a C library | [Std.Interop.C](../std/interop-c.md) and [fixed arrays](../language/types/arrays.md#fixed-arrays) |
| Discover annotations or declare tests | [Reflection](../std/reflection.md) and [testing](../program-structure/cli/testing.md) |
| Build, check, format, test, debug, profile, or inspect source | [Tooling and CLI](tooling.md) |
| Change documentation or verify examples and links | [Documentation skill](../../../.agents/skills/fpas-docs-ste/SKILL.md) <!-- repository-only --> |
