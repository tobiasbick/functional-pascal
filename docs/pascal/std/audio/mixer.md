# Control an offline mixer

Create one [`Std.Audio`](../audio.md) mixer for each independent mix.
Pass the same writable mixer to each call. A copy is a snapshot of the same logical session, including its voice IDs.
Use `Mixer.Create` again for an independent identity. The mixer identifier has no effect on the samples.
A [session](session.md) runs the same mixer on its own thread for native or simulated output.

## Set capacities

| `Options` field | Default | Range | Purpose |
| --- | ---: | ---: | --- |
| `BlockFrames` | 256 | 1 to 4096 | Maximum frames in one `Render` or `Advance` call |
| `MaxVoices` | 64 | 1 to 256 | Total slots, including feeds |
| `MaxStreams` | 2 | 0 to 16 | Limit for PCM feeds in a mixer or [file streams](session.md#stream-an-audio-file) in a session |
| `MaxCommands` | 256 | 1 to 4096 | Commands in one `Mixer.Apply` call or outstanding [session commands](session.md#handle-full-queues) |
| `MaxReports` | 256 | 1 to 4096 | Active reservations and uncollected reports combined |

`Options.OutputId` selects a [native endpoint](device.md#select-an-output). An empty string requests automatic selection.
Offline and simulated mixers do not open the endpoint.
`Options.IsValid()` checks the limits and rejects a zero character in the ID.
`Render` accepts 1 through `BlockFrames` frames.
A 256-frame block spans about 5.33 ms at 48 kHz. Offline execution has no device deadline.

## Control a voice

`Play(var Mix, Clip, Settings)` and `Feed.Start(var Mix, Layout, Settings)` take `Playback` settings.
A clip returns a `Voice`. A feed returns a `Feed` with its own `Id()` for controls and reports.
A full mixer rejects a new voice and preserves all active voices.

| Setting | Default | Rule |
| --- | --- | --- |
| `Group` | `Bus.Effects` | Select `Effects`, `Music` or `Speech`. `Master` controls the final sum. |
| `Gain` | 1 | Linear multiplier from 0 to 16 |
| `Pan` | 0 | -1 selects left, 1 selects right. The center preserves both channels. |
| `Rate` | 1 | Speed and pitch multiplier from 0.0625 to 16 |
| `FadeIn` | 0 | Output frames from silence to the initial gain |
| `Repeat` | `None` | Use `Some(Loop(First := 20, Past := 60))` to play frames 0 through 59, then repeat frames 20 through 59. |

Use `Mix.State(Id)` to read `VoiceState`. Its `Position` contains the next source `Frame` and a `Fraction` in [0, 1).
`Buffered` includes the current source frame. For a looping clip this counts to the end of the stored data.
Use `Control(var Mix, Id, Action)` to apply a `Change` before the next render.

| `Change` | Effect |
| --- | --- |
| `Pause` and `Resume` | Freeze or resume the source position and voice ramp. |
| `Gain(Target, Frames)` | Ramp from the current gain to the new target. |
| `Pan(Value)` | Change mono pan or stereo balance immediately. |
| `Rate(Value)` | Change speed and pitch together. Keep the fractional position. |
| `Seek(Frame)` | Move to a source frame and clear the fractional position. Seeking to the exact end completes the voice. |
| `Repeat(Range)` | Select a new loop or use `None` to continue to the source end. |
| `Stop(Frames)` | Fade to silence and release the voice. A paused voice or a feed awaiting prefill stops immediately. |

A loop requires `0 <= First < Past <= Clip.Frames()`. Its exclusive end must be ahead of the current cursor.
A seek requires a frame from zero through the source length. For a loop it must stay below `Past`.
Clips and session file streams support seeks and loops. A caller-supplied feed returns `InvalidState` for either change.
While a stop ramp runs, `Stopping` is true and the mixer rejects more changes to that voice.
A voice that runs out of source frames during a stop ramp ends at that boundary.

## Change several levels

`SetBusGain(var Mix, Group, Gain, Frames)` controls one group or `Bus.Master`.
All ramps use 0 through 2147483647 output frames. Zero applies the target immediately.
A nonzero ramp takes the first step on the next sample. The final sample uses the target.
A bus advances once per output frame, including silent frames.

Use `Mixer.Apply(var Mix, Commands)` to apply an ordered array of `Command.Control(Id, Action)` and
`Command.BusGain(Group, Target, Frames)` at one boundary.
The mixer validates each change against the preceding changes.
If one fails, the original state and pending reports stay unchanged.
Each operation completes synchronously on the caller's thread.

## Supply a feed

1. Get the [source format](wav.md#read-by-frame) and call `Feed.Start(var Mix, Layout, Settings)` without a loop. Save the returned feed as `Pipe`.
2. Read complete clips of up to 1024 frames. Supply them with `Pipe.Push(var Mix, Chunk)`.
3. Start rendering after queuing 3072 frames or reaching the end of the file.
4. Use `Mix.State(Pipe.Id())` to check `Buffered` before each refill.
5. After the last block, call `Pipe.Finish(var Mix)` once. Render until the [terminal report](#collect-completions).

A feed retains up to 8192 source frames. This is 65536 sample bytes for stereo.
The mixer stores these frames in eight pages of 1024 frames each.
A complete aligned page can use the decoder's sample array directly.
A partial write preserves unread samples in the same page. Interpolation also works across the last page and the first.
The caller's clip and temporary copies during an append need additional space.
`Push` requires an exact format match. If the complete block cannot fit, `Full` leaves the feed unchanged.
A feed waits silently for initial prefill. `Finish` closes input and makes any remaining frames ready to drain.

During starvation the mixer emits silence for that voice and keeps the missing source position.
Linear interpolation can require the next block even when one source frame remains.
A stop ramp still ends on time during starvation. The [streaming example](examples.md#inspect-an-audio-file) refills before each render.

## Collect completions

Each admission reserves one report. A slot becomes reusable immediately when its voice ends.
The report remains available until `Poll(var Mix)` returns `Some(Completion)`.
`Completion` contains `Id`, `Reason`, `Position` and the exclusive `OutputFrame`.
`EndReason.Completed` marks natural completion. `EndReason.Stopped` marks an explicit stop.
Reports follow output time. Simultaneous completions within one block follow slot order.

| `AudioError` | Recovery |
| --- | --- |
| `InvalidOptions` or `InvalidRange` | Check the settings, command or requested frame count. |
| `InvalidData` | Supply a nonempty clip in the expected format. |
| `VoiceLimit` or `StreamLimit` | Wait for a slot or stop an active voice. |
| `ReportLimit` | Collect pending reports or wait for an active voice to finish. |
| `LimitExceeded` | Reduce the command count or start a new mixer if its counters are exhausted. |
| `Full` | Render more frames and retry the entire block. |
| `Closed` | Start a new feed for more input. |
| `StaleVoice` | Discard an expired ID or use its original mixer. |
| `InvalidState` | Check the source kind and whether the voice is stopping. |
| `SessionUnavailable` | Check the host source of [random bytes](../crypto/random.md). |

## Sample rules

Process voices in slot order. Use 24 fractional bits for the rate multiplier.
Advance the source by its sample rate times the quantized multiplier divided by 48000.
Keep the integer remainder between frames. A wrap retains the overshoot, including the fractional part.
Interpolate linearly to the next sample, the loop start or the held final sample.

Mono starts with the same value on both channels. Stereo retains its original channels.
Positive pan multiplies the left channel by `1 - Pan`. Negative pan multiplies the right channel by `1 + Pan`.
Apply voice and group gains, accumulate in `float64` and apply master gain.
Centered stereo voices with equal sample rate, unit playback speed, integral source position, and constant gains take a contiguous widening block loop.
The loop auto-vectorizes and matches the scalar result bit for bit.
Limit each channel to [-1, 1] before the final `float32` conversion.
Count a channel as clipped only if its absolute value exceeds 1 before rounding.
Both channels of a frame use the same master gain.
Linear interpolation does not remove frequencies above the output Nyquist limit. See [measurements](benchmark.md).

## Source

- [Settings and public value types](../../../../src/fpas/std/audio/model.fpas)
- [Shared controls, bus levels and block rendering](../../../../src/fpas/std/audio/mixer/engine.fpas)
- [Voice slots, IDs and completion reports](../../../../src/fpas/std/audio/mixer/pool.fpas)
- [Controls and feed storage](../../../../src/fpas/std/audio/mixer/voices.fpas)
- [Gain ramps](../../../../src/fpas/std/audio/mixer/ramps.fpas)
- [Resampling and accumulation](../../../../src/fpas/std/audio/mixer/render.fpas)
- [Stereo limiter on x86-64](../../../../src/fpas/std/audio/mixer/x64.fpasm) and [portable limiter](../../../../src/fpas/std/audio/mixer/portable.fpas)
