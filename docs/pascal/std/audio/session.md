# Control a simulated audio output

Use [`Std.Audio`](../audio.md) to send clips to a mixer on its own OS thread.
The simulated device returns stereo samples to your program. It uses no speakers, driver or window.
Only `Advance` moves its output clock. Use it to compare samples or test game sound commands at exact frame boundaries.

Run `fpas doc Std.Audio.Session` to inspect the available methods.

## Start a session

1. Enter [`Threads.Run`](../execution/threads.md) once. Reserve one child thread for each live session.
2. Pass the current `Threads.Scope` and [`Options`](mixer.md#set-capacities) to `Session.OpenSimulated`.
3. Bind the session with `using const`. Keep it on the calling thread inside this scope.
4. Send commands and collect events. Request a block when the simulated device needs samples.

Save this program as `move.fpas`. Run `fpas run move.fpas` with the installed SDK.
The first command starts the clip. The second moves it to the left before the first sample.

```pascal run
program MoveSound;

uses Std.Audio as A;
uses Std.Console as Console;
uses Std.Execution.Threads as Threads;

function Play(Within: Threads.Scope): result of (int64, A.AudioError);
ensures (Value: result of (int64, A.AudioError)): not Value.IsOk() or (Value.Unwrap() = 3);
begin
  const Sound: A.Clip := try A.Clip.FromPcm(A.Format(), [1.0, 0.5, -1.0]);
  using const Audio: A.Session := try A.Session.OpenSimulated(Within, A.Options());
  const Id: A.Voice := try Audio.Play(Sound, A.Playback());
  discard try Audio.Control(Id, A.Change.Pan(-1.0));

  const Block: A.Block := try Audio.Advance(3);
  Console.WriteLn($"Left {Block.Samples[0]} right {Block.Samples[1]}");
  return Ok(Block.Frames());
end function;

begin
  Console.WriteLn(Threads.Run(Play, 1).Unwrap());
end;

end program;

```

```text stdout
Left 1 right 0.0
3
```

The program uses `Unwrap` for a short example. See the [two-voice example](examples.md#simulate-stereo-output) for error handling and event collection.

## Send commands

The output thread owns the mixer. It processes commands in the order that the caller submits them.
It waits for a command, a device request or closure when the queue is empty.
It can start and stop voices without a device request.

| Call on the session | Successful result |
| --- | --- |
| `Play(Sound, Settings)` | A reserved `Voice` for a nonempty `Clip` and valid [`Playback` settings](mixer.md#control-a-voice) |
| `Control(Id, Action)` | `true` when the queue accepts the [`Change`](mixer.md#control-a-voice) |
| `SetBusGain(Group, Gain, Frames)` | `true` when the queue accepts the gain ramp |
| `Poll()` | The oldest unread `Event` in `Some`, or `None` when the queue is empty |
| `Advance(Frames)` | A [`Block`](../audio.md#drive-the-mixer) with exactly `Frames` stereo pairs at 48000 Hz |

`Play`, `Control`, `SetBusGain` and `Poll` return without waiting for the worker.
A voice ID is valid for commands as soon as `Play` returns it.
The caller can use one immutable clip for several voices. Load [WAV clips](wav.md) before calling `Play`.
A [PCM feed](mixer.md#supply-a-feed) belongs to an offline mixer.

`Advance` waits for all earlier commands and the requested block.
Request 1 through `BlockFrames` frames. A request outside this range returns `InvalidRange` and leaves the clock unchanged.
The worker publishes events for this block before it returns the block.
An explicit request with no playing voices produces silence and advances the clock.

## Collect events

Call `Poll` until it returns `None`. A later call can collect events that the worker publishes after this check.
`OutputFrame` counts stereo frames from the start of the session.

| `Event` | Meaning |
| --- | --- |
| `Started(Id, OutputFrame)` | The mixer started this voice at the specified boundary. A pause can still precede its first sample. |
| `Ended(Report)` | The [completion](mixer.md#collect-completions) gives the ID, final source position, output boundary and reason, `Completed` or `Stopped`. |
| `Rejected(Id, Action, Reason, OutputFrame)` | The worker rejected this control at this boundary. It left the voice unchanged. |

An ID from another session or mixer returns `StaleVoice` immediately.
The worker checks the generation and state when it handles a control.
For example, a queued stop can reach a slot after the clip ended. The worker reports `Rejected` with `StaleVoice`.
The replacement voice keeps playing.

## Handle full queues

The session uses bounded [mailboxes](../execution/mailboxes.md).
Each successful `Play` reserves one slot and space for its start and terminal events.
The mixer reuses the lowest free slot. A new generation distinguishes the next voice in that slot.

| Admission error | Recovery |
| --- | --- |
| `VoiceLimit` | Wait for a voice to end or stop one. `MaxVoices` includes queued and paused voices. |
| `ReportLimit` | Read terminal events. `MaxReports` counts all accepted plays whose `Ended` event is still outstanding. |
| `Full` | Let the worker process commands and collect rejections. `MaxCommands` includes unread `Rejected` events. |

A failed `Play` releases all reservations from that attempt.
The event queue holds up to `2 * MaxReports + MaxCommands` entries.
A device request has a separate position in the command queue. It can proceed when all command positions are in use.

## Close a session

Call `Close()` to collect final events, or let `using const` close the session on scope exit.
Closing stops admission and wakes the worker even when the command queue is full.
The worker processes accepted commands. It ends the remaining voices at the current output boundary, including paused voices and unfinished fades.
`Close` joins the worker. Calling it again has no effect.
After closure, `Poll` can drain the remaining events. Commands and `Advance` return `Closed`.

Invalid limits return `InvalidOptions` before startup. A failure to create a mixer identity returns `SessionUnavailable`.
If the worker misses the two-second startup wait, the session cancels the start, joins the worker and returns `StartupTimeout`.
Check the thread limit if another child occupies the last slot.
If a block reply takes more than ten seconds, the session shuts down and returns `OutputTimeout`.
These waits detect missing replies. They do not determine the sample rate.

## Source

- [Session lifetime and public operations](../../../../src/fpas/std/audio/session/lifetime.fpas)
- [Command admission, events and queue capacity](../../../../src/fpas/std/audio/session/protocol.fpas)
- [Output thread and simulated device requests](../../../../src/fpas/std/audio/session/worker.fpas)
- [Sample and lifetime tests](testing.md)
