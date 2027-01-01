# Standard library

The native SDK supplies the `Std` namespace. Give each unit a [`uses` alias](../program-structure/projects/units.md),
such as `uses Std.Console as Console;`. The compiler loads source units from
`std/` beside `fpas`. Use `--std-root DIR` to select another directory.
The [namespace policy](../../specs/std-namespaces.md) defines names and placement.
Return to the [Pascal handbook](../README.md) for language and compiler topics.

## Choose by task

| Task | Start here |
| --- | --- |
| Select a collection or traverse a snapshot | [Collections](collections/README.md), [iterators](collections/iterators.md) |
| Compose functions or reuse a computed value by key | [Functions](functional/functions.md), [memoization](functional/memo.md) |
| Stop a transformation at the first absence or failure | [Options](functional/options.md), [results](functional/results.md) |
| Mix sound effects or stream a WAV, MP3 or FLAC file | [Device playback](audio/device.md), [WAV decoder](audio/wav.md), [MP3 decoder](audio/mp3.md), [FLAC decoder](audio/flac.md), [file streaming](audio/session.md#stream-an-audio-file) |
| Read a file and parse its contents | [File](io/fs/file.md), [JSON](text/json.md), [numeric parsing](text/parse.md) |
| Convert UTF-16, UTF-32, Latin-1 or Windows-1252 to and from strings | [Text codecs](text/codecs.md) |
| Process a compressed download | [Stream transformations](compress/streams.md), [CSV rows and JSON Lines](compress/streams.md#records) |
| Connect programs with a pipeline | [Anonymous streams](io/pipes.md#anonymous-streams), [child stream redirection](process/child.md#stream-redirection) |
| Fetch data from a web server | [HTTP](net/http.md), [URI references](net/uri.md) |
| Chat with a local model or embed text | [OpenAI-compatible client](ai/openai.md) |
| Coordinate workers and isolate shared state | [Tasks](execution/tasks.md), [mailboxes](execution/mailboxes.md), [atomic cells](execution/atomics.md), [actors](execution/actors.md) |
| Choose a random generator | [Reproducible samples](math/random.md), [secure bytes](crypto/random.md) |
| Solve dense linear systems or least-squares problems | [Std.Math.Linear.Dense](math/linear/dense.md) |
| Integrate, find roots, interpolate, solve ODEs, or compute exact fractions | [Std.Math.Numerics](math/numerics.md), [Std.Math.Rational](math/rational.md), [Std.Math.Interpolation](math/interpolation.md), [Std.Math.DifferentialEquations](math/differentialequations.md) |
| Compute summary statistics, regression, uncertainty propagation, or probability distributions | [Std.Math.Statistics](math/statistics.md), [Std.Math.Statistics.Distributions](math/statistics/distributions.md) |
| Compute DFTs, radix-2 FFTs, spectral windows, decibel metrics, or streaming FIR and biquad filters | [Std.Math.Transforms](math/transforms.md), [Std.Signal](signal.md) |
| Convert an instant to local time | [Clocks](time.md), [calendar](time/calendar.md), [time zones](time/zones.md) |
| Convert physical quantities, parse unit text, or transform physical vectors | [Physical quantities](units.md), [unit text](units/text.md), [Std.Units.Vectors](units/vectors.md) |
| Compute classical physics, orbits, thermodynamics, circuits, fluids, optics, or acoustics | [Constants, mechanics, and gravity](physics.md), [domain physics](physics/domains.md) |
| Look up elements or isotopes, parse formulas, calculate molar mass or dilutions, or balance equations | [Std.Chemistry](chemistry.md), [Std.Chemistry.Stoichiometry](chemistry/stoichiometry.md) |
| Compute spherical great-circle or ellipsoidal geodesic distances, bearings, and ECEF positions | [Std.Geography](geography.md) |
| Transform datums or interpolate a shift grid | [Std.Geography.Transforms](geography/transforms.md) |
| Format numbers and dates for a language | [Std.Globalization](globalization.md) |
| Compare text and change case for a language | [Std.Globalization.Collation](globalization.md#comparison-and-casing) |
| Read the preferred language tag | [Std.Globalization.Host](globalization.md#host-discovery) |
| Translate a message with an integer count | [Std.Globalization.Messages](globalization/messages.md) |
| Match Unicode scripts and word boundaries | [Std.Text.Regex](text/regex.md#unicode-text-mode) |
| Convert astronomical time scales, rotate celestial frames, or propagate two-body orbits | [Std.Astronomy](astronomy.md) |
| Build an interactive application | [Terminal events](console.md#interactive-terminal), [UI handbook](ui/README.md) |
| Drive a native window and present a color | [Window events](ui/window/events.md), [Vulkan example](graphics/vulkan/example.md) |
| Draw a pixel art scene and select a tile | [Texture example](graphics/texture.md), [pixel coordinates](graphics/coordinates.md) |
| Select a map cell or place a building across regions | [Tile maps](game/tilemap.md), [projections](game/projection.md), [placement](game/regions.md) |
| Land on a platform and stop at a wall | [Movement and collisions](game/physics2d.md), [Night Mail delivery](game/jump.md) |
| Highlight reachable cells and follow the cheapest route | [Navigation](game/navigation.md), [Travel across Lantern Isles](game/travel.md) |
| Draw a game HUD and handle a modal dialog | [Game controls](game/ui.md), [Input and focus](game/ui-input.md), [Harbor Lights](game/harbor.md) |

## Find a unit

Run `fpas doc Std` to list the public units in your SDK.
Run `fpas doc Std.Console` to see a unit's public declarations.
Use `fpas doc --search ReadText` to find a routine across units.

Build and run the [standard library examples](../../../examples/std/README.md). <!-- repository-only -->

| Unit | Purpose |
| --- | --- |
| [Std.Ai.OpenAi](ai/openai.md) | List models, stream chat, request tool calls and structured answers, and embed text |
| [Std.Archive.Tar](archive/tar.md) | Read, write, and safely extract USTAR and bounded PAX TAR archives |
| [Std.Archive.Zip](archive/zip.md) | Inspect, read, write, and safely extract single-volume ZIP32 archives |
| [Std.Astronomy](astronomy.md) | Astronomical time scales, Julian Dates, celestial frames, spherical directions, and two-body orbit propagation |
| [Std.Astronomy.Ephemeris, Orientation and Tables](astronomy/data.md) | Offline SPK states, IAU rotations and IERS time data |
| [Std.Audio](audio.md) | Mix clips offline or use a [session](audio/session.md) for native or simulated output |
| [Std.Bytes](bytes.md) | Build a packed byte buffer |
| [Std.Bytes.Binary](bytes/binary.md) | Read and write checked multi-byte integers, float bit patterns and bounded ranges |
| [Std.Bytes.Scan](bytes/scan.md) | Find the next occurrence of either of two bytes |
| [Std.Bytes.Xxh64](bytes/xxh64.md) | Compute an XXH64 checksum for a byte range or a stream |
| [Std.Chemistry.Elements](chemistry.md#stdchemistryelements) | Pinned IUPAC CIAAW 2024 element catalogue (Z = 1..118) with interval, uncertainty, and missing weights |
| [Std.Chemistry.Formula](chemistry.md#stdchemistryformula) | Parse neutral formulas, ions and hydrates with nested groups and safety limits |
| [Std.Chemistry.Isotopes](chemistry.md#stdchemistryisotopes) | Curated offline nuclide catalogue with separate CIAAW 2024 abundances and AME2020 masses |
| [Std.Chemistry.MolarMass](chemistry.md#stdchemistrymolarmass) | Relative formula mass and typed molar mass with interval bounds, uncertainty propagation, and isotope mode |
| [Std.Chemistry.Solutions](chemistry.md#stdchemistrysolutions) | Typed amount and mass concentrations, conversions, and ideal dilutions |
| [Std.Chemistry.Stoichiometry](chemistry/stoichiometry.md) | Exact rational Gauss-Jordan balancing of neutral and ionic equations with conservation checks |
| [Std.Collections units](collections/README.md) | Select arrays, views, dictionaries, lists, maps, queues, sets, or trees |
| [Std.Compress.Deflate](compress/deflate.md) | Compress and decompress raw RFC 1951 DEFLATE streams in chunks |
| [Std.Compress.Gzip](compress/gzip.md) | Compress and decompress RFC 1952 gzip streams in chunks |
| [Std.Compress.Streams](compress/streams.md) | Transform bytes or publish a verified file |
| [Std.Compress.Streams.Records](compress/streams.md#records) | Read CSV rows or JSON Lines from compressed input |
| [Std.Compress.Zlib](compress/zlib.md) | Compress and decompress RFC 1950 zlib streams with Adler-32 checks |
| [Std.Compress.Zstd](compress/zstd.md) | Compress and decompress RFC 8878 Zstandard frames in chunks |
| [Std.Console](console.md) | Standard text output and interactive terminal sessions |
| [Std.Crypto.Hash](crypto/hash.md) | Compute SHA-256 of bytes or a file |
| [Std.Crypto.Hmac](crypto/hmac.md) | Authenticate bytes with HMAC-SHA-256 |
| [Std.Crypto.Random](crypto/random.md) | Read cryptographically secure random bytes |
| [Std.Db.Sqlite](db/sqlite.md) | Open SQLite 3 databases and run typed queries and transactions |
| [Std.Diagnostics.Benchmark](diagnostics/benchmark.md) | Calibrate paired benchmarks, compute ratios and serialize versioned JSON reports |
| [Std.Diagnostics.Log](diagnostics/log.md) | Emit structured text or JSON Lines log events with filtering and redaction |
| [Std.Diagnostics.Trace](diagnostics/trace.md) | Track monotonic trace spans with nonzero IDs and explicit task context |
| [Std.Encoding.Base32](encoding/base32.md) | Encode and decode RFC 4648 Base32 in chunks |
| [Std.Encoding.Base64](encoding/base64.md) | Encode and decode Base64 in chunks |
| [Std.Encoding.Csv](encoding/csv.md) | Read and write RFC 4180 CSV and TSV streams with optional headers |
| [Std.Encoding.Hex](encoding/hex.md) | Encode and decode hexadecimal ASCII bytes in chunks |
| [Std.Encoding.Toml](encoding/toml.md) | Parse and write TOML 1.0 documents with typed date/time and float nodes |
| [Std.Encoding.Xml](encoding/xml.md) | Read and write XML 1.0 UTF-8 events with namespace tracking |
| [Std.Encoding.Yaml](encoding/yaml.md) | Parse and write a strict single-document YAML 1.2 subset |
| [Std.Execution.Actors](execution/actors.md) | Isolate mutable state in scoped stackless actors |
| [Std.Execution.Atomics](execution/atomics.md) | Share integer cells across workers and FPASM kernels |
| [Std.Execution.Barrier](execution/barrier.md) | Coordinate tasks with one-shot latches and cyclic barriers |
| [Std.Execution.Dispatchers](execution/dispatchers.md) | Run bound actors on an application-controlled thread |
| [Std.Execution.Mailboxes](execution/mailboxes.md) | Pass values between tasks through bounded queues |
| [Std.Execution.Mutex](execution/mutex.md) | Provide FIFO, non-reentrant mutual exclusion with scoped guards |
| [Std.Execution.Semaphore](execution/semaphore.md) | Bound concurrent access with FIFO counting semaphores |
| [Std.Execution.SingleFlight](execution/singleflight.md) | Deduplicate concurrent keyed calls across tasks |
| [Std.Execution.Tasks](execution/tasks.md) | Start, cancel, and join tasks in a scope |
| [Std.Execution.Threads](execution/threads.md) | Run scoped work on explicit OS threads |
| [Std.Execution.Timers](execution/timers.md) | Wait for elapsed time or defer a cancellable timer |
| [Std.Functional.Functions](functional/functions.md) | Compose two unary functions in call order |
| [Std.Functional.Memo](functional/memo.md) | Store successful results in a caller-owned dictionary |
| [Std.Functional.Options](functional/options.md) | Chain optional values and collect present items |
| [Std.Functional.Results](functional/results.md) | Chain results, convert causes and collect successes |
| [Std.Game](game.md) | Advance fixed ticks or explicit turns, [restore checkpoints](game.md#save-a-step) and replay ordered effects |
| [Std.Game.Animation](game/animation.md) | Select repeating or one-shot atlas frames by tick |
| [Std.Game.Camera2D](game/camera2d.md) | Follow a target, scroll layers and map pointer coordinates back to the world |
| [Std.Game.Desktop](game/desktop.md) | Run a native game window with 2D graphics and optional sound |
| [Std.Game.Host](game/host.md) | Schedule steps, collect worker results and deliver live effects once |
| [Std.Game.Navigation](game/navigation.md) | Find minimum-cost routes and movement ranges on square and axial hexagonal grids |
| [Std.Game.Physics2D](game/physics2d.md) | Apply gravity and move a body through solid tiles and platforms in one fixed tick |
| [Std.Game.Scene2D](game/scene2d.md) | Place sprites, repeat layers, pick HUD regions and [adjust sound](game/sound.md) |
| [Std.Game.Tilemap](game/tilemap.md) | Project square and hexagonal grids, store cell layers and manage [resident regions](game/regions.md) |
| [Std.Game.Ui](game/ui.md) | Draw game controls and route input through the displayed layout before the world |
| [Std.Geography](geography.md) | Geographic coordinates, spherical great-circle solvers, Karney (2013) geodesics, and ECEF positions |
| [Std.Geography.Transforms](geography/transforms.md) | Explicit Helmert transformations and angular grid shifts |
| [Std.Globalization](globalization.md) | Locale selection, numbers, currency, date, time and integer plurals |
| [Std.Globalization.Collation](globalization.md#comparison-and-casing) | Locale-specific comparison, versioned sort keys and casing |
| [Std.Globalization.Host](globalization.md#host-discovery) | Explicit host locale discovery |
| [Std.Globalization.Messages](globalization/messages.md) | Checked translations, named arguments and integer plural forms |
| [Std.Graphics](graphics.md) | Upload RGBA textures, draw ordered sprites and map pointer input to world pixels |
| [Std.Graphics.Jpeg](graphics/jpeg.md) | Decode baseline and progressive JPEG files into opaque RGBA8 images |
| [Std.Graphics.Png](graphics/png.md) | Decode sequential and Adam7 static PNG files into bounded RGBA8 images |
| [Std.Graphics.TrueType](graphics/truetype.md) | Load a local font, inspect glyphs and bake a coverage atlas without a device |
| [Std.Graphics.Vulkan](graphics/vulkan.md) | Select a device and present a solid color in a native window |
| [Std.Interop.C](interop-c.md) | Describe C types and use C memory |
| [Std.Io.Fs](io/fs.md) | Filesystem metadata and the common I/O error type |
| [Std.Io.Fs.File](io/fs/file.md) | Read, write, copy, move, and delete files |
| [Std.Io.Fs.Link](io/fs/link.md) | Read symbolic links and create symbolic or hard links |
| [Std.Io.Fs.Mapping](io/fs/mapping.md) | Map regular file byte ranges into scoped read-only or writable owners |
| [Std.Io.Fs.Directory](io/fs/directory.md) | Traverse, filter, copy, rename, and delete directory trees |
| [Std.Io.Fs.Path](io/fs/path.md) | Manipulate POSIX and Windows paths and resolve native paths |
| [Std.Io.Fs.Resolve](io/fs/resolve.md) | Resolve destinations that do not yet exist |
| [Std.Io.Fs.Temp](io/fs/temp.md) | Create temporary files and directories with scoped cleanup |
| [Std.Io.Fs.Watch](io/fs/watch.md) | Watch a directory or compare snapshots of its tree |
| [Std.Io.Streams](io/streams.md) | Open standard streams and read UTF-8 lines from files or pipes |
| [Std.Io.Streams.Delimited](io/streams/delimited.md) | Split fields and byte lines across blocks |
| [Std.Io.Streams.Memory](io/streams/memory.md) | Read a memory range or collect bounded output |
| [Std.Io.Streams.Readers](io/streams/readers.md) | Read exact lengths, limit input and copy bytes |
| [Std.Io.Streams.Transfer](io/streams/transfer.md) | Read and write byte ranges with synchronous callbacks and one deadline |
| [Std.Io.Streams.Writers](io/streams/writers.md) | Buffer output and retry pending bytes |
| [Std.Io.Pipes](io/pipes.md) | Transfer bytes between local processes |
| [Std.Math](math.md) | Calculate with real numbers |
| [Std.Math.BigInteger](math/biginteger.md) | Arbitrary-precision signed integers with bounded resource limits |
| [Std.Math.Bits](math/bits.md) | Count, rotate and reverse bits in a 64-bit word |
| [Std.Math.Complex](math/complex.md) | Complex arithmetic, polar coordinates, powers and trigonometry |
| [Std.Math.DifferentialEquations](math/differentialequations.md) | Explicit Euler, RK4, and adaptive Dormand–Prince RK45 initial-value ODE solvers |
| [Std.Math.Integer](math/integer.md) | Choose checked or wrapping integer arithmetic |
| [Std.Math.Interpolation](math/interpolation.md) | Piecewise linear interpolation, cubic splines, and 1D and 2D Bézier curves |
| [Std.Math.Linear](math/linear.md) | 2D/3D/4D `float64` vectors, 3x3/4x4 matrices, and quaternions |
| [Std.Math.Linear.Dense](math/linear/dense.md) | Runtime-sized contiguous `float64` vectors, rectangular matrices, LU, QR, Cholesky, [symmetric eigenvalues and SVD](math/linear/spectral.md) |
| [Std.Math.Linear.Sparse](math/linear/sparse.md) | Compressed sparse rows and matrix-vector products |
| [Std.Math.Numerics](math/numerics.md) | Compensated summation, checked `LogGamma`, calculus, minimization, and damped Newton solvers |
| [Std.Math.Random](math/random.md) | Generate reproducible samples from a seed |
| [Std.Math.Rational](math/rational.md) | Exact canonical bounded `int64` `Fraction` and arbitrary-precision `BigFraction` rational numbers |
| [Std.Math.Statistics](math/statistics.md) | Descriptive statistics, streaming variance, quantiles, correlation, linear regression, and uncertainty propagation |
| [Std.Math.Statistics.Distributions](math/statistics/distributions.md) | Uniform, normal, and binomial distributions with direct tail evaluation and seeded sampling |
| [Std.Math.Transforms](math/transforms.md) | Exact direct DFTs and radix-2 FFTs over split-component complex buffers |
| [Std.Memory](memory.md) | Weak references that do not keep their targets alive |
| [Std.Memory.Shared](memory/shared.md) | Share bounded, user-scoped memory regions across processes |
| [Std.Net.Dns](net/dns.md) | Resolve host names to IP addresses with the system resolver |
| [Std.Net.Http](net/http.md) | Send HTTP and HTTPS requests with bounded buffering or streaming |
| [Std.Net.Http.Multipart](net/http/multipart.md) | Stream form fields and files |
| [Std.Net.Http.Server](net/http/server.md) | Receive HTTP/1.1 requests and signed callbacks |
| [Std.Net.Http.Sse](net/http/sse.md) | Decode server-sent events |
| [Std.Net.WebSocket](net/websocket.md) | Exchange bounded text and binary messages over ws and wss |
| [Std.Net.Sockets](net/sockets.md) | Exchange TCP bytes and UDP datagrams |
| [Std.Net.Tls](net/tls.md) | Connect to or accept a TLS peer |
| [Std.Net.Uri](net/uri.md) | Parse URI references and resolve relative links |
| [Std.Net.Uri.Paths](net/uri.md#resolve-a-relative-reference) | Merge URI paths and remove dot segments |
| [Std.Net.Uri.Syntax](net/uri.md#check-a-component) | Validate URI components, schemes and IP literals |
| [Std.Physics.Acoustics](physics/domains.md#stdphysicsacoustics) | Wave relations, ideal-gas sound speed, and non-relativistic Doppler shift |
| [Std.Physics.Constants](physics.md#stdphysicsconstants) | Pinned NIST CODATA 2022 constants and metadata |
| [Std.Physics.Electricity](physics/domains.md#stdphysicselectricity) | DC Ohm's law, power, series/parallel resistance, and voltage dividers |
| [Std.Physics.Fluids](physics/domains.md#stdphysicsfluids) | Hydrostatic pressure, buoyancy, volumetric flow rate, and continuity |
| [Std.Physics.Gravity](physics.md#stdphysicsgravity) | Two-body Newtonian gravity, potential energy, orbital speed, escape speed, and specific energy |
| [Std.Physics.Mechanics](physics.md#stdphysicsmechanics) | 1D/3D kinematics, dynamics, momentum, impulse, work, energy, power, torque, and friction |
| [Std.Physics.Optics](physics/domains.md#stdphysicsoptics) | Reflection, Snell's law, total internal reflection, critical angle, and thin lenses |
| [Std.Physics.Thermodynamics](physics/domains.md#stdphysicsthermodynamics) | Sensible heat, ideal-gas relations, pressure ratio, and steady 1D conduction |
| [Std.Process](process.md) | Arguments, environment variables, platform, executable path, and exit status |
| [Std.Process.Child](process/child.md) | Start, stop, observe, and collect child processes |
| [Std.Process.CommandLine](process/commandline.md) | Command-line parsing and generated help |
| [Std.Process.Directories](process/directories.md) | Look up standard user and temporary directory paths |
| [Std.Process.EnvironmentVariables](process/environmentvariables.md) | Capture a sorted, read-only snapshot of process environment variables |
| [Std.Process.Signals](process/signals.md) | Subscribe to the current process's termination requests |
| [Std.Reflection](reflection.md) | Type and member descriptors, annotation policies and lookup |
| [Std.Signal](signal.md) | Sample layouts, windows, spectral metrics, linear convolution, and streaming FIR and biquad filters |
| [Std.Test](test.md) | Test annotations, typed cases, and discovery |
| [Std.Test.Assert](test/assert.md) | Typed assertions and structured failures |
| [Std.Test.Gui](ui/gui/testing.md) | Step through a view with or without a window and inspect messages and layout |
| [Std.Test.Gui.Window](ui/gui/testing.md#os-window-tests) | Check OS input, focus and window events |
| [Std.Test.Property](test/property.md) | Run deterministic property-based tests with shrinking, JSON replay, and child confirmation |
| [Std.Test.Simulation](test/simulation.md) | Model virtual clocks, randomness, files, paired networks, and cooperative scheduling |
| [Std.Test.Terminal](../program-structure/cli/terminal-testing.md) | Drive a child in a pseudoterminal and assert its screen |
| [Std.Text.Builder](text/builder.md) | Incremental string assembly |
| [Std.Text.Codecs](text/codecs.md) | Encode and decode text in blocks with explicit byte order and size limits |
| [Std.Text.Format](text/format.md) | Format indexed messages, integers, binary floats, and decimal values |
| [Std.Text.Json](text/json.md) | Parse, query, and write UTF-8 JSON |
| [Std.Text.Json.Codec](text/json/codec.md) | Typed JSON codec helpers and `fpas codec json` runtime |
| [Std.Text.Json.Lines](text/json/lines.md) | Read and write individual JSON records |
| [Std.Text.Json.Schema](text/json/schema.md) | Parse, compile, and validate JSON Schema Draft 2020-12 documents |
| [Std.Text.Json.Schema.Builder](text/json/schema.md#building-schemas) | Construct JSON Schema Draft 2020-12 documents from typed builders |
| [Std.Text.Json.Writer](text/json.md#writing) | Build JSON values and serialize them as compact text |
| [Std.Text.Parse](text/parse.md) | Parse Boolean and numeric text at all supported widths |
| [Std.Text.Regex](text/regex.md) | Compile Unicode patterns, capture matches, split, and replace |
| [Std.Text.Strings](text/strings.md) | Search, split, join, and transform UTF-8 text |
| [Std.Text.Unicode](text/unicode.md) | Normalize and case-fold text, and identify grapheme boundaries |
| [Std.Text.Utf8](text/utf8.md) | Checked UTF-8 decoding |
| [Std.Time](time.md) | Read clocks and calculate absolute instants and elapsed durations |
| [Std.Time.Calendar](time/calendar.md) | Work with Gregorian dates, civil times, and ISO weeks |
| [Std.Time.Zones](time/zones.md) | Apply IANA and system time zones and read RFC 3339 timestamps |
| [Std.Ui.Tui](ui/tui.md) | Draw styled terminal rows and clip by display cells |
| [Std.Ui.Tui.Views](ui/tui/layout.md) | Describe rows, columns, boxes, text, buttons and links |
| [Std.Ui.Tui.Editor](ui/tui/editor.md) | Edit one or more lines of text and select complete graphemes |
| [Std.Ui.Tui.Frames](ui/tui/frames.md) | Render a terminal view, route button input, and present cells |
| [Std.Ui.Tui.Host](ui/tui/host.md) | Run an interactive MVU terminal application |
| [Std.Ui.Tui.Headless](ui/tui/host.md#headless-sessions) | Drive an MVU terminal session without a live terminal |
| [Std.Ui.Mvu](ui/mvu.md) | Drive application updates and deferred work from a host |
| [Std.Ui.Mvu.Composition](ui/mvu/composition.md) | Connect a child update to a parent session |
| [Std.Ui.Mvu.Runner](ui/mvu/runner.md) | Execute MVU commands and subscriptions in a task scope |
| [Std.Ui.Gui](ui/gui/host.md) | Open a CUI window and host a desktop MVU session |
| [Std.Ui.Gui.Actions](ui/gui/actions.md) | Configure command buttons, reactions and swipe actions |
| [Std.Ui.Gui.Ai](ui/gui/ai.md) | Describe a conversation, a plan and a message composer |
| [Std.Ui.Gui.Audio](ui/gui/audio.md) | Configure mixer controls and level meters |
| [Std.Ui.Gui.Canvas](ui/gui/canvas.md) | Describe toolbars, boards and node graphs |
| [Std.Ui.Gui.Capture](ui/gui/capture.md) | Accept file drops, profile photos and signatures |
| [Std.Ui.Gui.Charts](ui/gui/charts.md) | Define chart series, value formats and levels |
| [Std.Ui.Gui.Code](ui/gui/code.md) | Display source code and inspect JSON trees |
| [Std.Ui.Gui.Creative](ui/gui/widgets/creative.md) | Edit colors, palettes and output settings |
| [Std.Ui.Gui.Data](ui/gui/data.md) | Configure tables, trees and lists |
| [Std.Ui.Gui.Desktop](ui/gui/widgets/desktop.md) | Arrange documents and dock panels, or send window commands |
| [Std.Ui.Gui.Developer](ui/gui/developer.md) | Inspect traces and graphs, or edit filters and schedules |
| [Std.Ui.Gui.Disclosure](ui/gui/disclosure.md) | Configure expandable content, images and notifications |
| [Std.Ui.Gui.Editors](ui/gui/editors.md) | Edit curves, gradients and timelines |
| [Std.Ui.Gui.Events](ui/gui/subscriptions.md) | Select window events, timers, and close interception |
| [Std.Ui.Gui.Feedback](ui/gui/feedback.md) | Configure alerts, progress indicators and job states |
| [Std.Ui.Gui.Files](ui/gui/files.md) | Browse files, edit project trees and enter commands |
| [Std.Ui.Gui.Grid](ui/gui/grid.md) | Filter and edit rows in a data grid |
| [Std.Ui.Gui.Icons](ui/gui/navigation.md) | Use glyphs from the desktop host's icon font |
| [Std.Ui.Gui.Inputs](ui/gui/inputs.md) | Configure labeled editors, lists, dates and colors |
| [Std.Ui.Gui.Instruments](ui/gui/widgets/instrument.md) | Display measurements, plot samples and edit event times |
| [Std.Ui.Gui.Layout](ui/gui/layout.md) | Configure CUI containers, scrolling, and split panes |
| [Std.Ui.Gui.Mapping](ui/gui/views.md#embed-a-child-view) | Translate messages and scope the IDs of a child view |
| [Std.Ui.Gui.Motion](ui/gui/motion.md) | Configure visual effects and playback controls |
| [Std.Ui.Gui.Navigation](ui/gui/navigation.md) | Set navigation options, themes, accents, and commands |
| [Std.Ui.Gui.Pickers](ui/gui/pickers.md) | Select date ranges, times and values on a scale |
| [Std.Ui.Gui.Planning](ui/gui/planning.md) | Describe boards, schedules and calendars |
| [Std.Ui.Gui.Selection](ui/gui/selection.md) | Configure checks, radio cards and sliders |
| [Std.Ui.Gui.Social](ui/gui/social.md) | Display chats, comments and media |
| [Std.Ui.Gui.Views](ui/gui/views.md) | Describe desktop views and embed child slices |
| [Std.Ui.Window](ui/window.md) | Open a native window, process events and control fullscreen modes |
| [Std.Units](units.md) | Strongly typed SI base, temperature, and derived physical quantities with exact conversions and relations |
| [Std.Units.Text](units/text.md) | Parse, format, and serialize physical quantities in `<number> <symbol>` text |
| [Std.Units.Vectors](units/vectors.md) | Typed 2D and 3D physical positions, free vectors, unit directions, rotations, and rigid frame transforms |
| [Std.Uuid](uuid.md) | Parse, format, compare and generate RFC 9562 UUIDs (versions 4 and 7) |

See [Runtime support](../program-structure/runtime/runtime-support.md) for the host implementation.

[Standard workspace](../../../src/fpas/std/std.workspace) · [Core project](../../../src/fpas/std/core.fpasproj)
