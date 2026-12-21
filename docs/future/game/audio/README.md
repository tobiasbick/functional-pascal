# Milestone 3. Audio output and mixing

[`Std.Audio`](../../../pascal/std/audio.md) mixes PCM, tones and [WAV sources](formats.md) without a window or a device.
[Harbor Chimes](../../../pascal/std/audio/examples.md) creates a stereo WAV and the second example streams it in blocks.
Both programs use FPAS. See the [offline measurements](#offline-measurements).

Step 3.2 will put the mixer behind a playback thread.
Step 3.3 will add the OS adapters. Step 3.4 will verify playback independently of the [game host](../engine.md).

## Proposed contract

The [offline operations](../../../pascal/std/audio/mixer.md) act synchronously on a writable mixer.
The following contract describes the future session and device layer.

| Operation | Input | Result and lifetime |
| --- | --- | --- |
| `Outputs` | Current host | Snapshot of available endpoints and known capabilities. Revalidate an ID when opening. |
| `Open` | An existing thread scope, output preference and limits | A scoped session after the output worker confirms the actual format and buffer size |
| `Clip.Load` | File path and decoded size limit | Immutable PCM clip. Decode once before the game needs it. |
| `Play` | Borrowed session, source and playback settings | A new voice ID on admission. Replaying a clip starts an independent cursor. |
| `Feed.Push` and `Feed.Finish` | A live PCM feed voice and complete frames, or end of input | Accepted, full or closed. A full queue consumes no frames. |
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

The [offline mixer](../../../pascal/std/audio/mixer.md) uses 48000 stereo frames per second and interleaved `float32` output.
The default block holds 256 frames. The mixer allows 64 voices, including two PCM feeds, and 256 commands per update.
Each voice has a source cursor, linear gain ramp, playback rate, pan and optional clip loop.
The [WAV decoder](../../../pascal/std/audio/wav.md) returns complete clips and supports bounded reads at source frame offsets.
A feeder supplies PCM outside the render call. Move file reads to decoder workers in step 3.2.

Use the [sample and lifetime checks](../../../pascal/std/audio/testing.md) before changing resampling or device conversion.

## Offline measurements

The following runs used the working tree based on `dc30cf898`.
Windows x86-64 and Linux x86-64 in WSL used the same [release benchmark](../../../pascal/std/audio/benchmark.md).
No audio device participated. Each row covers 301 timed blocks after 16 warm-up blocks.
The block duration is 5.33 ms. The last column counts longer calls.

| Host | Effects | PCM feeds | Median ms | 99th percentile ms | Maximum ms | Over duration |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Windows | 1 | 0 | 0.102 | 0.188 | 0.534 | 0 |
| Windows | 32 | 2 | 1.618 | 2.303 | 2.385 | 0 |
| Windows | 64 | 0 | 3.018 | 3.846 | 4.085 | 0 |
| Linux | 1 | 0 | 0.111 | 0.257 | 0.656 | 0 |
| Linux | 32 | 2 | 1.730 | 2.624 | 2.874 | 0 |
| Linux | 64 | 0 | 3.169 | 3.966 | 6.473 | 1 |

All three workloads preserved the active voice counts and reported zero clipped samples and missing frames.
Both hosts gave the same sample checksums and measured amplitudes.
At 44100 Hz input, the 12000 Hz tone retained amplitude 0.779. An image at 15900 Hz reached 0.109.
At 96000 Hz input, the 30000 Hz tone folded to 18000 Hz at amplitude 1.000.
Linear interpolation provides no anti-alias filter for that case.
Use material prepared for 48000 Hz where possible. Compare a band-limited converter against these cases before changing the filter.

### Memory during streaming

The [stream example](../../../pascal/std/audio/examples.md#inspect-a-wav-file) read 16-bit stereo silence at 48000 Hz.
Both hosts used a fresh release process for each file.
Set `FPAS_NATIVE_ARC_LIMIT` to `8MiB` and `FPAS_NATIVE_ARC_STATS` to `1` on the executable.
The table shows [managed heap statistics](../../../pascal/program-structure/native-heap.md#heap-settings).
The counts were identical on both hosts.

| Duration | Output frames | Peak bytes | Live bytes at exit |
| --- | ---: | ---: | ---: |
| 8 seconds | 384000 | 4273161 | 0 |
| 120 seconds | 5760000 | 4273163 | 0 |

Both files used the same feed capacity and 1024-frame reads. The WAV decoder keeps the data offset and format.
It needs no seek index. The heap peak includes the mixer, temporary buffers and runtime values.
It excludes native allocations and unused allocator capacity. A different file name can affect the count.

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
