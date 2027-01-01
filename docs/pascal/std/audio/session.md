# Control an audio session

Use [`Std.Audio`](../audio.md) to mix clips and file streams on a dedicated OS thread.
A [native device](device.md) requests samples as it plays. The simulated device returns stereo samples to your program.
Only `Advance` moves its output clock. Use it to compare samples or test game sound commands at exact frame boundaries.

Run `fpas doc Std.Audio.Session` to inspect the available methods.

## Start a session

1. Enter [`Threads.Run`](../execution/threads.md) once. Reserve one child per session and one more per active file stream.
2. Pass the current `Threads.Scope` and [`Options`](mixer.md#set-capacities) to `Session.Open` or `Session.OpenSimulated`.
3. Bind the session with `using const`. Keep it on the calling thread inside this scope.
4. Send commands and collect events. For simulated output, request blocks with `Advance`.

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
  Console.WriteLn($'Left {Block.Samples[0]} right {Block.Samples[1]}');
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
An idle worker waits for a command, a decoder reply, a device request or closure.
It can start and stop voices without a device request.
It handles up to 64 messages before it checks the device again. Decoder replies count toward this limit.

| Call on the session | Successful result |
| --- | --- |
| `Play(Sound, Settings)` | A reserved `Voice` for a nonempty `Clip` and valid [`Playback` settings](mixer.md#control-a-voice) |
| `PlayStream(Path, Settings)` | A reserved `Voice` for a WAV, MP3 or FLAC file. The decoder opens `Path` on its own thread. |
| `Control(Id, Action)` | `true` when the queue accepts the [`Change`](mixer.md#control-a-voice) |
| `SetBusGain(Group, Gain, Frames)` | `true` when the queue accepts the gain ramp |
| `Poll()` | The oldest unread `Event` in `Some`, or `None` when the queue is empty |
| `Measure()` | [Measurements](#measure-a-session) since the previous call on either kind of session |
| `OutputInfo()` | The [endpoint properties](device.md#select-an-output) or `None` for simulated output |
| `WaitIdle(TimeoutMs)` | `true` when [native playback has drained](device.md#play-and-finish), or `false` after the timeout |
| `Advance(Frames)` | A simulated [`Block`](../audio.md#drive-the-mixer) with exactly `Frames` stereo pairs at 48000 Hz |

`Play`, `Control`, `SetBusGain` and `Poll` return without waiting for the worker.
You can send commands as soon as `Play` or `PlayStream` returns the ID.
The caller can use one immutable clip for several voices. Load [WAV](wav.md), [MP3](mp3.md) or [FLAC](flac.md) clips before calling `Play`.
A [PCM feed](mixer.md#supply-a-feed) belongs to an offline mixer.

`Advance` on a native device and `WaitIdle` on a simulated device return `InvalidState`.
On a simulated device, `Advance` waits for all earlier commands and the requested block.
Request 1 through `BlockFrames` frames. A request outside this range returns `InvalidRange` and leaves the clock unchanged.
The worker publishes events for this block before it returns the block.
An explicit request with no playing voices produces silence and advances the clock.

## Measure a session

Call `discard try Audio.Measure()` after warmup. This call enables timing until the session closes and returns empty counters.
Call `const Stats: A.Measurements := try Audio.Measure()` to read the interval and start the next one.
Both calls wait for earlier commands. They leave the event queue and the playback clock unchanged.
If admission returns `Full`, the current interval continues.

| Field | What the worker counts |
| --- | --- |
| `Frames` | Stereo frames rendered, including silence |
| `Blocks` | Calls to the mixer, including short blocks |
| `FullBlocks` | Calls that rendered exactly `Options.BlockFrames` frames |
| `MixNs` | Elapsed nanoseconds inside the mixer for the first 512 full blocks in order |
| `Late` | Calls that took longer than the duration of their own output, including short blocks |
| `Starved` | Missing output frames summed over running streams |
| `Underruns` | [Empty device queues or playback underruns](device.md#select-an-output). Simulated output always reports zero. |
| `Commands` | Play, stream, control and bus gain commands that the worker processed |
| `CommandNs` | Total elapsed nanoseconds that the worker spent processing these commands |

`FullBlocks` continues to increase after the time array fills.
For complete timing data, read often enough that `Stats.FullBlocks = Stats.MixNs.Length()`.
Short blocks can account for all calls on a device with a small period.
Timing excludes file reads, waits for the device and sample transfer.
Use the [playback benchmark](benchmark.md#measure-playback) to measure the time that the caller spends in `Advance` separately.

## Stream an audio file

Use `Audio.PlayStream(Path, A.Playback(Group := A.Bus.Music))` for long [WAV](wav.md), [MP3](mp3.md) or [FLAC](flac.md) files.
For MP3 the decoder scans the frame headers before prefill. Seek and loop positions use the decoded timeline after trimming.
For FLAC, the decoder reads the metadata and the first frame header before prefill. If the total frame count is unknown, it scans all frames first.
Keep the file unchanged while it plays. The [music example](examples.md#stream-music-with-effects) uses `Threads.Run` with a limit of two.
Choose a limit of at least three for two simultaneous tracks in one session.

A nonempty path and valid settings allow the session to reserve a voice.
The decoder opens the file and reads up to 1024 source frames per request.
The mixer keeps up to 8192 source frames per file. A full buffer lets the decoder sleep.
During initial prefill, the voice contributes silence. The output thread sends `Started` when 3072 frames are ready or a shorter file reaches its end.
Wait for this event before the first `Advance` if you want music to start at frame zero.

`Advance` waits for the mix only. It can run faster than file input.
If an active stream runs out of samples, the mixer inserts silence for that voice and counts the missing frames in `Block.Starved`.
Other voices continue. The stream resumes at the missing position.

Use `Change.Seek(Frame)` to move to an absolute source frame. Use `Change.Repeat(Range)` to set or remove a [loop](mixer.md#control-a-voice).
Both commands clear buffered samples and invalidate pending reads. The stream fills again without a second `Started` event.
The decoder joins the loop end and start in the same block when necessary.
A stop before playback or during a pause ends the voice immediately.

The decoder checks the actual length when the header arrives.
A position or loop outside the file at that point produces `Failed`.
After opening, an invalid change produces `Rejected` and preserves playback.
A failed open or read ends the voice. Each file has at most one outstanding read.
The owner joins retired decoder threads before admitting another stream and at session closure.

## Collect events

Call `Poll` until it returns `None`. A later call can collect events that the worker publishes after this check.
`OutputFrame` counts mixed stereo frames from the start of the session. Device buffering can delay playback.

| `Event` | Meaning |
| --- | --- |
| `Started(Id, OutputFrame)` | The mixer started this voice at the specified boundary. A pause can still precede its first sample. |
| `Ended(Report)` | The [completion](mixer.md#collect-completions) gives the ID, final source position, output boundary and reason, `Completed` or `Stopped`. |
| `Failed(Id, Reason, OutputFrame)` | The voice ended with an error. This event replaces `Ended` and can occur before `Started`. |
| `OutputFailed(Reason, OutputFrame)` | The [device stopped](device.md#handle-device-errors). Close the session before you open another one. |
| `Rejected(Id, Action, Reason, OutputFrame)` | The worker rejected this control at this boundary. It left the voice unchanged. |

An ID from another session or mixer returns `StaleVoice` immediately.
The worker checks the generation and state when it handles a control.
For example, a queued stop can reach a slot after the clip ended. The worker reports `Rejected` with `StaleVoice`.
The replacement voice keeps playing.

## Handle full queues

The session uses bounded [mailboxes](../execution/mailboxes.md).
Each successful `Play` or `PlayStream` reserves one slot and space for its start and terminal events.
The mixer reuses the lowest free slot. A new generation distinguishes the next voice in that slot.

| Admission error | Recovery |
| --- | --- |
| `VoiceLimit` | Wait for a voice to end or stop one. `MaxVoices` includes queued and paused voices. |
| `StreamLimit` | Wait for a stream to end or stop one. `MaxStreams` defaults to two. Zero disables file streaming. |
| `ReportLimit` | Read terminal events. `MaxReports` counts all plays with an outstanding `Ended` or `Failed` event. |
| `Full` | Let the worker process commands and collect rejections. `MaxCommands` includes unread `Rejected` events. |

A failed admission releases all reservations from that attempt.
The owner and worker share three [atomic counts](../execution/atomics.md) for streams, reports and commands.
A compare-and-exchange increments a count only if a position is available.
The owner releases a stream position after joining its retired decoder.
Reading a terminal event releases its report position. Reading a rejection releases the command position.
The worker releases other command positions after processing the command.
A separate stop flag signals closure. The queues still carry requests, replies and events.
The event queue holds up to `2 * MaxReports + MaxCommands + 1` entries. The extra position holds an output failure.
The command queue reserves one position for a device request and one reply per decoder. These positions remain available when all command positions are in use.

## Close a session

Call `Close()` to collect final events, or let `using const` close the session on scope exit.
Closing stops admission and wakes the worker even when the command queue is full.
A native device discards any samples still in its buffer.
The worker processes accepted commands. It ends the remaining voices at the current output boundary, including paused voices and unfinished fades.
`Close` joins the output thread and all decoders. Each decoder closes its file on exit. Calling `Close` again has no effect.
After closure, `Poll` can drain the remaining events. Commands, `Measure`, `WaitIdle` and `Advance` return `Closed`.

Invalid limits return `InvalidOptions` before startup. A failure to create a mixer identity returns `SessionUnavailable`.
If the worker misses the two-second startup wait, the session cancels the start, joins the worker and returns `StartupTimeout`.
A decoder that misses its two-second opening deadline reports `Failed` with `StartupTimeout`. Check the thread limit if another child occupies the last slot.
If a measurement or simulated block reply takes more than ten seconds, the session shuts down and returns `OutputTimeout`.
These waits detect missing replies. They do not determine the sample rate.

## Source

- [Session lifetime, voice admission and public operations](../../../../src/fpas/std/audio/session/lifetime.fpas)
- [Commands, events and queue capacity](../../../../src/fpas/std/audio/session/protocol.fpas)
- [Atomic reservation and release](../../../../src/fpas/std/audio/session/reservations.fpasm)
- [Playback counters and timing samples](../../../../src/fpas/std/audio/session/metrics.fpas)
- [Native playback and simulated requests](../../../../src/fpas/std/audio/session/output.fpas)
- [Mixer commands and decoder replies](../../../../src/fpas/std/audio/session/worker.fpas)
- [File ownership and block reads](../../../../src/fpas/std/audio/session/decoder.fpas)
- [Buffering, seeks and loops](../../../../src/fpas/std/audio/session/streams.fpas)
- [Sample and lifetime tests](testing.md)
