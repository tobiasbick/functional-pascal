# Standard-library namespaces

This page defines names and placement for `Std.*` units.
The [handbook](../pascal/std/README.md) lists available units. The reserved table covers possible additions.

Check this policy before changing a public unit and update its entry in the same change.

## Naming rules

- `Std` is the reserved standard-library root. A third-party library uses its
  own root. See [units and visibility](../pascal/program-structure/projects/units.md).
- Name the domain, then the capability. Examples are `Std.Io.Fs.File` and
  `Std.Text.Utf8`. Add a further segment only when callers use that subdivision
  on its own, as with `Std.Text.Json`.
- A focused domain can be a public unit, as with `Std.Console` and
  `Std.Reflection`. A parent prefix does not require an importable parent unit.
- Use the exact PascalCase spelling in the catalogue below. Use `Fs` for filesystem.
- A name describes the caller's task. It does not encode the source directory,
  the host language, or a native dependency.
- Give each public capability one home. Do not add `Common`, `Utils`, `Helpers`,
  or an extra `Core` layer.
- An import names one unit and requires an explicit alias. Importing a parent
  does not import its children. Sibling units do not share visibility.
- Namespace allocation adds no syntax, wildcard import, or implicit export.
- Keep a version segment only when it selects a distinct supported contract.
  A library release number is not a reason for a versioned name.

## Current public units

The public catalogue is the `exports` list in
[core.fpasproj](../../src/fpas/std/core.fpasproj) and the intrinsic unit
`Std.Process`. Each public unit has one import path.
[std.workspace](../../src/fpas/std/std.workspace) includes the core project.

| Canonical unit | Responsibility |
| --- | --- |
| `Std.Ai.OpenAi` | List models, request text and tool calls, stream assistant turns, check structured answers and embed text |
| [`Std.Archive.Tar`](../pascal/std/archive/tar.md) | Read, write, and safely extract USTAR and bounded PAX TAR archives |
| [`Std.Archive.Zip`](../pascal/std/archive/zip.md) | Inspect, read, write, and safely extract single-volume ZIP32 archives |
| [`Std.Astronomy`](../pascal/std/astronomy.md) | Two-part Julian Dates, time scales (`UTC`/`TAI`/`TT`/`UT1`), celestial frames, spherical directions, and two-body orbit propagation |
| [`Std.Astronomy.Ephemeris`](../pascal/std/astronomy/data.md), [`Std.Astronomy.Orientation`](../pascal/std/astronomy/data.md), [`Std.Astronomy.Tables`](../pascal/std/astronomy/data.md) | Offline ephemerides, Earth orientation, and reference tables |
| [`Std.Audio`](../pascal/std/audio.md) | Mix PCM, decode WAV, MP3 and FLAC files and control native or simulated output |
| `Std.Bytes` | Grow a packed byte buffer |
| [`Std.Bytes.Binary`](../pascal/std/bytes/binary.md) | Read and write checked multi-byte integers, raw float bit patterns and bounded byte ranges |
| [`Std.Bytes.Scan`](../pascal/std/bytes/scan.md) | Find a delimiter in a packed byte array |
| [`Std.Bytes.Xxh64`](../pascal/std/bytes/xxh64.md) | Compute a non-cryptographic checksum for a byte range or stream |
| [`Std.Chemistry.Elements`](../pascal/std/chemistry.md#stdchemistryelements) | Pinned IUPAC CIAAW 2024 element catalogue (Z = 1..118) with interval, uncertainty, and missing weights |
| [`Std.Chemistry.Formula`](../pascal/std/chemistry.md#stdchemistryformula) | Parse neutral formulas, ions and hydrates with nested groups and explicit notation errors |
| [`Std.Chemistry.Isotopes`](../pascal/std/chemistry.md#stdchemistryisotopes) | Curated offline nuclide catalogue with separate CIAAW 2024 abundances and AME2020 masses |
| [`Std.Chemistry.MolarMass`](../pascal/std/chemistry.md#stdchemistrymolarmass) | Relative formula mass and typed molar mass with interval bounds, uncertainty propagation, and isotope mode |
| [`Std.Chemistry.Solutions`](../pascal/std/chemistry.md#stdchemistrysolutions) | Amount and mass concentrations, unit conversions, and ideal dilution calculations |
| [`Std.Chemistry.Stoichiometry`](../pascal/std/chemistry/stoichiometry.md) | Exact rational Gauss-Jordan balancing of neutral and ionic equations with conservation checks |
| `Std.Collections.ArrayDeque` | Add and remove values at either end of a queue |
| `Std.Collections.ArrayList` | Grow and edit an indexed sequence |
| `Std.Collections.Arrays` | Copy slices and apply array algorithms |
| `Std.Collections.ArrayView` | Read a range of an array snapshot |
| `Std.Collections.BitSet` | Store nonnegative indices as packed bits |
| `Std.Collections.Dictionaries` | Read, remove, and enumerate built-in dictionary entries |
| `Std.Collections.Iterators` | Read collection snapshots through cursors |
| `Std.Collections.LinkedHashMap` | Update key-value pairs in insertion order |
| `Std.Collections.LinkedHashSet` | Store distinct values and compute set operations |
| `Std.Collections.LinkedList` | Store a sequence as a chain of links |
| [`Std.Collections.PersistentMap`](../pascal/std/collections/persistentmap.md) | Keep versions of an ordered map |
| [`Std.Collections.PersistentSet`](../pascal/std/collections/persistentset.md) | Keep versions of an ordered set |
| `Std.Collections.PriorityQueue` | Remove values in priority order |
| `Std.Collections.Sequences` | Filter, combine, window, fold and group cursor values |
| `Std.Collections.Tree` | Build and traverse binary tree nodes |
| `Std.Collections.TreeMap` | Update key-value pairs in key order |
| `Std.Collections.TreeSet` | Store distinct values in ascending order |
| [`Std.Compress.Deflate`](../pascal/std/compress/deflate.md) | Compress and decompress raw RFC 1951 DEFLATE streams in one call or in chunks |
| `Std.Compress.Gzip` | Compress and decompress gzip data in one call or in chunks |
| [`Std.Compress.Streams`](../pascal/std/compress/streams.md) | Transform bytes under a deadline and publish verified files |
| [`Std.Compress.Streams.Records`](../pascal/std/compress/streams.md#records) | Read CSV rows and JSON Lines from compressed streams |
| [`Std.Compress.Zlib`](../pascal/std/compress/zlib.md) | Compress and decompress RFC 1950 zlib streams with Adler-32 verification |
| [`Std.Compress.Zstd`](../pascal/std/compress/zstd.md) | Compress and decompress RFC 8878 Zstandard frames in one call or in chunks |
| `Std.Console` | Write printable values and work with terminal sessions, cells, and input |
| `Std.Crypto.Hash` | Compute cryptographic digests of bytes and files |
| `Std.Crypto.Hmac` | Authenticate messages with HMAC-SHA-256 |
| `Std.Crypto.Random` | Get cryptographically secure random bytes from the operating system |
| [`Std.Db.Sqlite`](../pascal/std/db/sqlite.md) | Open SQLite 3 databases and execute typed statements, streaming queries, and transactions |
| [`Std.Diagnostics.Benchmark`](../pascal/std/diagnostics/benchmark.md) | Calibrate, run alternating paired benchmarks, compute ratios and serialize versioned reports |
| [`Std.Diagnostics.Log`](../pascal/std/diagnostics/log.md) | Emit structured text or JSON Lines log events with severity filtering, redaction and serialized destinations |
| [`Std.Diagnostics.Trace`](../pascal/std/diagnostics/trace.md) | Track monotonic trace spans with nonzero IDs, explicit task context and log attachment |
| [`Std.Encoding.Base32`](../pascal/std/encoding/base32.md) | Encode and decode RFC 4648 Base32 |
| `Std.Encoding.Base64` | Encode and decode standard and URL-safe Base64 |
| [`Std.Encoding.Csv`](../pascal/std/encoding/csv.md) | Read and write RFC 4180 CSV and TSV streams with headers and row width policies |
| [`Std.Encoding.Hex`](../pascal/std/encoding/hex.md) | Encode and decode hexadecimal ASCII bytes |
| [`Std.Encoding.Toml`](../pascal/std/encoding/toml.md) | Parse and write TOML 1.0 documents with distinct date/time values and non-finite float tokens |
| [`Std.Encoding.Xml`](../pascal/std/encoding/xml.md) | Stream and write XML 1.0 UTF-8 events with namespace tracking and entity normalization |
| [`Std.Encoding.Yaml`](../pascal/std/encoding/yaml.md) | Parse and write a strict single-document YAML 1.2 configuration subset |
| `Std.Execution.Actors` | Isolate mutable state in scoped stackless actors |
| `Std.Execution.Atomics` | Share aligned integer cells across workers and FPASM kernels |
| [`Std.Execution.Barrier`](../pascal/std/execution/barrier.md) | Coordinate tasks with one-shot latches and cyclic generation barriers |
| `Std.Execution.Dispatchers` | Run bound actors on an application-controlled thread |
| `Std.Execution.Mailboxes` | Pass values between tasks through bounded queues |
| [`Std.Execution.Mutex`](../pascal/std/execution/mutex.md) | Provide FIFO, non-reentrant mutual exclusion with scoped guards |
| [`Std.Execution.Semaphore`](../pascal/std/execution/semaphore.md) | Bound concurrent access with FIFO counting semaphores and scoped permits |
| [`Std.Execution.SingleFlight`](../pascal/std/execution/singleflight.md) | Deduplicate concurrent keyed work across tasks |
| `Std.Execution.Tasks` | Start, cancel, and join tasks in a task scope |
| `Std.Execution.Threads` | Run scoped work on explicit OS threads |
| `Std.Execution.Timers` | Wait for elapsed durations with task cancellation |
| [`Std.Functional.Functions`](../pascal/std/functional/functions.md) | Compose unary functions in call order |
| [`Std.Functional.Memo`](../pascal/std/functional/memo.md) | Cache successful results by key in a caller-owned dictionary |
| [`Std.Functional.Options`](../pascal/std/functional/options.md) | Compose optional values and stop at the first absence |
| [`Std.Functional.Results`](../pascal/std/functional/results.md) | Compose results, convert errors and stop at the first failure |
| [`Std.Game`](../pascal/std/game.md) | Run fixed ticks and explicit turns with ordered input, effects, [checkpoints](../pascal/std/game.md#save-a-step) and headless replay |
| [`Std.Game.Animation`](../pascal/std/game/animation.md) | Select atlas rectangles by tick for repeating and one-shot sequences |
| [`Std.Game.Camera2D`](../pascal/std/game/camera2d.md) | Track targets, zoom, scroll layers and invert displayed coordinates |
| [`Std.Game.Desktop`](../pascal/std/game/desktop.md) | Run the native game loop with a window, 2D drawing and optional playback |
| [`Std.Game.Host`](../pascal/std/game/host.md) | Schedule game updates and deferred actions, and separate replay from live effects |
| [`Std.Game.Navigation`](../pascal/std/game/navigation.md) | Compute routes and movement ranges from passability, directed movement costs and corner rules |
| [`Std.Game.Physics2D`](../pascal/std/game/physics2d.md) | Advance rectangular bodies by one fixed tick and resolve contacts with platforms and tiles |
| [`Std.Game.Scene2D`](../pascal/std/game/scene2d.md) | Order and cull sprites, repeat layers, retain displayed geometry and apply optional [sound limits](../pascal/std/game/sound.md) |
| [`Std.Game.Tilemap`](../pascal/std/game/tilemap.md) | Project square and axial hexagonal cells, select cells, place objects and manage bounded regions |
| [`Std.Game.Ui`](../pascal/std/game/ui.md) | Lay out and draw game controls, route input and turn accepted signals into ordered actions |
| [`Std.Geography`](../pascal/std/geography.md) | Typed geographic coordinates, spherical great-circle solvers, Karney (2013) ellipsoidal geodesics, and ECEF conversions |
| [`Std.Geography.Transforms`](../pascal/std/geography/transforms.md) | Geographic coordinate transformations |
| [`Std.Globalization`](../pascal/std/globalization.md) | Select explicit locales and format numbers, currency and civil time |
| [`Std.Globalization.Collation`](../pascal/std/globalization.md#comparison-and-casing) | Compare text, build sort keys and convert case |
| [`Std.Globalization.Host`](../pascal/std/globalization.md#host-discovery) | Read the preferred language tag from the host |
| [`Std.Globalization.Messages`](../pascal/std/globalization/messages.md) | Validate message catalogues and select translations and plural forms |
| [`Std.Graphics`](../pascal/std/graphics.md) | Draw ordered sprites and convert between world and drawable pixels |
| [`Std.Graphics.Jpeg`](../pascal/std/graphics/jpeg.md) | Decode JPEG bytes without a window or device |
| [`Std.Graphics.Png`](../pascal/std/graphics/png.md) | Decode PNG bytes without a window or device |
| [`Std.Graphics.TrueType`](../pascal/std/graphics/truetype.md) | Load static TrueType faces and bake coverage atlases |
| [`Std.Graphics.Vulkan`](../pascal/std/graphics/vulkan.md) | Present frames on a borrowed native window |
| `Std.Interop.C` | Describe C types and access C memory |
| `Std.Io.Fs` | Filesystem metadata and the shared `IoError` family |
| `Std.Io.Fs.File` | Read, write, copy, move, and delete files |
| `Std.Io.Fs.Link` | Read symbolic links and create symbolic or hard links |
| [`Std.Io.Fs.Mapping`](../pascal/std/io/fs/mapping.md) | Map regular file byte ranges into scoped read-only or writable owners |
| `Std.Io.Fs.Directory` | Create, list, and delete directories |
| `Std.Io.Fs.Path` | POSIX and Windows path operations, including resolution against the working directory |
| `Std.Io.Fs.Resolve` | Resolve planned filesystem paths |
| `Std.Io.Fs.Temp` | Scoped temporary files and directories |
| `Std.Io.Fs.Watch` | Directory change notifications |
| `Std.Io.Streams` | Open standard streams and read UTF-8 lines |
| `Std.Io.Streams.Delimited` | Read fields and byte lines across blocks |
| `Std.Io.Streams.Memory` | Read a memory range or collect bounded output |
| `Std.Io.Streams.Readers` | Read buffered sections and copy byte ranges |
| [`Std.Io.Streams.Transfer`](../pascal/std/io/streams/transfer.md) | Transfer byte ranges through borrowed handles under one deadline |
| `Std.Io.Streams.Writers` | Buffer output and resume short writes |
| `Std.Io.Pipes` | Local connections with byte reads and writes |
| `Std.Math` | Trigonometry, logarithms, powers, and other floating-point functions |
| [`Std.Math.BigInteger`](../pascal/std/math/biginteger.md) | Arbitrary-precision signed integers with bounded resource limits |
| `Std.Math.Bits` | Bit counts, rotations, and reversal on unsigned words |
| `Std.Math.Complex` | Complex arithmetic, polar coordinates and elementary functions |
| [`Std.Math.DifferentialEquations`](../pascal/std/math/differentialequations.md) | Explicit Euler, classical RK4, and adaptive Dormand–Prince RK45 initial-value ODE solvers |
| `Std.Math.Integer` | Exact integer roots, divisibility, and combinatorics |
| [`Std.Math.Interpolation`](../pascal/std/math/interpolation.md) | Piecewise linear interpolation, natural and clamped cubic splines, and 1D and 2D Bézier curves |
| `Std.Math.Linear` | 2D, 3D, and 4D `float64` vectors, 3x3 and 4x4 matrices, and quaternions |
| [`Std.Math.Linear.Dense`](../pascal/std/math/linear/dense.md) | Runtime-sized contiguous `float64` vectors, rectangular matrices, LU, QR, Cholesky, [symmetric eigenvalues and SVD](../pascal/std/math/linear/spectral.md) |
| [`Std.Math.Linear.Sparse`](../pascal/std/math/linear/sparse.md) | Compressed sparse rows and matrix-vector products |
| [`Std.Math.Numerics`](../pascal/std/math/numerics.md) | Compensated summation, checked `LogGamma`, root finding, differentiation, adaptive quadrature, minimization, and damped Newton solvers |
| `Std.Math.Random` | Reproducible pseudorandom numbers with explicit state |
| [`Std.Math.Rational`](../pascal/std/math/rational.md) | Exact canonical bounded `int64` `Fraction` and arbitrary-precision `BigFraction` rational numbers |
| [`Std.Math.Statistics`](../pascal/std/math/statistics.md) | Compensated descriptive statistics, streaming variance, quantiles, correlation, linear regression, and uncertainty propagation |
| [`Std.Math.Statistics.Distributions`](../pascal/std/math/statistics/distributions.md) | Uniform, normal, and binomial probability distributions with direct tails and seeded sampling |
| [`Std.Math.Transforms`](../pascal/std/math/transforms.md) | Exact direct DFTs and radix-2 FFTs over split-component complex buffers |
| `Std.Memory` | Weak references to managed values |
| [`Std.Memory.Shared`](../pascal/std/memory/shared.md) | Share bounded, user-scoped memory regions across processes |
| `Std.Net.Dns` | System name resolution with optional time limits |
| `Std.Net.Http` | Buffered and streaming HTTP and HTTPS clients with deadlines and task cancellation |
| `Std.Net.Http.Multipart` | Produce and receive multipart form data |
| `Std.Net.Http.Server` | Receive HTTP/1.1 requests using the common framing and transport units |
| `Std.Net.Http.Sse` | Read server-sent events |
| `Std.Net.WebSocket` | RFC 6455 client with bounded queues and authenticated TLS |
| `Std.Net.Sockets` | Numeric endpoints, TCP streams, and UDP datagrams |
| `Std.Net.Tls` | TLS client and server streams over TCP |
| `Std.Net.Uri` | URI parsing, resolution, and percent encoding |
| `Std.Net.Uri.Paths` | Merge URI paths and remove dot segments |
| `Std.Net.Uri.Syntax` | Check URI characters, components, schemes and IP literals |
| [`Std.Physics.Acoustics`](../pascal/std/physics/domains.md#stdphysicsacoustics) | Wave relations, ideal-gas sound speed, and non-relativistic Doppler shift |
| [`Std.Physics.Constants`](../pascal/std/physics.md#stdphysicsconstants) | Pinned NIST CODATA 2022 constants with defining versus measured metadata |
| [`Std.Physics.Electricity`](../pascal/std/physics/domains.md#stdphysicselectricity) | DC Ohm's law, electric power, series/parallel resistance, and voltage dividers |
| [`Std.Physics.Fluids`](../pascal/std/physics/domains.md#stdphysicsfluids) | Hydrostatic gauge and absolute pressure, buoyancy, flow rate, and continuity |
| [`Std.Physics.Gravity`](../pascal/std/physics.md#stdphysicsgravity) | Two-body Newtonian gravity, potential energy, orbital speed, escape speed, and specific energy |
| [`Std.Physics.Mechanics`](../pascal/std/physics.md#stdphysicsmechanics) | 1D/3D kinematics, dynamics, momentum, impulse, work, energy, power, torque, and friction |
| [`Std.Physics.Optics`](../pascal/std/physics/domains.md#stdphysicsoptics) | Reflection, Snell's law, total internal reflection, critical angle, and thin lenses |
| [`Std.Physics.Thermodynamics`](../pascal/std/physics/domains.md#stdphysicsthermodynamics) | Sensible heat, ideal-gas relations, pressure ratio, and steady 1D conduction |
| `Std.Process` | Arguments, environment variables, platform, executable path, and exit status |
| `Std.Process.Child` | Start, stop, observe, and collect child processes |
| `Std.Process.CommandLine` | Parse a command line and generate help |
| [`Std.Process.Directories`](../pascal/std/process/directories.md) | Look up standard user and temporary directory paths without creating them |
| [`Std.Process.EnvironmentVariables`](../pascal/std/process/environmentvariables.md) | Capture a sorted, read-only snapshot of process environment variables |
| `Std.Process.Signals` | Subscribe to the current process's termination requests |
| `Std.Reflection` | Type and member descriptors, annotation policies, and lookup |
| [`Std.Signal`](../pascal/std/signal.md) | Sample layouts, windows, spectral metrics, linear convolution, and streaming FIR and biquad filters |
| `Std.Test` | Test annotations, typed cases, and discovery |
| `Std.Test.Assert` | Typed assertions and structured failures |
| `Std.Test.Gui` | Step through a view with direct CUI input and capture each layout, with or without a window |
| `Std.Test.Gui.Window` | Check OS input and window events in a separate process |
| [`Std.Test.Property`](../pascal/std/test/property.md) | Deterministic property-based testing, shrinking, versioned JSON replay, and fresh-process confirmation |
| [`Std.Test.Simulation`](../pascal/std/test/simulation.md) | Deterministic virtual clocks, randomness, files, paired network links, and cooperative scheduling |
| `Std.Test.Terminal` | Pseudoterminal input and screen assertions |
| `Std.Text.Builder` | Assemble a string in parts |
| [`Std.Text.Codecs`](../pascal/std/text/codecs.md) | Convert UTF-16, UTF-32, Latin-1 and Windows-1252 in blocks |
| `Std.Text.Format` | Format indexed messages, integers, binary floats, and decimal values |
| `Std.Text.Json` | Parse, query, and serialize JSON |
| [`Std.Text.Json.Codec`](../pascal/std/text/json/codec.md) | Typed JSON codec helpers and build-time record codec runtime |
| `Std.Text.Json.Lines` | Read and write JSON Lines records |
| `Std.Text.Json.Schema` | Parse, compile, and validate JSON Schema Draft 2020-12 documents |
| `Std.Text.Json.Schema.Builder` | Build JSON Schema Draft 2020-12 documents from typed builders |
| `Std.Text.Json.Writer` | Compose JSON objects and arrays from typed values |
| `Std.Text.Parse` | Read Boolean and numeric text |
| `Std.Text.Regex` | Compile and apply regular expressions |
| `Std.Text.Strings` | Search, split, join, and transform UTF-8 text |
| `Std.Text.Unicode` | Normalization, case mapping, character properties, and grapheme boundaries |
| `Std.Text.Utf8` | Decode UTF-8 and reject invalid sequences |
| `Std.Time` | Read clocks and calculate absolute instants and elapsed durations |
| `Std.Time.Calendar` | Gregorian dates, civil times, calendar arithmetic, and ISO weeks |
| `Std.Time.Zones` | UTC offsets, named and local time zone rules, and RFC 3339 timestamps |
| `Std.Ui.Tui` | Terminal row drawing, styling and display-cell measurement |
| [`Std.Ui.Window`](../pascal/std/ui/window.md) | Native windows, display modes and input for a caller-owned event loop |
| [`Std.Ui.Window.Web`](../pascal/program-structure/compiler/web.md) | Access the browser entry and CUI bridge |
| [`Std.Ui.Tui.Editor`](../pascal/std/ui/tui/editor.md) | Text editing, cursor movement and selection in terminal fields |
| `Std.Ui.Tui.Views` | Declarative terminal views and layout options |
| `Std.Ui.Tui.Frames` | Cell rendering, frame presentation, and visible control routing |
| `Std.Ui.Tui.Host` | Terminal lifetime and interactive MVU event loop |
| `Std.Ui.Tui.Headless` | Shared MVU input routing, focus, and frame snapshots |
| `Std.Ui.Mvu` | Model updates, message delivery, and the lifetime of deferred work |
| `Std.Ui.Mvu.Composition` | Map child commands, subscriptions, and focus into a parent session |
| `Std.Ui.Mvu.Runner` | Run MVU jobs and subscriptions in a task scope |
| `Std.Ui.Gui` | Host an MVU session on the desktop or in a browser |
| `Std.Ui.Gui.Desktop` | Describe menus, tabs, property groups, log lines and desktop commands |
| `Std.Ui.Gui.Editors` | Describe curves, gradients, clips, tracks and timelines |
| `Std.Ui.Gui.Events` | Desktop window event subscriptions and timers |
| `Std.Ui.Gui.Social` | Chat, comments, presence, changing figures, slide and image controls |
| `Std.Ui.Gui.Planning` | Kanban columns, appointments, Gantt tasks and month selections |
| `Std.Ui.Gui.Ai` | Conversation controls, agent plans, sources, suggestions and composer events |
| `Std.Ui.Gui.Canvas` | Toolbar actions, node graphs, boards and image selection for creative views. |
| `Std.Ui.Gui.Creative` | Status tags, sliders, palette controls, aspect ratios, options and seeds. |
| `Std.Ui.Gui.Instruments` | Readouts, dot charts, editable timelines and dot displays. |
| `Std.Ui.Gui.Developer` | Traces, graphs, diagnostics, editors, schedules and shortcuts |
| `Std.Ui.Gui.Files` | File controls, project trees and command input |
| [`Std.Ui.Gui.Files.Web`](../pascal/std/ui/gui/browser-files.md) | Read selected files and request browser exports |
| `Std.Ui.Gui.Audio` | Knobs, faders, level meters and mixer tours |
| `Std.Ui.Gui.Motion` | Text effects, spotlights, loaders, dock, tiles, playback, waveforms and tabs |
| `Std.Ui.Gui.Code` | Code block settings, JSON documents and selection results |
| `Std.Ui.Gui.Grid` | Filter choices, virtual rows, column settings, editors and tree cells |
| `Std.Ui.Gui.Disclosure` | Disclosure controls, images, countdowns and onboarding |
| `Std.Ui.Gui.Feedback` | Feedback styles, tones and job states |
| `Std.Ui.Gui.Mapping` | Translate desktop child messages and scope IDs |
| `Std.Ui.Gui.Actions` | Command labels, reactions and swipe commands |
| `Std.Ui.Gui.Capture` | File drops, profile photos and signature strokes |
| `Std.Ui.Gui.Charts` | Plot series, value formats, storage parts and chart figures |
| `Std.Ui.Gui.Data` | Table columns, sorting and list styles |
| `Std.Ui.Gui.Icons` | Glyphs from the desktop host's icon font |
| `Std.Ui.Gui.Selection` | Check styles, card choices, slider styles and intervals |
| `Std.Ui.Gui.Pickers` | Date ranges, clock values, wheels and scales |
| `Std.Ui.Gui.Inputs` | Field options, selection options, dates and colors |
| `Std.Ui.Gui.Layout` | CUI container, scroll area, card, and split pane options |
| `Std.Ui.Gui.Navigation` | Navigation options, themes, accents, and command descriptors |
| `Std.Ui.Gui.Views` | Declarative desktop views |
| [`Std.Units`](../pascal/std/units.md) | Strongly typed SI base, temperature, and derived physical quantities with exact conversions and cross-quantity relations |
| [`Std.Units.Text`](../pascal/std/units/text.md) | Parse, format, and canonically serialize physical quantities in `<number> <symbol>` text |
| [`Std.Units.Vectors`](../pascal/std/units/vectors.md) | Typed 2D and 3D physical positions, free vectors, unit directions, rotations, and rigid frame transforms |
| [`Std.Uuid`](../pascal/std/uuid.md) | Parse, format, compare and generate UUIDs (versions 4 and 7) |

Diagnostics, generated declarations, and editor lookup must use these paths.

## Units that are not public

The [core manifest](../../src/fpas/std/core.fpasproj) owns the namespace `Std`.
Only that project can import units that are missing from its `exports` list.

| Internal unit | Owner |
| --- | --- |
| `Std.Ai.OpenAi.Answers`, `Std.Ai.OpenAi.Choices`, `Std.Ai.OpenAi.Model`, `Std.Ai.OpenAi.Requests`, `Std.Ai.OpenAi.Responses`, `Std.Ai.OpenAi.Stream`, `Std.Ai.OpenAi.Transport` | `Std.Ai.OpenAi` |
| `Std.Archive.Extract`, `Std.Archive.Paths` | `Std.Archive.Tar` and `Std.Archive.Zip` |
| `Std.Archive.Tar.Format`, `Std.Archive.Tar.Reader`, `Std.Archive.Tar.Writer` | `Std.Archive.Tar` |
| `Std.Archive.Zip.Format`, `Std.Archive.Zip.Reader`, `Std.Archive.Zip.Writer` | `Std.Archive.Zip` |
| `Std.Astronomy.Model`, `Std.Astronomy.TimeScales`, `Std.Astronomy.Frames`, `Std.Astronomy.Orbit` | `Std.Astronomy` |
| `Std.Audio.Device.*`, `Std.Audio.Model`, `Std.Audio.Pcm`, `Std.Audio.Mixer.*`, `Std.Audio.Session.*`, `Std.Audio.Sources`, `Std.Audio.Wav.*` | `Std.Audio` |
| `Std.Bytes.Binary.Codec`, `Std.Bytes.Binary.Words` | `Std.Bytes.Binary` |
| `Std.Bytes.Blocks`, `Std.Bytes.Chunks` | `Std.Bytes` |
| `Std.Bytes.Xxh64.Stripes` | `Std.Bytes.Xxh64` |
| `Std.Db.Sqlite.Errors`, `Std.Db.Sqlite.Native`, `Std.Db.Sqlite.Session`, `Std.Db.Sqlite.Values` | `Std.Db.Sqlite` |
| `Std.Diagnostics.Benchmark.Stats` | `Std.Diagnostics.Benchmark` |
| `Std.Diagnostics.Log.Format`, `Std.Diagnostics.Log.Sink` | `Std.Diagnostics.Log` |
| `Std.Diagnostics.Trace.Id` | `Std.Diagnostics.Trace` |
| `Std.Encoding.Csv.Lexer`, `Std.Encoding.Csv.Writer` | `Std.Encoding.Csv` |
| `Std.Encoding.Toml.DateTime`, `Std.Encoding.Toml.Lexer`, `Std.Encoding.Toml.Parser`, `Std.Encoding.Toml.Writer` | `Std.Encoding.Toml` |
| `Std.Encoding.Xml.Names`, `Std.Encoding.Xml.Reader`, `Std.Encoding.Xml.Writer` | `Std.Encoding.Xml` |
| `Std.Encoding.Yaml.Parser`, `Std.Encoding.Yaml.Scanner`, `Std.Encoding.Yaml.Writer` | `Std.Encoding.Yaml` |
| `Std.Chemistry.Model` | `Std.Chemistry.*` |
| `Std.Collections.LinkedHashMap.Hashing`, `Std.Collections.LinkedHashMap.Order` | `Std.Collections.LinkedHashMap` |
| `Std.Collections.TreeMap.Order` | `Std.Collections.TreeMap` |
| `Std.Compress.Crc32`, `Std.Compress.Deflate.*` | `Std.Compress.Deflate`, `Std.Compress.Gzip`, `Std.Archive.Zip`, and `Std.Graphics.Png` |
| `Std.Compress.Streams.Codecs` | `Std.Compress.Streams` |
| `Std.Compress.Zstd.Decode`, `Std.Compress.Zstd.Dictionary`, `Std.Compress.Zstd.Encode`, `Std.Compress.Zstd.Fse`, `Std.Compress.Zstd.Huffman` | `Std.Compress.Zstd` |
| `Std.Execution.Tasks.Combinators` | `Std.Execution.Tasks` |
| `Std.Graphics.Jpeg.*` | `Std.Graphics.Jpeg` |
| `Std.Graphics.Png.*` | `Std.Graphics.Png` |
| `Std.Graphics.TrueType.*` | `Std.Graphics.TrueType` |
| `Std.Game.Loop.Input`, `Std.Game.Loop.Timing` | `Std.Game` |
| `Std.Game.Loop.Desktop.Platform`, `Std.Game.Loop.Desktop.Presentation`, `Std.Game.Loop.Desktop.Sound` | `Std.Game.Desktop` |
| `Std.Game.Loop.Host.Schedule`, `Std.Game.Loop.Host.Turns` | `Std.Game.Host` |
| `Std.Game.Navigation.Access`, `Std.Game.Navigation.Model`, `Std.Game.Navigation.Search` | `Std.Game.Navigation` |
| `Std.Game.Physics2D.Field`, `Std.Game.Physics2D.Model`, `Std.Game.Physics2D.Solver`, `Std.Game.Physics2D.Sweep` | `Std.Game.Physics2D` |
| `Std.Game.Scene2D.Acoustics`, `Std.Game.Scene2D.Placement` | `Std.Game.Scene2D` |
| `Std.Game.Ui.*` | `Std.Game.Ui` |
| `Std.Geography.Model`, `Std.Geography.Spherical`, `Std.Geography.Geodesic` | `Std.Geography` |
| `Std.Globalization.Catalog`, `Std.Globalization.Model`, `Std.Globalization.Tags` | `Std.Globalization` and its children |
| `Std.Globalization.Messages.Reader`, `Std.Globalization.Messages.Templates` | `Std.Globalization.Messages` |
| `Std.Graphics.Geometry`, `Std.Graphics.Model` | `Std.Graphics` |
| `Std.Graphics.Vulkan.*` | `Std.Graphics.Vulkan` |
| `Std.Interop.C.Libraries` | `Std.Interop.C` |
| `Std.Io.Fs.Mapping.Host` | `Std.Io.Fs.Mapping` |
| `Std.Io.Fs.Path.Roots` | `Std.Io.Fs.Path` |
| `Std.Io.Streams.Ranges` | `Std.Io.Streams.Transfer` |
| `Std.Memory.Shared.Host`, `Std.Memory.Shared.Layout` | `Std.Memory.Shared` |
| `Std.Math.Signs` | `Std.Math` |
| `Std.Math.Linear.Matrices`, `Std.Math.Linear.Quaternions`, `Std.Math.Linear.Vectors` | `Std.Math.Linear` |
| `Std.Math.Linear.Dense.Cholesky`, `Std.Math.Linear.Dense.Eigen`, `Std.Math.Linear.Dense.Jacobi`, `Std.Math.Linear.Dense.Lu`, `Std.Math.Linear.Dense.Ops`, `Std.Math.Linear.Dense.Qr`, `Std.Math.Linear.Dense.Rotation`, `Std.Math.Linear.Dense.Storage`, `Std.Math.Linear.Dense.Svd` | `Std.Math.Linear.Dense` |
| `Std.Math.Numerics.Calculus`, `Std.Math.Numerics.Model`, `Std.Math.Numerics.Optimize`, `Std.Math.Numerics.Summation` | `Std.Math.Numerics` |
| `Std.Math.Statistics.Descriptive`, `Std.Math.Statistics.Model`, `Std.Math.Statistics.Regression`, `Std.Math.Statistics.Uncertainty` | `Std.Math.Statistics` |
| `Std.Math.Transforms.Model`, `Std.Math.Transforms.Fft`, `Std.Math.Transforms.Butterflies` | `Std.Math.Transforms` |
| `Std.Net.Http.Direct`, `Std.Net.Http.Duplex`, `Std.Net.Http.Exchange`, `Std.Net.Http.Proxy`, `Std.Net.Http.Retry` | `Std.Net.Http` |
| `Std.Net.Http.Headers`, `Std.Net.Http.Model`, `Std.Net.Http.Response.Body`, `Std.Net.Http.Response.Head`, `Std.Net.Http.Target`, `Std.Net.Http.Transport`, `Std.Net.Http.Upload`, `Std.Net.Http.Wire` | `Std.Net.Http` |
| `Std.Net.Http.Session`, `Std.Net.Http.Session.Pool`, `Std.Net.Http.Session.Worker` | `Std.Net.Http` |
| `Std.Net.Http.Multipart.Fields`, `Std.Net.Http.Multipart.Reader` | `Std.Net.Http.Multipart` |
| `Std.Net.WebSocket.Challenge`, `Std.Net.WebSocket.Connection`, `Std.Net.WebSocket.Duplex`, `Std.Net.WebSocket.Frames`, `Std.Net.WebSocket.Model`, `Std.Net.WebSocket.Upgrade` | `Std.Net.WebSocket` |
| `Std.Physics.Model` | `Std.Physics.*` |
| `Std.Process.CommandLine.Help` | `Std.Process.CommandLine` |
| `Std.Process.CommandLine.Model` | `Std.Process.CommandLine` |
| `Std.Process.Directories.Host`, `Std.Process.Directories.Select` | `Std.Process.Directories` |
| `Std.Signal.Model`, `Std.Signal.Analysis`, `Std.Signal.Fir`, `Std.Signal.Delay`, `Std.Signal.Biquad` | `Std.Signal` |
| `Std.Test.Gui.Inspection` | `Std.Test.Gui` |
| `Std.Test.Gui.Desktop`, `Std.Test.Gui.Platform` | `Std.Test.Gui.Window` |
| `Std.Test.Property.Choices`, `Std.Test.Property.Process`, `Std.Test.Property.Record`, `Std.Test.Property.Shrink` | `Std.Test.Property` |
| `Std.Test.Simulation.Clock`, `Std.Test.Simulation.Files`, `Std.Test.Simulation.Network`, `Std.Test.Simulation.Random`, `Std.Test.Simulation.Scheduler` | `Std.Test.Simulation` |
| `Std.Test.Terminal.Ansi`, `Std.Test.Terminal.Input`, `Std.Test.Terminal.Screen`, `Std.Test.Terminal.Style` | `Std.Test.Terminal` |
| `Std.Text.Codecs.Units` | `Std.Text.Codecs`, `Std.Process` and `Std.Ui.Window` |
| `Std.Text.Format.Integers`, `Std.Text.Format.Real`, `Std.Text.Format.Scale` | `Std.Text.Format` |
| `Std.Text.Json.Model`, `Std.Text.Json.Reader`, `Std.Text.Json.Tokens` | `Std.Text.Json` |
| `Std.Text.Json.Schema.Builder.Encode`, `Std.Text.Json.Schema.Compiler`, `Std.Text.Json.Schema.Compiler.Core`, `Std.Text.Json.Schema.Compiler.Keywords`, `Std.Text.Json.Schema.Compiler.Scalars`, `Std.Text.Json.Schema.Compiler.State`, `Std.Text.Json.Schema.Decimal`, `Std.Text.Json.Schema.Equal`, `Std.Text.Json.Schema.Format`, `Std.Text.Json.Schema.Model`, `Std.Text.Json.Schema.Pointer`, `Std.Text.Json.Schema.Resolve`, `Std.Text.Json.Schema.Validate`, `Std.Text.Json.Schema.Validate.Containers`, `Std.Text.Json.Schema.Validate.Scalars`, `Std.Text.Json.Schema.Validate.State` | `Std.Text.Json.Schema` |
| `Std.Text.Parse.Input`, `Std.Text.Parse.Magnitude`, `Std.Text.Parse.Real` | `Std.Text.Parse` |
| `Std.Text.Regex.Charset`, `Std.Text.Regex.Compiler`, `Std.Text.Regex.Matcher`, `Std.Text.Regex.Model`, `Std.Text.Regex.Parser`, `Std.Text.Regex.Replacement`, `Std.Text.Regex.Words` | `Std.Text.Regex` |
| `Std.Text.Strings.Scan` | `Std.Text.Strings` |
| `Std.Ui.Gui.Actions.Native`, `Std.Ui.Gui.Actions.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Ai.Composer`, `Std.Ui.Gui.Ai.Native`, `Std.Ui.Gui.Ai.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Audio.Native`, `Std.Ui.Gui.Audio.Voice`, `Std.Ui.Gui.Audio.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Buttons.Menus`, `Std.Ui.Gui.Buttons.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Canvas.Bars.Native`, `Std.Ui.Gui.Canvas.Bars.Widgets`, `Std.Ui.Gui.Canvas.Native`, `Std.Ui.Gui.Canvas.Validation`, `Std.Ui.Gui.Canvas.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Capture.Native`, `Std.Ui.Gui.Capture.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Charts.Native`, `Std.Ui.Gui.Charts.Visualization.Native`, `Std.Ui.Gui.Charts.Visualization.Series`, `Std.Ui.Gui.Charts.Visualization.Widgets`, `Std.Ui.Gui.Charts.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Code.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Creative.Native`, `Std.Ui.Gui.Creative.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Cui.Bindings`, `Std.Ui.Gui.Cui.Core`, `Std.Ui.Gui.Cui.Editors`, `Std.Ui.Gui.Cui.EventState`, `Std.Ui.Gui.Cui.KeyMap`, `Std.Ui.Gui.Cui.Layout`, `Std.Ui.Gui.Cui.Platform`, `Std.Ui.Gui.Cui.Router`, `Std.Ui.Gui.Cui.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Data.Native`, `Std.Ui.Gui.Data.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Desktop.Host`, `Std.Ui.Gui.Desktop.Inspector`, `Std.Ui.Gui.Desktop.Log`, `Std.Ui.Gui.Desktop.Native`, `Std.Ui.Gui.Desktop.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Developer.Api`, `Std.Ui.Gui.Developer.Inspection.Api`, `Std.Ui.Gui.Developer.Inspection.Native`, `Std.Ui.Gui.Developer.Inspection.Rows`, `Std.Ui.Gui.Developer.Inspection.Widgets`, `Std.Ui.Gui.Developer.Native`, `Std.Ui.Gui.Developer.Rows`, `Std.Ui.Gui.Developer.Validation`, `Std.Ui.Gui.Developer.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Disclosure.Images`, `Std.Ui.Gui.Disclosure.Native`, `Std.Ui.Gui.Disclosure.Panels`, `Std.Ui.Gui.Disclosure.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Editors.Timeline`, `Std.Ui.Gui.Editors.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Feedback.Native`, `Std.Ui.Gui.Feedback.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Files.Native`, `Std.Ui.Gui.Files.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Grid.Native`, `Std.Ui.Gui.Grid.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Host.Desktop`, `Std.Ui.Gui.Host.Session`, `Std.Ui.Gui.Host.Software`, `Std.Ui.Gui.Host.Vulkan` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Inputs.Buffers`, `Std.Ui.Gui.Inputs.Native`, `Std.Ui.Gui.Inputs.Smart`, `Std.Ui.Gui.Inputs.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Instruments.Native`, `Std.Ui.Gui.Instruments.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Layout.Overlays`, `Std.Ui.Gui.Layout.Scroll`, `Std.Ui.Gui.Layout.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Mapping.Handlers`, `Std.Ui.Gui.Mapping.Planning`, `Std.Ui.Gui.Mapping.Scenes`, `Std.Ui.Gui.Mapping.Social` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Motion.Native`, `Std.Ui.Gui.Motion.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Navigation.Native`, `Std.Ui.Gui.Navigation.Paths`, `Std.Ui.Gui.Navigation.Reader`, `Std.Ui.Gui.Navigation.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Pickers.Dates`, `Std.Ui.Gui.Pickers.Native`, `Std.Ui.Gui.Pickers.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Planning.Native`, `Std.Ui.Gui.Planning.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Rendering.Browser`, `Std.Ui.Gui.Rendering.Dispatch`, `Std.Ui.Gui.Rendering.Frame` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Selection.Native`, `Std.Ui.Gui.Selection.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Social.Native`, `Std.Ui.Gui.Social.Surface`, `Std.Ui.Gui.Social.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Mvu.Jobs`, `Std.Ui.Mvu.Types` | `Std.Ui.Mvu` |
| `Std.Ui.Tui.Cells`, `Std.Ui.Tui.Layout` | `Std.Ui.Tui` |
| `Std.Ui.Window.*` | `Std.Ui.Window` |
| `Std.Units.Base`, `Std.Units.Chemistry`, `Std.Units.Electricity`, `Std.Units.Geometry`, `Std.Units.Mechanics`, `Std.Units.Motion`, `Std.Units.Scale`, `Std.Units.Temperature` | `Std.Units` |
| `Std.Units.Text.Duration`, `Std.Units.Text.Symbols` | `Std.Units.Text` |
| `Std.Units.Vectors.Planar`, `Std.Units.Vectors.Spatial` | `Std.Units.Vectors` |
| `Std.Time.Arithmetic`, `Std.Time.Iso` | `Std.Time` |
| `Std.Time.Zones.Posix`, `Std.Time.Zones.Rules`, `Std.Time.Zones.Tzif`, `Std.Time.Zones.Windows` | `Std.Time.Zones` |
| `Std.Text.Unicode.Data.*`, `Std.Text.Unicode.Graphemes`, `Std.Text.Unicode.Normalize`, `Std.Text.Unicode.Tables` | `Std.Text.Unicode` |

`Std.Collections.Native`, `Std.Console.Native`, `Std.Crypto.Native`, `Std.Execution.Native`, `Std.Interop.C.Native`, `Std.Io.Fs.Native`,
`Std.Io.Pipes.Native`, `Std.Memory.Native`, `Std.Net.Dns.Native`, `Std.Net.Sockets.Native`, `Std.Net.Tls.Native`, `Std.Process.Native`, `Std.Test.Native`, and
`Std.Reflection.Native` are compiler intrinsics. Application code uses the
public units in the catalogue.

A private source file does not become public because its name sits under a
public family. The unit declaration and the project lists decide identity.
Moving a directory does not rename an API.

## Boundaries

- [`Std.Audio`](../pascal/std/audio.md) owns PCM clips, mixing, audio file decoding and [output sessions](../pascal/std/audio/session.md).
  Keep decoder, mixer and worker units private. Audio must work without a window or a game.
- `Std.Ai` groups model clients by protocol. [`Std.Ai.OpenAi`](../pascal/std/ai/openai.md) owns OpenAI-compatible requests, replies and stream events.
  It uses `Std.Net.Http` for transport and `Std.Text.Json` for data.
  Applications select endpoints and models, supply credentials and execute tools.
  `Std.Ui.Gui.Ai` owns the desktop controls.
- `Std.Io` owns filesystem operations, directory watches, paths, and local pipes.
  `Std.Process` owns the current process and child processes. `Std.Process.Child`
  owns a child's standard streams.
- `Std.Text.Utf8` owns checked UTF-8 text. `Std.Text.Json` owns JSON.
  Codecs for arbitrary bytes such as Base64 belong under `Std.Encoding`.
- Each task declares its error family in its `result` type. `IoError` belongs
  to `Std.Io.Fs` and covers failures reported by host I/O operations.
- General text parsing and formatting belong to `Std.Text`.
- `Std.Diagnostics.Log`, `Std.Diagnostics.Trace` and `Std.Diagnostics.Benchmark` are optional caller-supplied utilities.
  They stay independent of the compiler profiler and keep low-level libraries free of logging dependencies.
- Use one unit per compression codec under `Std.Compress`. [`Std.Compress.Gzip`](../pascal/std/compress/gzip.md) owns gzip streams.
  Archive formats belong under `Std.Archive`.
- [`Std.Time`](../pascal/std/time.md) owns clocks and elapsed durations.
  `Std.Time.Calendar` owns civil date and time formats. `Std.Time.Zones`
  owns timestamp formats that carry an offset.
- [`Std.Math.Linear`](../pascal/std/math/linear.md) owns fixed-size 2D, 3D, and 4D geometry and quaternions.
  [`Std.Math.Linear.Dense`](../pascal/std/math/linear/dense.md) owns runtime-sized dense vectors, rectangular matrices and factorizations, independent of `Std.Units` and `Std.Text.*`.
  [`Std.Math.Linear.Sparse`](../pascal/std/math/linear/sparse.md) stores matrices in compressed sparse rows and shares the dense vector type.
- [`Std.Math.Rational`](../pascal/std/math/rational.md) owns exact canonical `int64` fractions.
  [`Std.Math.Numerics`](../pascal/std/math/numerics.md) owns scalar summation, calculus, minimization, and damped Newton solvers.
  [`Std.Math.Interpolation`](../pascal/std/math/interpolation.md) owns piecewise linear, cubic spline, and Bézier evaluation.
  [`Std.Math.DifferentialEquations`](../pascal/std/math/differentialequations.md) owns explicit initial-value ODE solvers.
  All four stay independent of `Std.Units` and `Std.Text.*`.
- [`Std.Math.Statistics`](../pascal/std/math/statistics.md) and [`Std.Math.Statistics.Distributions`](../pascal/std/math/statistics/distributions.md) operate on dimensionless numbers and reuse `Std.Math.Numerics`, `Std.Math.Linear.Dense`, and `Std.Math.Random`, keeping physical scales and units in the calling domain.
- [`Std.Math.Transforms`](../pascal/std/math/transforms.md) owns direct DFT and radix-2 FFT routines over split-component complex buffers.
  [`Std.Signal`](../pascal/std/signal.md) owns sample layouts, windows, spectral metrics, convolution, and streaming FIR and biquad filters.
  Both units stay independent of audio devices; `Std.Signal` interoperates with `Std.Audio` through `float32` buffers and uses `Std.Units` for physical frequencies and durations.
- [`Std.Units`](../pascal/std/units.md) owns typed SI base, temperature, and derived physical quantities, exact conversions, and cross-quantity relations.
  It reuses [`Std.Time.Duration`](../pascal/std/time.md) directly instead of defining a separate duration type.
  [`Std.Units.Text`](../pascal/std/units/text.md) owns canonical `<number> <symbol>` parsing, formatting, and serialization.
  [`Std.Units.Vectors`](../pascal/std/units/vectors.md) owns typed 2D and 3D physical vectors, rotations, and rigid frame transforms; it imports `Std.Math.Linear` and `Std.Units` one way while `Std.Math.Linear` stays independent.
- [`Std.Physics`](../pascal/std/physics.md) (`Constants`, `Mechanics`, `Gravity`) and its [domain units](../pascal/std/physics/domains.md) (`Thermodynamics`, `Electricity`, `Fluids`, `Optics`, `Acoustics`) provide continuous SI formulas over `Std.Units` and `Std.Units.Vectors`.
  Keep `Std.Physics.*` independent of `Std.Game` and convert SI lengths and durations to pixels and fixed ticks at the application boundary.
- [`Std.Chemistry`](../pascal/std/chemistry.md) (`Elements`, `Isotopes`, `Formula`, `MolarMass`, `Solutions`) and [`Std.Chemistry.Stoichiometry`](../pascal/std/chemistry/stoichiometry.md) provide offline element/isotope catalogues, formula, ion and hydrate parsing, interval-aware molar masses, solution calculations, and exact rational equation balancing over `Std.Units`, `Std.Physics.Constants`, `Std.Math.Rational`, and `Std.Math.Statistics`.
  Charged formulas and ionic half-reactions remain out of scope.
- [`Std.Geography`](../pascal/std/geography.md) owns geographic coordinates, reference ellipsoids, spherical great-circle solvers, Karney (2013) ellipsoidal geodesics, and ECEF `Position3` conversions over `Std.Units` and `Std.Units.Vectors`.
  Keep `Std.Geography` independent of devices, location permissions, map tiles, and network services.
- [`Std.Astronomy`](../pascal/std/astronomy.md) owns two-part Julian Date epochs, explicit astronomical time scales, embedded IERS Bulletin C leap-second bounds, celestial frame rotations, spherical directions, and two-body orbit propagation over `Std.Units`, `Std.Units.Vectors`, and `Std.Math.DifferentialEquations`.
  Keep `Std.Astronomy` offline. Callers supply any external tables and ephemeris data.
- `Std.Crypto` groups units by cryptographic capability. `Std.Crypto.Hash` owns
  cryptographic digests. `Std.Crypto.Hmac` uses SHA-256 for keyed authentication. `Std.Crypto.Random` owns secure randomness.
  `Std.Math.Random` owns reproducible random sequences.
- C imports are a language feature. They do not reserve `Std.Ffi`.
- [`Std.Ui.Mvu`](../pascal/std/ui/mvu.md) owns the MVU session. A host owns input,
  views, and presentation. Headless programs and web frameworks can drive
  sessions through the same interface.
- [`Std.Ui.Gui`](../pascal/std/ui/gui/host.md) owns the desktop host and keeps
  the CUI bindings private. `Std.Console` owns terminal primitives.
- [`Std.Ui.Window`](../pascal/std/ui/window.md) owns native windows, display modes and input.
  [`Std.Graphics.Vulkan`](../pascal/std/graphics/vulkan.md) borrows a window and owns the presentation resources.
  [`Std.Graphics`](../pascal/std/graphics.md) owns pixel coordinates, drawing commands and texture IDs.
  [`Std.Graphics.Png`](../pascal/std/graphics/png.md) and [`Std.Graphics.Jpeg`](../pascal/std/graphics/jpeg.md) produce images from bytes. The caller chooses when to upload it.
  [`Std.Graphics.TrueType`](../pascal/std/graphics/truetype.md) owns local font lookup, outline decoding and device-independent coverage atlases.
  It does not import game controls or manage a renderer.
- [`Std.Game`](../pascal/std/game.md) owns simulation time, actions and effects.
  Keep simulation independent of windows, rendering and audio. Capture committed values and pending input in `Std.Game`.
  The application owns the game rules, random state, file version and save format.
  [`Std.Game.Host`](../pascal/std/game/host.md) uses the MVU runner and works without devices.
  [`Std.Game.Desktop`](../pascal/std/game/desktop.md) owns the window loop, renderer and optional audio session.
  [`Std.Game.Scene2D`](../pascal/std/game/scene2d.md) prepares visible sprites without a graphics device.
  Use [`Std.Game.Camera2D`](../pascal/std/game/camera2d.md) and [`Std.Game.Animation`](../pascal/std/game/animation.md) independently of the host.
  Use [`Std.Game.Physics2D`](../pascal/std/game/physics2d.md) for movement against platforms and rectangular [tiles](../pascal/std/game/tilemap.md).
  Use [`Std.Game.Navigation`](../pascal/std/game/navigation.md) for routes and budgets on a logical tile grid.
  Use [`Std.Game.Ui`](../pascal/std/game/ui.md) for controls inside the game window.
  Keep desktop controls in `Std.Ui.Gui`.

## Functional operations

`Std.Functional.Functions` composes callbacks that can escape. `Std.Functional.Memo` calls a function on a cache miss.
The caller controls the keys and table lifetime. `Std.Collections` owns the storage and the persistent collections.
`Std.Functional.Options` and `Std.Functional.Results` combine values of the built-in container types.
They use `Std.Collections` for cursors, pairs and array storage. Collections remain independent of these operations.
The language owns `try`, pattern matching and resource transfers. Only non-owning values can enter a collected array.

## Reserved names

These homes are reserved if the capability is introduced. They are not
available APIs. Deliver only the units that a concrete interface needs.

| Domain | Canonical homes | Placement rule |
| --- | --- | --- |
| Process and host | `Std.Process.Hardware`, `Std.Process.Users` | Hardware observations, and account inventories. Arguments and child processes already have homes |
| Platform access | `Std.Platform.Windows`, `Std.Platform.Unix` | Facilities that cannot keep a portable contract |
| Data formats | `Std.Encoding`, `Std.Encoding.Cbor` | Codecs for arbitrary bytes or structured formats other than JSON. JSON remains `Std.Text.Json` |
| Algorithms | `Std.Algorithms` | Reusable algorithms that have no closer domain owner |
| Concurrency | `Std.Execution` and a justified child | Mailboxes and other task tools |
| Cryptography | `Std.Crypto` and a justified child | Cryptographic capabilities with a distinct interface |
| Databases | `Std.Db` and one child per database | Connections and statements for that database |

Each optional child has one home. Keep the parent's operations there.

## Adding a capability that is not listed

1. State the task, inputs, results, resource owners and public units the caller uses.
2. Use an existing domain when it describes the task. Add a child when callers use that interface on its own.
3. Propose a new root only when no existing domain fits. State the overlap and
   the dependency direction. A vendor name or one source file is not enough.
4. Record the canonical path and the boundary here. Update the handbook when the API is available.
5. A reserved home leaves signatures, limits and platform coverage open.

Before delivering a new or moved unit, update `exports` for a public unit, its
`Documentation` link, the handbook page, and this catalogue.
