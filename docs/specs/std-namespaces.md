# Standard-library namespaces

This page is the naming and placement policy for `Std.*` units. The
[standard-library handbook](../pascal/std/README.md) documents the available
units. The reserved table assigns names for possible additions.

Read this page before adding, moving, splitting, or renaming a public `Std.*`
unit. Update this page in the same change when a placement decision changes.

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
| [`Std.Audio`](../pascal/std/audio.md) | Mix PCM, decode WAV, MP3 and FLAC files and control native or simulated output |
| `Std.Bytes` | Grow a packed byte buffer |
| [`Std.Bytes.Scan`](../pascal/std/bytes/scan.md) | Find a delimiter in a packed byte array |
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
| `Std.Collections.PriorityQueue` | Remove values in priority order |
| `Std.Collections.Sequences` | Limit, combine, and group cursor values |
| `Std.Collections.Tree` | Build and traverse binary tree nodes |
| `Std.Collections.TreeMap` | Update key-value pairs in key order |
| `Std.Collections.TreeSet` | Store distinct values in ascending order |
| `Std.Compress.Gzip` | Compress and decompress gzip data in one call or in chunks |
| `Std.Console` | Write printable values and work with terminal sessions, cells, and input |
| `Std.Crypto.Hash` | Compute cryptographic digests of bytes and files |
| `Std.Crypto.Hmac` | Authenticate messages with HMAC-SHA-256 |
| `Std.Crypto.Random` | Get cryptographically secure random bytes from the operating system |
| `Std.Encoding.Base64` | Encode and decode standard and URL-safe Base64 |
| `Std.Execution.Actors` | Isolate mutable state in scoped stackless actors |
| `Std.Execution.Atomics` | Share aligned integer cells across workers and FPASM kernels |
| `Std.Execution.Dispatchers` | Run bound actors on an application-controlled thread |
| `Std.Execution.Mailboxes` | Pass values between tasks through bounded queues |
| `Std.Execution.Tasks` | Start, cancel, and join tasks in a task scope |
| `Std.Execution.Threads` | Run scoped work on explicit OS threads |
| `Std.Execution.Timers` | Wait for elapsed durations with task cancellation |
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
| [`Std.Graphics`](../pascal/std/graphics.md) | Draw ordered sprites and convert between world and drawable pixels |
| [`Std.Graphics.Jpeg`](../pascal/std/graphics/jpeg.md) | Decode JPEG bytes without a window or device |
| [`Std.Graphics.Png`](../pascal/std/graphics/png.md) | Decode PNG bytes without a window or device |
| [`Std.Graphics.Vulkan`](../pascal/std/graphics/vulkan.md) | Present frames on a borrowed native window |
| `Std.Interop.C` | Describe C types and access C memory |
| `Std.Io.Fs` | Filesystem metadata and the shared `IoError` family |
| `Std.Io.Fs.File` | Read, write, copy, move, and delete files |
| `Std.Io.Fs.Link` | Read symbolic links and create symbolic or hard links |
| `Std.Io.Fs.Directory` | Create, list, and delete directories |
| `Std.Io.Fs.Path` | POSIX and Windows path operations, including resolution against the working directory |
| `Std.Io.Fs.Resolve` | Resolve planned filesystem paths |
| `Std.Io.Fs.Temp` | Scoped temporary files and directories |
| `Std.Io.Fs.Watch` | Directory change notifications |
| `Std.Io.Streams` | Open standard streams and read UTF-8 lines |
| `Std.Io.Pipes` | Local connections with byte reads and writes |
| `Std.Math` | Trigonometry, logarithms, powers, and other floating-point functions |
| `Std.Math.Bits` | Bit counts, rotations, and reversal on unsigned words |
| `Std.Math.Complex` | Complex arithmetic, polar coordinates and elementary functions |
| `Std.Math.Integer` | Exact integer roots, divisibility, and combinatorics |
| `Std.Math.Linear` | 2D, 3D, and 4D `float64` vectors, 3x3 and 4x4 matrices, and quaternions |
| `Std.Math.Random` | Reproducible pseudorandom numbers with explicit state |
| `Std.Memory` | Weak references to managed values |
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
| `Std.Process` | Arguments, environment variables, platform, executable path, and exit status |
| `Std.Process.Child` | Start, stop, observe, and collect child processes |
| `Std.Process.CommandLine` | Parse a command line and generate help |
| `Std.Process.Signals` | Subscribe to the current process's termination requests |
| `Std.Reflection` | Type and member descriptors, annotation policies, and lookup |
| `Std.Test` | Test annotations, typed cases, and discovery |
| `Std.Test.Assert` | Typed assertions and structured failures |
| `Std.Test.Gui` | Step through a view with direct CUI input and capture each layout, with or without a window |
| `Std.Test.Gui.Window` | Check OS input and window events in a separate process |
| `Std.Test.Terminal` | Pseudoterminal input and screen assertions |
| `Std.Text.Builder` | Assemble a string in parts |
| `Std.Text.Format` | Format indexed messages, integers, binary floats, and decimal values |
| `Std.Text.Json` | Parse, query, and serialize JSON |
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
| [`Std.Ui.Tui.Editor`](../pascal/std/ui/tui/editor.md) | Text editing, cursor movement and selection in terminal fields |
| `Std.Ui.Tui.Views` | Declarative terminal views and layout options |
| `Std.Ui.Tui.Frames` | Cell rendering, frame presentation, and visible control routing |
| `Std.Ui.Tui.Host` | Terminal lifetime and interactive MVU event loop |
| `Std.Ui.Tui.Headless` | Shared MVU input routing, focus, and frame snapshots |
| `Std.Ui.Mvu` | Model updates, message delivery, and the lifetime of deferred work |
| `Std.Ui.Mvu.Composition` | Map child commands, subscriptions, and focus into a parent session |
| `Std.Ui.Mvu.Runner` | Run MVU jobs and subscriptions in a task scope |
| `Std.Ui.Gui` | Host a desktop MVU session in a CUI window |
| `Std.Ui.Gui.Desktop` | Describe menus, tabs, property groups, log lines and desktop commands |
| `Std.Ui.Gui.Editors` | Describe curves, gradients, clips, tracks and timelines |
| `Std.Ui.Gui.Events` | Desktop window event subscriptions and timers |
| `Std.Ui.Gui.OpenGl` | Render a GLSL fragment shader to RGBA pixels |
| `Std.Ui.Gui.Social` | Chat, comments, presence, changing figures, slide and image controls |
| `Std.Ui.Gui.Planning` | Kanban columns, appointments, Gantt tasks and month selections |
| `Std.Ui.Gui.Ai` | Conversation controls, agent plans, sources, suggestions and composer events |
| `Std.Ui.Gui.Canvas` | Toolbar actions, node graphs, boards and image selection for creative views. |
| `Std.Ui.Gui.Creative` | Status tags, sliders, palette controls, aspect ratios, options and seeds. |
| `Std.Ui.Gui.Instruments` | Readouts, dot charts, editable timelines and dot displays. |
| `Std.Ui.Gui.Developer` | Traces, graphs, diagnostics, editors, schedules and shortcuts |
| `Std.Ui.Gui.Files` | File controls, project trees and command input |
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

Diagnostics, generated declarations, and editor lookup must use these paths.

## Units that are not public

The [core manifest](../../src/fpas/std/core.fpasproj) owns the namespace `Std`.
Only that project can import units that are missing from its `exports` list.

| Internal unit | Owner |
| --- | --- |
| `Std.Ai.OpenAi.Answers`, `Std.Ai.OpenAi.Choices`, `Std.Ai.OpenAi.Model`, `Std.Ai.OpenAi.Requests`, `Std.Ai.OpenAi.Responses`, `Std.Ai.OpenAi.Stream`, `Std.Ai.OpenAi.Transport` | `Std.Ai.OpenAi` |
| `Std.Audio.Device.*`, `Std.Audio.Model`, `Std.Audio.Pcm`, `Std.Audio.Mixer.*`, `Std.Audio.Session.*`, `Std.Audio.Sources`, `Std.Audio.Wav.*` | `Std.Audio` |
| `Std.Collections.LinkedHashMap.Hashing`, `Std.Collections.LinkedHashMap.Order` | `Std.Collections.LinkedHashMap` |
| `Std.Collections.TreeMap.Order` | `Std.Collections.TreeMap` |
| `Std.Compress.Gzip.Deflate` | `Std.Compress.Gzip` |
| `Std.Compress.Crc32`, `Std.Compress.Deflate.*` | `Std.Compress.Gzip` and `Std.Graphics.Png` |
| `Std.Graphics.Jpeg.*` | `Std.Graphics.Jpeg` |
| `Std.Compress.Zlib`, `Std.Graphics.Png.*` | `Std.Graphics.Png` |
| `Std.Game.Loop.Input`, `Std.Game.Loop.Timing` | `Std.Game` |
| `Std.Game.Loop.Desktop.Platform`, `Std.Game.Loop.Desktop.Presentation`, `Std.Game.Loop.Desktop.Sound` | `Std.Game.Desktop` |
| `Std.Game.Loop.Host.Schedule`, `Std.Game.Loop.Host.Turns` | `Std.Game.Host` |
| `Std.Game.Navigation.Access`, `Std.Game.Navigation.Model`, `Std.Game.Navigation.Search` | `Std.Game.Navigation` |
| `Std.Game.Physics2D.Field`, `Std.Game.Physics2D.Model`, `Std.Game.Physics2D.Solver`, `Std.Game.Physics2D.Sweep` | `Std.Game.Physics2D` |
| `Std.Game.Scene2D.Acoustics`, `Std.Game.Scene2D.Placement` | `Std.Game.Scene2D` |
| `Std.Game.Ui.*` | `Std.Game.Ui` |
| `Std.Graphics.Geometry`, `Std.Graphics.Model` | `Std.Graphics` |
| `Std.Graphics.Vulkan.*` | `Std.Graphics.Vulkan` |
| `Std.Interop.C.Libraries` | `Std.Interop.C` |
| `Std.Io.Fs.Path.Roots` | `Std.Io.Fs.Path` |
| `Std.Math.Linear.Matrices`, `Std.Math.Linear.Quaternions`, `Std.Math.Linear.Vectors` | `Std.Math.Linear` |
| `Std.Net.Http.Direct`, `Std.Net.Http.Duplex`, `Std.Net.Http.Exchange`, `Std.Net.Http.Proxy`, `Std.Net.Http.Retry` | `Std.Net.Http` |
| `Std.Net.Http.Headers`, `Std.Net.Http.Model`, `Std.Net.Http.Response.Body`, `Std.Net.Http.Response.Head`, `Std.Net.Http.Target`, `Std.Net.Http.Transport`, `Std.Net.Http.Upload`, `Std.Net.Http.Wire` | `Std.Net.Http` |
| `Std.Net.Http.Session`, `Std.Net.Http.Session.Pool`, `Std.Net.Http.Session.Worker` | `Std.Net.Http` |
| `Std.Net.Http.Multipart.Fields`, `Std.Net.Http.Multipart.Reader` | `Std.Net.Http.Multipart` |
| `Std.Net.WebSocket.Challenge`, `Std.Net.WebSocket.Connection`, `Std.Net.WebSocket.Duplex`, `Std.Net.WebSocket.Frames`, `Std.Net.WebSocket.Model`, `Std.Net.WebSocket.Upgrade` | `Std.Net.WebSocket` |
| `Std.Process.CommandLine.Help` | `Std.Process.CommandLine` |
| `Std.Process.CommandLine.Model` | `Std.Process.CommandLine` |
| `Std.Test.Gui.Inspection` | `Std.Test.Gui` |
| `Std.Test.Gui.Desktop`, `Std.Test.Gui.Platform` | `Std.Test.Gui.Window` |
| `Std.Test.Terminal.Ansi`, `Std.Test.Terminal.Input`, `Std.Test.Terminal.Screen`, `Std.Test.Terminal.Style` | `Std.Test.Terminal` |
| `Std.Text.Format.Integers`, `Std.Text.Format.Real`, `Std.Text.Format.Scale` | `Std.Text.Format` |
| `Std.Text.Json.Model`, `Std.Text.Json.Reader`, `Std.Text.Json.Tokens` | `Std.Text.Json` |
| `Std.Text.Json.Schema.Builder.Encode`, `Std.Text.Json.Schema.Compiler`, `Std.Text.Json.Schema.Compiler.Core`, `Std.Text.Json.Schema.Compiler.Keywords`, `Std.Text.Json.Schema.Compiler.Scalars`, `Std.Text.Json.Schema.Compiler.State`, `Std.Text.Json.Schema.Decimal`, `Std.Text.Json.Schema.Equal`, `Std.Text.Json.Schema.Format`, `Std.Text.Json.Schema.Model`, `Std.Text.Json.Schema.Pointer`, `Std.Text.Json.Schema.Resolve`, `Std.Text.Json.Schema.Validate`, `Std.Text.Json.Schema.Validate.Containers`, `Std.Text.Json.Schema.Validate.Scalars`, `Std.Text.Json.Schema.Validate.State` | `Std.Text.Json.Schema` |
| `Std.Text.Parse.Input`, `Std.Text.Parse.Magnitude`, `Std.Text.Parse.Real` | `Std.Text.Parse` |
| `Std.Text.Regex.Charset`, `Std.Text.Regex.Compiler`, `Std.Text.Regex.Matcher`, `Std.Text.Regex.Model`, `Std.Text.Regex.Parser`, `Std.Text.Regex.Replacement` | `Std.Text.Regex` |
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
| `Std.Ui.Gui.Data.Native`, `Std.Ui.Gui.Data.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Desktop.Host`, `Std.Ui.Gui.Desktop.Inspector`, `Std.Ui.Gui.Desktop.Log`, `Std.Ui.Gui.Desktop.Native`, `Std.Ui.Gui.Desktop.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Developer.Api`, `Std.Ui.Gui.Developer.Inspection.Api`, `Std.Ui.Gui.Developer.Inspection.Native`, `Std.Ui.Gui.Developer.Inspection.Rows`, `Std.Ui.Gui.Developer.Inspection.Widgets`, `Std.Ui.Gui.Developer.Native`, `Std.Ui.Gui.Developer.Rows`, `Std.Ui.Gui.Developer.Validation`, `Std.Ui.Gui.Developer.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Disclosure.Images`, `Std.Ui.Gui.Disclosure.Native`, `Std.Ui.Gui.Disclosure.Panels`, `Std.Ui.Gui.Disclosure.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Editors.Timeline`, `Std.Ui.Gui.Editors.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Feedback.Native`, `Std.Ui.Gui.Feedback.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Files.Native`, `Std.Ui.Gui.Files.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Grid.Native`, `Std.Ui.Gui.Grid.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Host.Cui`, `Std.Ui.Gui.Host.Editors`, `Std.Ui.Gui.Host.EventState`, `Std.Ui.Gui.Host.Live`, `Std.Ui.Gui.Host.Renderers` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Inputs.Buffers`, `Std.Ui.Gui.Inputs.Native`, `Std.Ui.Gui.Inputs.Smart`, `Std.Ui.Gui.Inputs.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Instruments.Native`, `Std.Ui.Gui.Instruments.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Layout.Native`, `Std.Ui.Gui.Layout.Overlays`, `Std.Ui.Gui.Layout.Scroll`, `Std.Ui.Gui.Layout.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Mapping.Handlers`, `Std.Ui.Gui.Mapping.Planning`, `Std.Ui.Gui.Mapping.Scenes`, `Std.Ui.Gui.Mapping.Social` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Motion.Native`, `Std.Ui.Gui.Motion.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Navigation.Native`, `Std.Ui.Gui.Navigation.Paths`, `Std.Ui.Gui.Navigation.Reader`, `Std.Ui.Gui.Navigation.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Pickers.Dates`, `Std.Ui.Gui.Pickers.Native`, `Std.Ui.Gui.Pickers.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Planning.Native`, `Std.Ui.Gui.Planning.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Rendering.Dispatch`, `Std.Ui.Gui.Rendering.Frame`, `Std.Ui.Gui.Rendering.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Selection.Native`, `Std.Ui.Gui.Selection.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Gui.Social.Native`, `Std.Ui.Gui.Social.Surface`, `Std.Ui.Gui.Social.Widgets` | `Std.Ui.Gui` |
| `Std.Ui.Mvu.Jobs`, `Std.Ui.Mvu.Types` | `Std.Ui.Mvu` |
| `Std.Ui.Tui.Cells`, `Std.Ui.Tui.Layout` | `Std.Ui.Tui` |
| `Std.Ui.Window.*` | `Std.Ui.Window` |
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
- Use one unit per compression codec under `Std.Compress`. [`Std.Compress.Gzip`](../pascal/std/compress/gzip.md) owns gzip streams.
  Archive formats belong under `Std.Archive`.
- [`Std.Time`](../pascal/std/time.md) owns clocks and elapsed durations.
  `Std.Time.Calendar` owns civil date and time formats. `Std.Time.Zones`
  owns timestamp formats that carry an offset.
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

## Reserved names

These homes are reserved if the capability is introduced. They are not
available APIs. Deliver only the units that a concrete interface needs.

| Domain | Canonical homes | Placement rule |
| --- | --- | --- |
| Byte storage | `Std.Bytes.Binary` | Explicit multi-byte layouts. File bytes stay in `Std.Io.Fs.File` |
| Process and host | `Std.Process.Hardware`, `Std.Process.Users` | Hardware observations, and account inventories. Arguments and child processes already have homes |
| Platform access | `Std.Platform.Windows`, `Std.Platform.Unix` | Facilities that cannot keep a portable contract |
| Data formats | `Std.Encoding`, `Std.Encoding.Xml`, `Std.Encoding.Yaml`, `Std.Encoding.Csv`, `Std.Encoding.Cbor` | Codecs for arbitrary bytes or structured formats other than JSON. JSON remains `Std.Text.Json` |
| Localization | `Std.Globalization` | Locale-sensitive comparison and messages |
| Algorithms | `Std.Algorithms` | Reusable algorithms that have no closer domain owner |
| Concurrency | `Std.Execution` and a justified child | Mailboxes and other task tools |
| Cryptography | `Std.Crypto` and a justified child | Cryptographic capabilities with a distinct interface |
| Databases | `Std.Db` and one child per database | Connections and statements for that database |
| Archives | `Std.Archive.Zip`, `Std.Archive.Tar` | Named archive entries |
| Diagnostics | `Std.Diagnostics.Log`, `Std.Diagnostics.Trace` | Structured diagnostic evidence that is not a compiler diagnostic |

An optional child must have one home. It must not repeat its parent's
operations.

## Adding a capability that is not listed

1. State the caller's task, the inputs and results, and which values own
   resources. Name the public units the caller already uses.
2. Use an existing domain when it describes the task. Add a child when callers
   use that interface on its own.
3. Propose a new root only when no existing domain fits. State the overlap and
   the dependency direction. A vendor name or one source file is not enough.
4. Record the canonical path and the boundary in this page. Update the
   handbook only when the API is implemented.
5. Keep the naming decision separate from the feature. A reserved home does
   not settle signatures, limits, or platform coverage.

Before delivering a new or moved unit, update `exports` for a public unit, its
`Documentation` link, the handbook page, and this catalogue.
