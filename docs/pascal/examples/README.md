# Examples by task

For a standalone program, copy the complete source into `main.fpas` and run `fpas run main.fpas`.
Compare the output with the text below the program.
For a project or a program with external dependencies, follow the linked setup instructions.

## Learn the language

| Task | Example |
| --- | --- |
| Compile a small application | [Hello world](../getting-started/hello-world.md) |
| Grow one calculation into a tested project | [Receipt](../getting-started/first-program.md) and [shared unit](../getting-started/first-project.md) |
| Count characters and UTF-8 bytes | [String length](../language/types/strings.md#count-scalars-and-bytes) |
| Change a copy without changing the original | [Arrays](../language/types/arrays.md#change-a-copy) and [record updates](../language/types/records.md#move-a-point) |
| Count occurrences in insertion order | [Dictionary](../language/types/dictionaries.md#count-repeated-words) |
| Model a state with optional data | [Seat reservation](../language/types/enums.md#read-a-payload) |
| Match a value with a guard | [Shipping label](../language/pattern-matching/syntax.md#match-a-guarded-value) |
| Pass a function that keeps local state | [Label prefix](../language/functions/closures.md#return-a-nested-function) |
| Reuse one routine for different types | [Generic comparison](../language/functions/generic-routines.md#reuse-a-comparison) |
| Check preconditions and postconditions | [Capacity](../language/functions/contracts.md#check-a-return-value) |
| Propagate an expected error | [Greeting](../language/error-handling/option-result.md#report-a-missing-value) |
| Observe automatic cleanup | [Resource owners](../language/error-handling/resources.md#observe-cleanup-order) |
| Filter, transform and sum readings | [Functional programming](../functional/README.md) |
| Combine parallel partial sums | [Array reduction](../language/concurrency/parallel.md#combine-results) |
| Correct a compile error | [Diagnostic examples](../tools/corrections.md) |

## Use libraries and applications

For files in the repository, follow the [standard library example instructions](../../../examples/std/README.md).

| Task | Example and requirements |
| --- | --- |
| Write a file and inspect its directory | [Scratch report](../../../examples/std/io/fs/temp/scratch.fpas) on a filesystem with hard links |
| Process text from standard input | [Copy lines](../../../examples/std/io/streams/copy-lines.fpas) with piped input |
| Write and read JSON | [JSON object](../../../examples/std/text/json/read-write.fpas) |
| Send an HTTP request | [Buffered request](../std/net/http.md#buffered-requests) with a local server on port 8080 |
| List local models or stream an answer | [Local chat](../std/ai/openai.md#run-the-example) with an OpenAI-compatible server |
| Sum values from a worker | [Mailbox](../../../examples/std/execution/mailboxes/sum.fpas) |
| Replay game input without a window | [Fixed ticks](../std/game.md#run-the-replay-example) and [explicit turns](../std/game.md#process-turns-and-replay) |
| Follow a walking character across parallax layers and play each footstep once | [Night Mail](../std/game/courier.md) with a native window or a headless replay |
| Jump onto a platform and compare landing ticks across frame rates | [Night Mail delivery](../std/game/jump.md) with `--jump` |
| Change a tile map projection and build across four regions | [Lantern Isles](../std/game/isles.md) with square and hexagonal islands |
| Pick a destination, pay for movement and close a road | [Travel across Lantern Isles](../std/game/travel.md) with [navigation](../std/game/navigation.md) |
| Drag cargo to an island or confirm a delivery by keyboard | [Harbor Lights](../std/game/harbor.md) with [game controls](../std/game/ui.md) |
| Play a hex patrol or a real-time delivery | [Beacon Watch and Lamp Relay](../std/game/missions.md) with [save and resume](../std/game/missions-save.md) |
| Call an operating system function | [Process ID](../language/basics/target-directives.md) or [byte count](../language/functions/c-imports.md#count-bytes-with-a-system-library) |
| Import your own C function | [C library and FPAS caller](../language/functions/c-imports.md) with a C compiler |
| Build a desktop interface | [Desktop slices](../../../examples/std/ui/gui/slices.fpas) with the [desktop host run instructions](../std/ui/gui/host.md#run-the-example) |
| Navigate a terminal interface | [Terminal layout](../../../examples/std/ui/tui/layout.fpas) |

[Handbook](../README.md) · [Example checks](../program-structure/build/documentation-examples.md)
