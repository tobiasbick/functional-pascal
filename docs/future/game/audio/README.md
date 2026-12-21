# Milestone 3. Audio output and mixing

Deliver `Std.Audio` independently of the [window](../milestone-1/window.md), renderer and [game engine](../engine.md).
Use a console program to play a quiet tone, repeat a short sound over itself and stream a longer WAV file.
Build the mixer, resampler, [decoders](formats.md) and OS adapters in FPAS.

## Proposed contract

| Operation | Input | Result and lifetime |
| --- | --- | --- |
| `Outputs` | Current host | Snapshot of available endpoints and known capabilities. Revalidate an ID when opening. |
| `Open` | An existing thread scope, output preference and limits | A scoped session after the output worker confirms the actual format and buffer size |
| `LoadClip` | File path and decoded size limit | Immutable PCM clip. Decode once before the game needs it. |
| `Play` | Borrowed session, source and playback settings | A new voice ID on admission. Replaying a clip starts an independent cursor. |
| `Push` and `Finish` | A live PCM feed voice and complete frames, or end of input | Accepted, full or closed. A full queue consumes no frames. |
| `Control` | Voice ID and a change to play state, gain, pan, rate, loop or fade | Command admission or a stale ID, unavailable operation or queue error |
| `SetBusGain` | Effects, music, speech or master gain | A ramp applied to the selected group |
| `Poll` | Borrowed session | An optional start, completion, stop, failure or device event |

Use sources for a clip, a streamed file, a tone and application-supplied PCM.
Keep files and native buffers out of public voice IDs. Check session, slot and generation on each command.
Keep a terminal result for each admitted voice until collected. Reserve storage at admission.
If no voice slot is free, return `VoiceLimit`. If report storage is full, reject admission until the caller consumes reports.
Reclaim a stopped voice independently of its pending report. Never silently replace another voice.
A queued request can fail later. Report the reason against its ID.
A session release stops admission and invalidates remaining IDs.

## 3.1. Mix offline

1. Define a frame as one sample per channel at the same instant.
   Use interleaved stereo `float32` at 48000 frames per second for the first mix format.
   Reject nonfinite input. Convert mono, source rates and the actual device format at explicit boundaries.
2. Start with a 256-frame block, 64 active voices, two streamed sources and 256 commands.
   Treat these as proposed defaults. Process a smaller last block without writing past its end.
3. Give each voice its own fractional source position, gain ramp and playback rate.
   Preserve phase across blocks. Start with linear interpolation and measure aliasing before selecting a better filter.
   A rate change alters speed and pitch together.
4. Define loop points in decoded source frames with an exclusive end. Preserve the fractional remainder at wrap.
   Use sample counts for fades. Pause freezes the source cursor. Stop releases the voice after its final ramp.
5. Apply mono panning or stereo balance, then group and master gains.
   Accumulate voices in stable order. Limit the final output to the supported range and count clipped samples.
6. Use synthetic silence, impulses, opposite channels and two overlapping tones.
   Render the same sequence in different block sizes. Compare frame counts, channel order, loop boundaries and final positions.

## 3.2. Own the playback thread

- The application enters [`Threads.Run`](../../../pascal/std/execution/threads.md) once.
  Reserve one child for output and one per active decoder. Keep capacity for other work.
  Start the output worker before accepting play requests. Bound startup and unwind rejected or pending starts.
- Acquire and release the device on that worker. The session owns stop and wake signals and joins the workers.
  A worker borrows only a notification token valid through its join.
  Do not call FPAS on a driver-created thread. Respect the [callback restriction](../../../pascal/std/interop-c.md#callbacks-and-context).
- Use bounded [mailboxes](../../../pascal/std/execution/mailboxes.md) for value commands and reports.
  Use `Offer` for admission and zero-time receives while rendering. Bound command processing per block.
  Never time playback from mailbox timeouts.
- Preallocate mix and conversion storage. Decode files away from the output thread.
  The output path must not wait for disk, UI, decoder capacity or an application callback.
  Measure allocation and [heap pauses](../../../pascal/program-structure/native-heap.md) under load before claiming a latency bound.
- When all voices finish or pause and the last queued sample drains, stop device activity and wait for a command or shutdown.
  Keep the output clock running during temporary starvation of a playing source.
  Signal shutdown independently of a full command queue. Wake native waits before cancellation.
  Close queues, stop producers, join workers and release their remaining storage in ownership order.

## 3.3. Write to a device

Return distinct errors for absence, permission denial, busy device, unsupported format and device loss.
On loss, stop the affected voices with a reason. Let the host reopen explicitly or continue silently.
Keep playback failures independent of the window and simulation.

### Windows

1. Initialize COM on the output thread. Activate the selected endpoint and query its shared mix format.
2. Initialize an event-driven [WASAPI render stream](https://learn.microsoft.com/en-us/windows/win32/coreaudio/rendering-a-stream).
   Register a [buffer event](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-seteventhandle) and fill the initial buffer before starting.
3. Wait on audio and control events. Compute available frames from capacity and padding.
   Pair each successful nonempty buffer acquisition with one release. Convert only complete frames.
4. On stop or device invalidation, settle outstanding buffers and release interfaces on the output thread.
   Balance successful COM initialization on every exit.

### Linux

1. Use the [ALSA kernel PCM ABI](https://github.com/torvalds/linux/blob/master/include/uapi/sound/asound.h) through glibc.
   Verify ioctl sizes and field offsets for the supported x86-64 ABI before the first transfer.
2. Open an accessible playback node in nonblocking mode. Refine and apply hardware parameters, including interleaved access.
   Set the wake threshold and start policy. Prepare the endpoint before writing.
3. Poll for writable frames and a control wake. Retain the unwritten suffix on partial writes.
   Retry interruption, wait on would-block and prepare again after an underrun. Bound recovery attempts.
4. Drain on normal completion. Drop queued data on cancellation. Close the device and wake descriptors once.

This path bypasses [desktop routing](https://docs.pipewire.org/page_overview.html). It cannot promise shared mixing with other programs or the desktop default output.
Do not start a helper, install a plugin, take over a busy device or load an extra audio library.
[WSLg](https://github.com/microsoft/wslg#pulse-audio-plugin) can expose server audio without a kernel PCM endpoint.
Report `NoOutput` in that case. Record real Linux device evidence separately.

## 3.4. Verify playback

- Use the same offline mixer for reference output and device writes.
  Force short writes, starvation, device removal, queue exhaustion and simultaneous stop and close.
- Measure 32 overlapping effects with two streamed tracks. Record median, 99th percentile and maximum block times.
  Report missed deadlines, underruns, CPU time and memory separately.
  A 256-frame block at 48 kHz spans about 5.33 ms. It does not measure end-to-end latency.
- Run a steady ten-minute load after warmup. Require no unexpected underruns on the recorded reference device.
  Report a device's negotiated period separately from the mixer block size.
- Check command-to-output delay and drift with a known pulse train and a separate loopback measurement where available.
  Mark missing loopback evidence explicitly. Keep audible tests opt-in.
- Repeat open and close during playback. Verify zero retained workers and handles, no stale playback after reopen and no periodic mixing during silence.

Capture, network transport and codec negotiation remain in the [real-time media plan](../../api-clients/README.md).
Follow the [shared verification checklist](../../api-clients/verification.md) for resource and interoperability evidence.
