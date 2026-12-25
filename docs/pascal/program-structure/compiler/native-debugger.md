# Native debugger implementation

The emitter binds the debugger entry and inserts instruction probes in debug
images. A probe passes the current frame to the FPAS debugger. The runtime
uses the source map to find the file, line, and routine. It evaluates a stop
on entry to a new frame or on a change of source line.

The debugger reads `FPAS_DEBUG_COMMANDS` and `FPAS_DEBUG_EVENTS` when it starts.
A dash for the command path borrows standard input. The debugger reads
UTF-8 command lines and writes each JSON event to the event file. Windows
opens the paths as UTF-16. The CLI reads the events while the application runs.

The debugger stores breakpoints, the step mode, and caller identities in raw
memory. A stack request follows the active execution and its parent executions.
A locals request reads slots whose lexical scope includes the current instruction.
It filters binding names before applying the output limit. A conditional
breakpoint reads the same visible slots at a matching probe and evaluates
the condition without running application code.
The debugger truncates string previews at a UTF-8 character boundary.

An independent task scope uses the worker gate to serialize debug probes.
A stop keeps the gate until the debugger resumes the program. The session
records the stopped thread when a step command sets the step mode.

The session reads commands of up to 4095 bytes and holds up to 64 breakpoints.
It shows up to 64 frames or bindings per event. After 256 normal events it
writes a limit error and detaches. Detach, quit, and process exit close the
owned streams and release the session.

See [Debugging FPAS programs](../cli/debugging.md) for commands and report fields.

## Source

- [Session and stepping](../../../../src/fpas/runtime/native/runtime/debugger.fpas)
- [Breakpoint table](../../../../src/fpas/runtime/native/runtime/debugger/breakpoints.fpas)
- [Breakpoint conditions](../../../../src/fpas/runtime/native/runtime/debugger/conditions.fpas)
- [Command reader](../../../../src/fpas/runtime/native/runtime/debugger/commands.fpas)
- [UTF-8 validation](../../../../src/fpas/runtime/native/runtime/utf8.fpas)
- [Event output](../../../../src/fpas/runtime/native/runtime/debugger/events.fpas)
- [Stack and bindings](../../../../src/fpas/runtime/native/runtime/debugger/stack.fpas)
- [Platform streams](../../../../src/fpas/runtime/native/runtime/debugger/streams.fpas)
- [Environment flag and path reader](../../../../src/fpas/runtime/native/runtime/environment.fpas)
- [JSON string encoding](../../../../src/fpas/runtime/native/runtime/json.fpas)
- [Frame source lookup](../../../../src/fpas/runtime/native/runtime/framelocation.fpas)
- [Native debugger tests](../../../../tests/native/debugger/debuggertests.fpas)
- [Independent scope debug test](../../../../tests/native/ffi/foreign.fpas)
