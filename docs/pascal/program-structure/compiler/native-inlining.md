# Inline direct calls in loops

In a release build, the [x86-64 backend](../../../../src/fpas/compiler/compiler/backend/x64/generate.fpas)
runs the [loop inliner](../../../../src/fpas/compiler/compiler/ssa/passes/loopinline.fpas) after leaf inlining.
[Scalar optimization](native-backend.md#scalar-ssa) then simplifies the combined graph.
Debug builds and raw runtime routines skip this pass.
The backend also skips global initializers because they run once at startup.
The usual leaf inliner still applies to their calls.

## Select call sites

The caller must have a scheduler poll, 2 to 128 blocks and at most 900 operations.
A poll alone cannot show whether a call repeats.
The pass follows outgoing edges from the call block.
It selects the block only if a path leads back to it.
This check excludes setup code before a loop.

The call must have a direct target and a result.
The target cannot be the caller or the program entry.
The target can have up to eight blocks.
A target with ordinary value parameters can have up to 16 operations.
It can contain up to two direct calls or one block with a scheduler poll.
A target with a poll cannot contain calls.
A nested call cannot target the caller or the target itself.
The pass skips a target that returns the result of a nested call unchanged.
This rule also applies if a postcondition separates the call and the return.

For these calls the pass rejects captures, frame slots, raw stack storage, borrows and owners.
It also rejects indirect calls and reads from global variables.
It keeps tail transfers and aggregate updates in the original routine.
This preserves the call boundary for copy-on-write decisions.
The pass also keeps constructors with traced fields in their original routine for [caller storage](native-layout.md#caller-storage).
It accepts a traced constant only as the direct operand of a raise.
This keeps allocation counts for constants on the normal path in the callee.
The pass can copy integer division and remainder operations in the loop setup.
It skips a callee that repeats either operation in its own loop.

## Local variables

A helper can take a single mutable local variable by reference.
The [splice](../../../../src/fpas/compiler/compiler/ssa/passes/inlinesplice.fpas) must find the local address, exclusive borrow, call and end of the borrow in one block.
The handle cannot escape the call.
The helper can have up to 24 operations and one direct call.
It can only load and store through the handle.
It cannot forward the handle, capture state, raise an error directly or contain a loop.
The splice replaces the borrow with direct accesses to the caller's slot.

## Expand a call

The [splice operation](../../../../src/fpas/compiler/compiler/ssa/passes/inlinesplice.fpas)
binds entry parameters to the call arguments.
For a target with multiple blocks, it copies the blocks and redirects returns to the caller's continuation.
It preserves the arguments on loop edges and the scheduler polls.

Each copied instruction uses the source location of the call.
If the instruction fails, the release stack trace shows the call site in the caller.
The inlined routine has no separate frame or profile entry for that call.

The pass visits the original call sites in reverse order.
It skips the new calls in each copy.
Each caller has a budget of 64 units.
Each successful expansion costs one unit per target block and per target operation.

## Tests

The [SSA tests](../../../../tests/fpas/compiler/unit/ssaloopinline.fpas) check the graph before and after the pass.
They cover repeated calls, loop edges, scheduler polls, recursion, tail transfers, debug mode, aggregate updates and the growth budget.
They also check traced constants, reference fields, global reads and the position of remainder operations.
A separate test checks a call and a return in different blocks.

The [native test](../../../../tests/native/numerics/loopinline.fpas) runs the
[test program](../../../../tests/native/numerics/ssa_loop_inline.fpas) with and without profiling.
It checks the order of effects, live records and array copies.
It also calls the same routine from a global initializer and from the program loop.
Only the calls in the program loop use this optimization.
The profile counts the calls that remain after inlining.
