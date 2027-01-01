# Standard library examples

The directories follow the public [Std namespaces](../../docs/specs/std-namespaces.md#current-public-units).
Each example has one home. Related units can share an example.

Run these commands from the repository root.

```sh
mkdir -p .temp-data/std-examples
bin/fpas build examples/std/math/geometry.fpas .temp-data/std-examples/geometry
./.temp-data/std-examples/geometry
```

In Windows PowerShell, use these commands.

```powershell
New-Item -ItemType Directory -Force .temp-data/std-examples
.\bin\fpas.exe build examples/std/math/geometry.fpas .temp-data/std-examples/geometry.exe
.\.temp-data\std-examples\geometry.exe
```

## Ai

- [Local chat](ai/openai.fpas). List models or stream one answer from a running OpenAI-compatible server.
  See [run the example](../../docs/pascal/std/ai/openai.md#run-the-example) for the arguments.

## Astronomy

- [Orbit ephemeris](astronomy/orbit_ephemeris.fpas). Convert J2000.0 UTC to TAI and TT, evaluate IAU 2000 `EarthRotationAngle`, rotate Standish/JPL Earth–Moon Barycenter elements from `EclipticJ2000` to `IcrsEquatorialJ2000`, compare 90-day `PropagateKepler`, `PropagateRk4`, and `PropagateRk45` numerical errors, and check circular LEO closure with `Std.Astronomy`.

## Audio

- [Harbor Chimes](audio/chimes.fpas). Mix a generated WAV clip and tones into an eight-second stereo file.
- [Stream Wave](audio/stream.fpas). Read a WAV file in blocks and report the output frame count and peak.
- [Simulated Output](audio/session.fpas). Control two voices on a dedicated output thread and collect their events.
- [Music and Effects](audio/music.fpas). Stream a WAV file while two sound effects play on the simulated output.
- [Native Playback](audio/play.fpas). List endpoints, test an output with silence or play a tone or WAV file.
  See [run the audio examples](../../docs/pascal/std/audio/examples.md) for the commands.

## Bytes

- [Packet](bytes/packet.fpas). Prefix a payload with its length and finish a `Std.Bytes` buffer.

## Chemistry

- [Reaction and solution](chemistry/reaction_solution.fpas). Parse neutral formulas, compute interval-aware and isotopic molar masses, dilute solutions with solute conservation, and balance `Al + H2SO4 -> Al2(SO4)3 + H2` with `Std.Chemistry.*`.

## Collections

- [Rankings](collections/rankings.fpas). Collect scores with `ArrayList` and sort them with `Arrays`.
- [Catalogue](collections/catalogue.fpas). Look up titles with `Dictionaries`, skip repeated codes
  with `LinkedHashSet`, and compare iteration order in `LinkedHashMap` and `TreeMap`.
- [Queues](collections/queues.fpas). Insert an urgent request at the front of an `ArrayDeque` and
  take the earliest deadline from a `PriorityQueue`.
- [Menu tree](collections/tree.fpas). Build a binary tree and visit the root before its children with `Tree`.

## Console

- [Screen](console/screen.fpas). Draw styled terminal rows.
- [Concurrent renderer](console/renderer.fpas). Read terminal events while another task renders the status line.
- [Keyboard](console/keyboard.fpas). Move a marker with the arrow keys.
  See the keyboard case in the [terminal tests](../../tests/native/process/terminalexamples.fpas).
- [Mouse](console/mouse.fpas). Read click positions and scroll direction.

## Execution

- [Sum mailbox](execution/mailboxes/sum.fpas). Start a worker with `Tasks` and send values
  through a bounded `Mailboxes` queue.

## Game

- [Run and replay](game/replay.fpas). Compare a timed run with a manual replay of the same key events.
  See the [expected positions and effects](../../docs/pascal/std/game.md#run-the-replay-example).
- [Night Mail](game/courier/main.fpas). Follow the courier through a scrolling scene and hear one sound per footfall.
  See the [controls and replay commands](../../docs/pascal/std/game/courier.md).
  Use `--jump` to [deliver three letters](../../docs/pascal/std/game/jump.md) across the walkways and freight stacks.
- [Lantern Isles](game/isles/main.fpas). Place a workshop on a square or hexagonal island and change the projection.
  Add `--travel` to [move a traveler](../../docs/pascal/std/game/travel.md) and check the cost of each destination.
  See the [controls and headless checks](../../docs/pascal/std/game/isles.md).
- [Beacon Watch](game/isles/watch.fpas). Patrol two cities and end a turn on a hex map.
- [Lamp Relay](game/isles/relay.fpas). Build a workshop and deliver six lamps across a region boundary.
  Both [missions](../../docs/pascal/std/game/missions.md) support [save and resume](../../docs/pascal/std/game/missions-save.md).
- [Harbor Lights](game/harbor/main.fpas). Deliver cargo with drag and drop or the keyboard.
  See the [controls and replay checks](../../docs/pascal/std/game/harbor.md).

## Geography

- [Geodesic route](geography/geodesic_route.fpas). Compare antimeridian crossings on Mean Sphere and WGS 84, verify Flinders Peak to Buninyong with round-trip residual, handle near-antipodal and exact antipodal bearings, compute ECEF `Position3`, and reject unsupported datum conversions with `Std.Geography`.

## Graphics

- [Vulkan window](graphics/vulkan/window.fpas). Use a native event loop to change color, presentation mode and fullscreen state.
  See the [controls and desktop options](../../docs/pascal/std/graphics/vulkan/example.md).
- [Pixel art scene](graphics/texture.fpas). Upload two textures, move the camera and select tiles.
  See the [drawing controls](../../docs/pascal/std/graphics/texture.md).
- [Sunset Harbor](graphics/png/harbor.fpas). Decode a [PNG atlas](graphics/png/harbor.png) and draw ordered sprites.
  See the [commands and controls](../../docs/pascal/std/graphics/harbor.md).

## Io

- [Scratch report](io/fs/temp/scratch.fpas). Create a scoped directory with `Fs.Temp`,
  choose an output path with `Fs.Path` and `Fs.Resolve`, and write a report with `Fs.File`.
  Make a second name for the report with `Fs.Link`, inspect its metadata with `Fs`, and
  list the folder with `Fs.Directory`. The temporary filesystem must support hard links.
- [Directory changes](io/fs/watch/changes.fpas). Use `Fs.Watch` to compare a directory
  snapshot with its state after adding a file.
- [Copy lines](io/streams/copy-lines.fpas). Pipe UTF-8 input into the program. It reads
  lines from standard input with `Streams` and stops at EOF.
- [Pipe message](io/pipes/message.fpas). Run without arguments. The program starts
  a second copy and receives a three-byte message over a local `Pipes` connection.

## Math

- [Geometry](math/geometry.fpas). Compute a hypotenuse and a logarithm with `Std.Math`.
- [Complex coordinates](math/complex/coordinates.fpas) and [Mandelbrot escape times](math/complex/mandelbrot.fpas). Use complex arithmetic and interpolation.
- [Feature flags](math/bits/flags.fpas). Count enabled flags in a mask with `Bits`.
- [Reduce a ratio](math/integer/ratio.fpas). Use `Integer.Gcd` to reduce screen dimensions to an aspect ratio.
- [Linear transforms](math/linear/transforms.fpas). Compose 2D transforms, separate points from directions, and normalize 3D vectors with `Std.Math.Linear`.
- [Dense linear algebra](math/linear/dense.fpas). Solve systems with partial-pivoting LU, reuse factorizations across right-hand sides, check scaled residuals, and solve least-squares fits with `Std.Math.Linear.Dense`.
- [Numerical methods](math/numerics.fpas). Compute exact fractions, compensated sums, adaptive integrals, nonlinear roots, cubic splines, Bézier curves, and ODE solutions with `Std.Math.Rational`, `Std.Math.Numerics`, `Std.Math.Interpolation`, and `Std.Math.DifferentialEquations`.
- [Statistics and distributions](math/statistics.fpas). Compute compensated summaries, running statistics, linear regression, uncertainty propagation, tail probabilities, and seeded samples with `Std.Math.Statistics` and `Std.Math.Statistics.Distributions`.
- [Seeded dice](math/random/dice.fpas). Roll dice with a reproducible `Random` generator.

## Memory

- [Weak reference](memory/weak-reference.fpas). Try to recover a weakly referenced value with `Std.Memory`.

## Physics

- [Motion and orbits](physics/motion.fpas). Compare closed-form constant-acceleration motion and a circular Kepler orbit against `Std.Math.DifferentialEquations` (`SolveRk4`, `SolveRk45`), and convert SI values to pixels and fixed ticks at the game boundary.

## Process

- [Arguments](process/arguments.fpas). Print the current program's arguments with `Std.Process`.
- [Run a child](process/child/run.fpas). Pass the path to a built example and its arguments.
  The program forwards the output streams captured by `Child.Run`.
- [Greet](process/commandline/greet.fpas). Pass a name or `--help`. The program uses
  `CommandLine` to parse arguments and generate help.
- [Stop on a signal](process/signals/stop.fpas). Press Control+C within 30 seconds
  to deliver a termination request to the `Signals` subscription.

## Reflection

- [Routes](reflection/routes.fpas). Read a method's route annotation with `Std.Reflection`.

## Signal

- [Spectrum and filter](signal/spectrum_filter.fpas). Recover a 1500 Hz tone and its acoustic wavelength, compare Rectangular and periodic Hann sidelobe leakage, and verify streaming stereo `BiquadFilter` and `FirFilter` chunking equivalence with `Std.Math.Transforms`, `Std.Signal`, and `Std.Physics.Acoustics`.

## Test

- [Addition tests](test/addition.fpas). Declare facts and parameterized cases with
  `Std.Test` and check results with `Std.Test.Assert`. Run the [test project](test/addition.fpasproj).

```sh
bin/fpas test examples/std/test/addition.fpasproj
```

## Text

- [Interpolate expressions](text/format/interpolation.fpas) and [align receipt columns](text/format/receipt.fpas).
- [Insert a record into a message](text/format/messages.fpas) and [validate runtime patterns](text/format/validation.fpas) with `Format.TryText`.
- [Format labels](text/utf8/labels.fpas). Decode input bytes with `Utf8`, split the text with
  `Strings`, and assemble a list with `Builder`.
- [Read and write JSON](text/json/read-write.fpas). Build an object with `Json.Writer`
  and read it with `Json`.
- [Parse numbers](text/parse/numbers.fpas). Read numeric text with `Parse`
  and print the value with `Format`.
- [Search with a pattern](text/regex/search.fpas). Compile and apply a `Regex` pattern.
- [Normalize Unicode](text/unicode/normalize.fpas). Normalize text and fold case with `Unicode`.

## Time

- [Clock](time/clock.fpas). Read Unix time and measure the call with a `Std.Time` monotonic clock.

## Ui

- [Curve editor](ui/gui/curve.fpas). Edit a curve and store each change in the MVU model.
- [Desktop slices](ui/gui/slices.fpas). Swap views and read a file in a
  background job with the [desktop host](../../docs/pascal/std/ui/gui/host.md).
- [Window events](ui/gui/window-events.fpas). Subscribe to focus, file drops,
  timers, and close requests in the [desktop host](../../docs/pascal/std/ui/gui/subscriptions.md).
- [Terminal layout](ui/tui/layout.fpas). Run an interactive MVU application with `Tui.Host`
  and adapt the `Tui.Views` layout to the available width.
  See the layout case in the [terminal tests](../../tests/native/process/terminalexamples.fpas).
- [Headless preview](ui/tui/headless/preview.fpas). Send a synthetic key to `Tui.Headless`
  and read the rendered row with `Tui.Frames`.
- [Terminal timer](ui/mvu/terminal.fpas). Start and cancel deferred work in an `Mvu` session.
- [Mapped job](ui/mvu/composition/load.fpas). Turn a result into an MVU message
  and map the child command into a parent namespace with `Mvu.Composition`.

## Units

- [Trip speed](units/trip.fpas). Parse length and duration text, compute travel speed,
  serialize exact nanoseconds, and recover from an incompatible unit with `Std.Units` and `Std.Units.Text`.
- [Physical vectors](units/vectors.fpas). Compute 2D speed, quarter-turn rotations, perpendicular work,
  3D torque, and rigid frame transforms with `Std.Units.Vectors`.
