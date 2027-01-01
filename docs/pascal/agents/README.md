# FPAS for agents

FPAS is a functional-first Pascal language with selected Ada conventions.
Do not assume Delphi or Free Pascal compatibility. FPAS compiles programs to native executables.
Use `fpas` from the SDK on your `PATH`.
Use `fpas check --target wasi-wasm32 main.fpas` for a [WebAssembly check](../program-structure/cli/cli.md#webassembly-checks).
Use `fpas build --target freestanding-wasm32 main.fpas` for an [import-free module](../program-structure/compiler/wasm.md).
Use `--simd128` on wasm32 targets for [SIMD byte vectors](../program-structure/compiler/wasm.md#simd128).
Use `fpas build --target wasi-wasm32 main.fpas` for a [WASI command](../program-structure/compiler/wasi.md).
Use `fpas build --target web-wasm32 main.fpas` with the [browser host](../program-structure/compiler/web.md).
In Windows PowerShell, you can also invoke `fpas.exe` by its full path.

<!-- repository-only -->
Start with the [FPAS skill](../../../.agents/skills/fpas/SKILL.md) for ordinary programs and units.
Use the [FPASM skill](../../../.agents/skills/fpasm/SKILL.md) for typed kernels, checked spans, atomic cells and vector instructions.
Each skill includes a runnable example and works with the SDK outside this checkout.
<!-- /repository-only -->

List the offline guides with `fpas doc --topics`. Save this guide with `fpas doc language > lang-ref.md`.
Read one section with `fpas doc language --section "Declarations and calls"`.
Look up an API or diagnostic with `fpas doc NAME`, for example `fpas doc Std.Ui.Gui.Views.View.Button` or `fpas doc FP1201`.
Search with `fpas doc --search Button --scope Std.Ui.Gui` or `fpas doc --search "working directory" --scope guides`.
See `fpas doc Std.Execution.Atomics` for shared cells and `fpas doc fpasm` for typed kernels and CPU variants.

<!-- repository-only -->
In a checkout, [bootstrap the SDK](../program-structure/build/bootstrap.md#verify-a-change) and add `bin/` to your `PATH`.
Run `fpas sdk build` from the checkout root to update the compiler.
Use `fpas sdk test --all` for the first full check, including the native C tests.
Use [`fpas sdk test`](../program-structure/build/sdk-driver.md#test-selection) for affected checks when a test baseline exists.
Use [the snapshot guide](../program-structure/build/snapshot.md) to regenerate Stage 1.
The [handbook](../README.md) describes language behavior. The [grammar](../../specs/grammar.ebnf) defines the syntax.
<!-- /repository-only -->

## A complete program

Save this UTF-8 source as `main.fpas`.

```pascal run
program AgentStart;

uses Std.Console as Console;

begin
  Console.WriteLn('ok');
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
- Use [string interpolation](../language/basics/interpolation.md) for inline values such as `$'{Item}: {Price:F2} EUR'`.
  Fields without a code accept any `Printable` value. Escape literal braces with `{{` and `}}`.
  For runtime patterns, handle the result of [`Format.TryText`](../std/text/format.md#composite-formatting).
- Give each binding a type and initializer, as in `const Count: int64 := 3;`. Use `var` for reassignment.
- Declare one `uses` clause with an explicit alias per unit. Refer to exports as `Alias.Name`.
- Use parentheses for declarations and calls. Separate parameters with `;` and arguments with `,`.
- End each [closure header](../language/functions/closures.md#nested-routines-and-anonymous-closures) with `;` before `begin`.
  The enclosing statement or list supplies the delimiter after `end function` or `end procedure`.
- End each statement with `;`. Close named constructs with `end if;`, `end function;`, or their other named closers.
- Consume each function result. Write `discard Call();` to ignore the result explicitly.
- Construct records with named fields, as in `Point(X := 1, Y := 2)`. Qualify user-defined variants as `Shape.Circle(3)`.
- In a `when` arm, write the payload type, as in `when Some(const Value: int64):`.
- Use [contracts](../language/functions/contracts.md) to check caller obligations and return guarantees. Omit clauses that always hold.

## Read for the task

Run a topic example with `fpas run main.fpas` and check for `ok`.
Use `fpas doc NAME` for each linked `Std.*` API. <!-- repository-only -->

See [examples by task](../examples/README.md) and [language limits](../../limits.md). <!-- repository-only -->

| Task | Read |
| --- | --- |
| Set up a library, program, workspace, or test suite | [Projects](../program-structure/projects/projects.md) and [testing](../program-structure/cli/testing.md) |
| Keep multiple ordered versions | [`Std.Collections.PersistentMap`](../std/collections/persistentmap.md) and [`Std.Collections.PersistentSet`](../std/collections/persistentset.md) |
| Compose callbacks or cache a successful result by key | [`Std.Functional.Functions`](../std/functional/functions.md) and [`Std.Functional.Memo`](../std/functional/memo.md) |
| Chain callbacks that can return absence or failure | [`Std.Functional.Options`](../std/functional/options.md) and [`Std.Functional.Results`](../std/functional/results.md) |
| Read bounded binary fields or encode identifiers | [`Std.Bytes.Binary`](../std/bytes/binary.md), [Hex](../std/encoding/hex.md), [Base32](../std/encoding/base32.md) and [UUIDs](../std/uuid.md) |
| Record events, time spans or compare workloads | [`Std.Diagnostics.Log`](../std/diagnostics/log.md), [`Std.Diagnostics.Trace`](../std/diagnostics/trace.md) and [`Std.Diagnostics.Benchmark`](../std/diagnostics/benchmark.md) |
| Read structured data or generate record codecs | [`Std.Encoding.Csv`](../std/encoding/csv.md), [`Std.Encoding.Xml`](../std/encoding/xml.md), [`Std.Encoding.Yaml`](../std/encoding/yaml.md), [`Std.Encoding.Toml`](../std/encoding/toml.md) and [`Std.Text.Json.Codec`](../std/text/json/codec.md) |
| Extract ZIP or TAR files into a new directory | [`Std.Archive.Zip`](../std/archive/zip.md) and [`Std.Archive.Tar`](../std/archive/tar.md). Check for incomplete cleanup on failure. |
| Calculate exact values beyond 128 bits | [`Std.Math.BigInteger`](../std/math/biginteger.md) and [`Std.Math.Rational`](../std/math/rational.md) |
| Map a file or exchange bytes between processes | [`Std.Io.Fs.Mapping`](../std/io/fs/mapping.md) and [`Std.Memory.Shared`](../std/memory/shared.md) |
| Generate cases, shrink failures or control event order | [`Std.Test.Property`](../std/test/property.md) and [`Std.Test.Simulation`](../std/test/simulation.md) |
| Bind parameters or scope a database transaction | [`Std.Db.Sqlite`](../std/db/sqlite.md) |
| Build and test a desktop application | [First window](../std/ui/gui/first-app.md) and [GUI tests](../std/ui/gui/testing.md) |
| Mix PCM, stream WAV, MP3 or FLAC files, or simulate audio output | [`Std.Audio`](../std/audio.md), [sessions](../std/audio/session.md) and [examples](../std/audio/examples.md) |
| Advance a simulation or replay a turn | [`Std.Game`](../std/game.md) and the [headless replay](../std/game.md#run-the-replay-example) |
| Save and resume a game | [`Std.Game.Restore`](../std/game.md#save-a-step) and [two portable missions](../std/game/missions-save.md) |
| Select a pose and follow an actor | [`Std.Game.Animation.Sequence.Sample`](../std/game/animation.md) and [`Std.Game.Camera2D.Follow`](../std/game/camera2d.md) |
| Order sprites, pick a layer or mix a scene | [`Std.Game.Scene2D.Prepare`](../std/game/scene2d.md) and the [sound policy](../std/game/sound.md) |
| Project a square or hex map and select a cell | [`Std.Game.Tilemap.Projection.Pick`](../std/game/projection.md) and [displayed map input](../std/game/scene2d.md#use-the-displayed-frame) |
| Place a building across regions | [`Std.Game.Tilemap.Place`](../std/game/regions.md) and [Lantern Isles](../std/game/isles.md) |
| Move a body and check the landing tick | [`Std.Game.Physics2D.World.Step`](../std/game/physics2d.md) and the [Night Mail delivery](../std/game/jump.md) |
| Find a route or highlight a movement range | [`Std.Game.Navigation.FindPath`](../std/game/navigation.md) and [Lantern Isles travel mode](../std/game/travel.md) |
| Put game controls over a map | [`Std.Game.Ui.Dispatch`](../std/game/ui-input.md) and [Harbor Lights](../std/game/harbor.md) |
| Schedule game updates and worker results | [`Std.Game.Host`](../std/game/host.md) and the [host tests](../std/game/testing.md) |
| Run a game with sprites and sound | [`Std.Game.Desktop.Run`](../std/game/desktop.md) and [Night Mail](../std/game/courier.md) |
| Drive a native event loop and present a frame | [`Std.Ui.Window`](../std/ui/window.md) and [`Std.Graphics.Vulkan`](../std/graphics/vulkan.md) |
| Draw sprites and map pointer input to world pixels | [`Std.Graphics`](../std/graphics.md) and the [pixel art example](../std/graphics/texture.md) |
| Decode JPEG images without a device | [`Std.Graphics.Jpeg`](../std/graphics/jpeg.md) |
| Decode a PNG atlas and draw ordered sprites | [`Std.Graphics.Png`](../std/graphics/png.md) and the [harbor example](../std/graphics/harbor.md) |
| Load a local TrueType face and bake a glyph atlas | [`Std.Graphics.TrueType`](../std/graphics/truetype.md) |
| Bake a signed distance field for magnified text | [`Std.Graphics.TrueType.BakeSdf`](../std/graphics/truetype.md#scale-text-with-a-distance-field) |
| Select nearest or linear sampling for a texture | [`Std.Graphics.UploadWithFilter`](../std/graphics.md#supply-pixels) |
| Use a TrueType atlas for game controls | [`Std.Game.Ui.FromAtlas`](../std/game/ui.md#use-a-truetype-atlas) |
| Select a desktop renderer | [`Std.Ui.Gui.Renderer`](../std/ui/gui/renderers.md) and [desktop host](../std/ui/gui/host.md) |
| Render while waiting for input | [`Std.Console.ShareOutput`](../std/console.md#render-while-waiting-for-input) |
| Build and test a terminal application | [First terminal application](../std/ui/tui/first-app.md) and [terminal tests](../program-structure/cli/terminal-testing.md) |
| Validate, transform, save, or process data | [Application patterns](patterns.md) |
| Diagnose a failed build, process launch, or assertion | [Common errors](common-errors.md) |
| Declare values, convert numbers, branch, loop, or use collections | [Basics](basics.md) |
| Calculate roots, logarithms or trigonometric functions, or draw samples | [`Std.Math`](../std/math.md) |
| Solve dense systems or compute least squares, symmetric eigenvalues or singular values | [`Std.Math.Linear.Dense`](../std/math/linear/dense.md) |
| Multiply a compressed sparse matrix by a vector | [`Std.Math.Linear.Sparse`](../std/math/linear/sparse.md) |
| Integrate, differentiate, find roots, interpolate, solve ODEs or compute fractions | [`Std.Math.Numerics`](../std/math/numerics.md), [`Std.Math.Rational`](../std/math/rational.md), [`Std.Math.Interpolation`](../std/math/interpolation.md) and [`Std.Math.DifferentialEquations`](../std/math/differentialequations.md) |
| Compute descriptive statistics, linear regression, uncertainty propagation, or probability distributions | [`Std.Math.Statistics`](../std/math/statistics.md) and [`Std.Math.Statistics.Distributions`](../std/math/statistics/distributions.md) |
| Compute DFTs, radix-2 FFTs, spectral windows, decibel metrics, or streaming FIR and biquad filters | [`Std.Math.Transforms`](../std/math/transforms.md) and [`Std.Signal`](../std/signal.md) |
| Convert physical quantities or parse and format values with units | [`Std.Units`](../std/units.md) and [`Std.Units.Text`](../std/units/text.md) |
| Rotate or transform 2D and 3D physical vectors with units | [`Std.Units.Vectors`](../std/units/vectors.md) |
| Use SI quantities in mechanics, gravity, heat, electricity, fluids, optics or acoustics | [`Std.Physics`](../std/physics.md) and [`Std.Physics.Thermodynamics`](../std/physics/domains.md) |
| Parse formulas, calculate molar masses or dilutions, or balance equations | [`Std.Chemistry`](../std/chemistry.md) and [`Std.Chemistry.Stoichiometry`](../std/chemistry/stoichiometry.md) |
| Calculate geodesic distances, bearings or ECEF positions | [`Std.Geography`](../std/geography.md) |
| Apply a datum transformation or a grid shift | [`Std.Geography.Transforms`](../std/geography/transforms.md) |
| Select a locale or format numbers, currencies and times | [`Std.Globalization`](../std/globalization.md) |
| Compare text or change case for a locale | [`Std.Globalization.Collation`](../std/globalization.md#comparison-and-casing) |
| Read the preferred language tag | [`Std.Globalization.Host`](../std/globalization.md#host-discovery) |
| Translate messages with named arguments and plural forms | [`Std.Globalization.Messages`](../std/globalization/messages.md) |
| Search by Unicode script or word boundary | [`Std.Text.Regex`](../std/text/regex.md#unicode-text-mode) |
| Convert time scales, rotate celestial frames or propagate orbits | [`Std.Astronomy`](../std/astronomy.md) |
| Read planetary states, Earth orientation data or IAU rotations | [`Std.Astronomy.Ephemeris`](../std/astronomy/data.md), [`Std.Astronomy.Tables`](../std/astronomy/data.md), [`Std.Astronomy.Orientation`](../std/astronomy/data.md) |
| Parse numbers or JSON, normalize Unicode, or match a pattern | [`Std.Text`](../std/README.md) |
| Convert UTF-16, UTF-32, Latin-1 or Windows-1252 incrementally | [`Std.Text.Codecs`](../std/text/codecs.md) |
| Write routines, borrow with `var`, capture values, or add contracts | [Functions](functions.md) |
| Define types, including recursive types, or organize them in units | [Types and units](types.md) |
| Declare a constraint, satisfy it with a record, or iterate over your own type | [User-defined constraints](../language/types/constraints.md) |
| Match values, propagate errors, or manage resources | [Patterns, errors and resources](patterns-errors.md) |
| Transfer a byte range through a borrowed handle | [`Std.Io.Streams.Transfer`](../std/io/streams/transfer.md) |
| Transform compressed bytes or read CSV and JSON Lines | [`Std.Compress.Streams`](../std/compress/streams.md), [`Std.Compress.Streams.Records`](../std/compress/streams.md#records) |
| Buffer or copy a bounded stream | [`Std.Io.Streams.Readers`](../std/io/streams/readers.md), [`Std.Io.Streams.Writers`](../std/io/streams/writers.md) |
| Split fields or keep a bounded result in memory | [`Std.Io.Streams.Delimited`](../std/io/streams/delimited.md), [`Std.Io.Streams.Memory`](../std/io/streams/memory.md) |
| Read or patch independent byte ranges with `File.Share` | [`Std.Io.Fs.File.Share`](../std/io/fs/file.md#positional-access) |
| Choose parallel math, array generation, bounded files or child processes | [Parallel operations](parallel.md) |
| Generate secure random bytes or hash data and files | [`Std.Crypto.Random`](../std/crypto/random.md) and [`Std.Crypto.Hash`](../std/crypto/hash.md) |
| Verify signed callbacks before parsing JSON | [`Std.Net.Http.Server`](../std/net/http/server.md) and [`Std.Crypto.Hmac`](../std/crypto/hmac.md) |
| Resolve a host name to numeric IP addresses | [`Std.Net.Dns`](../std/net/dns.md) |
| Exchange TCP bytes or send and receive UDP datagrams | [`Std.Net.Sockets`](../std/net/sockets.md) |
| Read and write concurrently | [`Std.Net.Sockets`](../std/net/sockets.md#sharing-a-socket-between-tasks). Join `ShareTcp` or `ShareUdp` users before closing the socket. |
| Connect to an authenticated TLS server | [`Std.Net.Tls`](../std/net/tls.md) |
| Run one TLS reader and one writer with `Tls.Share` | [`Std.Net.Tls.Share`](../std/net/tls.md#duplex-transfers) |
| Exchange duplex messages over ws or wss | [`Std.Net.WebSocket`](../std/net/websocket.md) |
| Parse a URI or resolve a relative link | [`Std.Net.Uri`](../std/net/uri.md) |
| Stream HTTP uploads, handle early responses, time out or cancel requests | [`Std.Net.Http`](../std/net/http.md) |
| List models, stream chat, use tools, check JSON answers or embed text | [`Std.Ai.OpenAi`](../std/ai/openai.md) for OpenAI-compatible servers |
| Start, cancel, and join tasks while other code runs | [`Std.Execution.Tasks`](../std/execution/tasks.md) |
| Handle pending reads, cancellation and partial writes | [`Std.Execution.Tasks.Cancel`](../std/execution/tasks.md#cancellation-during-io) |
| Pass values between tasks | [`Std.Execution.Mailboxes`](../std/execution/mailboxes.md) |
| Share a collection between tasks | [`Std.Execution.Actors`](../std/execution/actors.md) |
| Pump stdin while draining stdout and stderr | [`Std.Process.Child.Share`](../std/process/child.md#independent-streams). Start both readers first. Close stdin before joining. |
| Use pipes from tasks | [`Std.Io.Pipes.Share`](../std/io/pipes.md#task-scheduling) for named connections and [`Std.Io.Pipes.ShareStream`](../std/io/pipes.md#anonymous-streams) for one anonymous end. |
| Start child processes, redirect streams, or attach a pseudoterminal | [`Std.Process.Child`](../std/process/child.md) |
| Connect two child processes or start a program that outlives the caller | [`Std.Io.Pipes`](../std/io/pipes.md#anonymous-streams) and [`Std.Process.Child.StartDetached`](../std/process/child.md#detached-launch) |
| Handle termination requests | [`Std.Process.Signals`](../std/process/signals.md) |
| Refer to a value without keeping it alive, or configure reference counting | [`Std.Memory`](../std/memory.md) and [heap settings](../program-structure/compiler/native-heap.md#heap-settings) |
| Verify a GUI or TUI control | [Behavior matrix](../std/ui/behavior.md) <!-- repository-only --> |
| Choose a GUI or TUI control | [UI handbook](../std/ui/README.md) and [widget inventory](../std/ui/inventory.md) <!-- repository-only --> |
| Create a widget or adapt a control to a terminal | [Widget skill](../../../.agents/skills/fpas-widget/SKILL.md) <!-- repository-only --> |
| Audit or integrate a changed CUI API | [CUI update skill](../../../.agents/skills/fpas-cui-update/SKILL.md) <!-- repository-only --> |
| Check or report a CUI defect | [CUI upstream skill](../../../.agents/skills/cui-upstream/SKILL.md) and [bug list](../../future/cui-upstream-bugs.md) <!-- repository-only --> |
| Draw styled terminal text | [`Std.Ui.Tui`](../std/ui/tui.md) |
| Draw a desktop view inside a CUI test frame | [GUI test guide](../std/ui/gui/host.md#verification) |
| Step through a real window with direct CUI input | [`Std.Test.Gui.RunWindow`](../std/ui/gui/testing.md#step-through-a-window) |
| Check OS input and focus changes | [`Std.Test.Gui.Window`](../std/ui/gui/testing.md#os-window-tests) |
| Send keys, mouse events, or resize a terminal executable | [Terminal test guide](../program-structure/cli/terminal-testing.md) |
| Compose terminal menus, tabs, status bars, tables, panels or charts | [`Std.Ui.Tui.Views`](../std/ui/tui/compositions.md) |
| Edit one or more lines in a terminal | [`Std.Ui.Tui.Editor`](../std/ui/tui/editor.md) |
| Lay out terminal views or inspect rendered cells | [`Std.Ui.Tui.Views`](../std/ui/tui/layout.md) and [`Std.Ui.Tui.Frames`](../std/ui/tui/frames.md) |
| Drive a model, message queue, and deferred work | [MVU](../std/ui/mvu.md) |
| Run streaming jobs and subscriptions | [`Std.Ui.Mvu.Runner`](../std/ui/mvu/runner.md) |
| Embed a child desktop view and scope its focus | [`Std.Ui.Gui.Views`](../std/ui/gui/views.md) |
| Arrange desktop views in boxes, responsive grids, and split panes | [`Std.Ui.Gui.Layout`](../std/ui/gui/layout.md) |
| Build a responsive sidebar, drawer, or command palette | [`Std.Ui.Gui.Navigation`](../std/ui/gui/navigation.md) |
| Add tabs, ancestor links, page buttons or steps | [`Std.Ui.Gui.Views.View.Tabs`](../std/ui/gui/navigation.md#page-navigation) |
| Add selection rows, sliders, chips or ratings | [`Std.Ui.Gui.Selection`](../std/ui/gui/selection.md) |
| Edit labeled text, tags and codes or pick typed values | [`Std.Ui.Gui.Inputs`](../std/ui/gui/inputs.md) |
| Run a desktop MVU session | [Desktop host](../std/ui/gui/host.md) |
| Handle window events and confirm closing | [`Std.Ui.Gui.Events.Subscriptions`](../std/ui/gui/subscriptions.md) |
| Run an interactive MVU terminal application | [`Std.Ui.Tui.Host`](../std/ui/tui/host.md) |
| Test an MVU model, layout, or focus in process | [`Std.Ui.Tui.Headless`](../std/ui/tui/host.md#headless-sessions) |
| Call a shared C library or choose sources by target | [C imports](../language/functions/c-imports.md) and [target directives](../language/basics/target-directives.md) |
| Pass typed pointers, C structs, or buffers to a C library | [`Std.Interop.C`](../std/interop-c.md) and [fixed arrays](../language/types/arrays.md#fixed-arrays) |
| Discover annotations or declare tests | [`Std.Reflection`](../std/reflection.md) and [testing](../program-structure/cli/testing.md) |
| Build, check, format, test, debug, profile, or inspect source | [Tooling and CLI](tooling.md) |
| Change documentation or verify examples and links | [Documentation skill](../../../.agents/skills/fpas-docs-ste/SKILL.md) <!-- repository-only --> |
