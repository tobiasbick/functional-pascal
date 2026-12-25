# Debugging FPAS programs

Use `fpas debug` with a source file or a program project. The debugger pauses
at the first mapped source line outside the SDK. At a terminal each stop shows the
reason, routine, file, line number and the corresponding line of source.
Pass arguments for the program after `--`.
Use [`fpas test --debug`](testing.md#debug-one-test-case) to run a single test
case with the same debugger.

```sh
bin/fpas debug tests/native/debugger/debugger.fpas --command "break debugger.fpas:13" --command continue --command locals
bin/fpas debug tests/native/debugger/debugger.fpas --command "break debugger.fpas:13 if Value = 4" --command continue --command "locals --filter Temp"
bin/fpas debug app.fpasproj --commands debug.txt -- input.txt
bin/fpas debug app.fpasproj --commands -
```

The first example stops at the assignment in the [debugger fixture](../../../../tests/native/debugger/debugger.fpas).
At that line, `locals` includes the binding `Temporary`.
Use repeated `--command` options for a short batch. Use `--commands FILE` for a
UTF-8 script with one command per line. Blank lines and lines starting with
`#` are ignored. With no command options, FPAS prints the initial stack and
locals, then continues.

Use `--commands -` for a live session. Keep stdin open, read a `stopped` event,
then send one command followed by a newline. This mode reserves stdin for
debugger commands. Use batch mode for programs that read stdin.

## Commands

| Command | Behavior |
| --- | --- |
| `break FILE:LINE [if CONDITION]` | Set or replace a breakpoint on the given one-based line. The path can match by components from the end. |
| `clear` | Remove all breakpoints. |
| `continue` | Run to a breakpoint or program exit. |
| `step` | Stop at the next source line or routine entered, including a called routine. |
| `next` | Stop at the next source line in the current routine or a caller. |
| `out` | Run to a source line in a caller. |
| `stack` | Report stack frames from the current routine to its callers. |
| `locals [FRAME] [--filter TEXT]` | Inspect visible parameters and local bindings. Frame 0 is the current routine. The filter matches a case-sensitive substring of each name before truncation. |
| `detach` | Resume the program and end debugger stops. End of command input also detaches. |
| `quit` | Terminate the paused program immediately. |

Step commands skip SDK source lines. In an independent task scope, `step`,
`next`, and `out` follow the thread that stopped. A breakpoint can
stop the caller or a task thread. At a stop, the managed threads pause at FPAS safepoints. A thread
inside a native C call can finish that call and waits before reentering FPAS.

A breakpoint request matches executed lines by absolute path or a path
suffix. Use `<sdk>/std/` for the SDK root in an
SDK breakpoint request. Stop and stack events show absolute source paths.

A condition reads a visible parameter or local binding in the frame that
reaches the line. Use a boolean name such as `Ready` or `not Ready`.
Compare an integer of up to 64 bits with a decimal literal using `=`,
`<>`, `<`, `<=`, `>`, or `>=`, for example `Count >= -2`. Names are
case-sensitive. A missing binding or incompatible type makes the condition
false. Conditions support direct binding reads and comparisons with a
literal. On a false condition, `continue` keeps running.

Inspection reads stored values. It displays booleans, integers through 64
bits, Float64, and string previews. Aggregates display their kind and size.
Borrowed values and other numeric formats display their kind without a value.

## Reading events

With redirected stdout, the debugger writes JSON Lines by default.
Use `--json=false` for the text display or `--json` for the protocol at a terminal.
Use `--progress=jsonl` for a separate progress stream on stderr.
Its `debug.stopped` record contains `file`, `line`, `routine`,
`reason` and `source`. If FPAS cannot read that line, `source` is null.

| Event | Data |
| --- | --- |
| `session` | Protocol version. |
| `stopped` | Stop reason, file, line, and routine. |
| `breakpoint`, `breakpoints-cleared` | Changes to the breakpoint list. A relative breakpoint selector appears as `selector`. Conditional breakpoints include `condition`. |
| `stack` | An array of frames with indices and source locations. |
| `locals` | A frame index and an array of bindings with names, kinds, and values. |
| `output` | The program's stdout or stderr. UTF-8 chunks use `text`. Other chunks use `hex`. |
| `error` | A debugger command or session error. |
| `quit` | The debugger terminated the paused program on request. |
| `exited` | The program's `exitCode` or terminating `signal`. |

Each line is one JSON object. Integer values use decimal strings to preserve
the full precision. A runtime failure appears as stderr output and keeps its
[FPAS stack trace](../compiler/native-compiler.md#runtime-diagnostics).
Consume output events independently of debugger stops.

The default session timeout is 120 seconds. Use `--timeout-ms 0` to disable it.
A timeout returns status 124. A command error returns status 2.
On normal completion, FPAS returns the program's exit status.

See the [native debugger](../compiler/native-debugger.md) for the probe, command, and event limits.
