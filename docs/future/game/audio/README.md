# Milestone 3. Audio output and mixing

[`Std.Audio`](../../../pascal/std/audio.md) mixes PCM, tones and [WAV and MP3 sources](formats.md) without a window or a device.
[Harbor Chimes](../../../pascal/std/audio/examples.md) creates a stereo WAV.
The [music example](../../../pascal/std/audio/examples.md#stream-music-with-effects) streams it alongside two effects.
Both programs use FPAS. See the [offline measurements](#offline-measurements).

Step 3.2 provides simulated output, queued controls and file streaming.
[Step 3.3](#33-write-to-a-device) provides [native playback](../../../pascal/std/audio/device.md) with the same commands and events.
[Step 3.4](#34-verify-playback) measures playback independently of the [game host](../engine.md).
Steps 3.5 through 3.7 provide Linux playback through the desktop audio server.
See the [load and loopback results](playback.md).
The [audio format plan](formats.md) adds compressed music in the [shared image and audio format order](../README.md#image-and-audio-formats).

## Audio operations

The [offline operations](../../../pascal/std/audio/mixer.md) act synchronously on a writable mixer.
The [session](../../../pascal/std/audio/session.md) mixes clips and streamed WAV and MP3 files on the output thread.
Use [`Session.Open`](../../../pascal/std/audio/device.md#select-an-output) for a device and `Session.OpenSimulated` to advance the mixer manually.

| Operation | Input | Result and lifetime |
| --- | --- | --- |
| `Session.Outputs` | Current host | Snapshot of playback endpoint IDs, names and default flags |
| `Session.Open` | An existing thread scope, output preference and limits | A scoped session after the output worker confirms the actual format and buffer size |
| `OutputInfo` | Borrowed session | Selected endpoint, rate, channel count, period and buffer capacity, or `None` for simulated output |
| `Measure` | Borrowed session | [Timing and counters](../../../pascal/std/audio/session.md#measure-a-session) since the previous call. The first call starts measurement. |
| `WaitIdle` | Timeout in milliseconds | A native drain result. A timeout lets the caller retry. |
| `Clip.Load` | File path and decoded size limit | Immutable PCM clip. Decode once before the game needs it. |
| `Play` | Immutable clip and playback settings | A new voice ID with an independent cursor |
| `PlayStream` | File path and playback settings | A reserved voice ID. Collect `Started` after prefill or `Failed` on error. |
| `Feed.Push` and `Feed.Finish` | An offline PCM feed voice and complete frames, or end of input | Accepted, full or closed. A full queue consumes no frames. |
| `Control` | Voice ID and a change to play state, position, gain, pan, rate, loop or fade | Command admission or a stale ID, unavailable operation or queue error |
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
The [WAV](../../../pascal/std/audio/wav.md) and [MP3](../../../pascal/std/audio/mp3.md) decoders return complete clips and support bounded reads at source frame offsets.
An offline caller supplies PCM outside the render call. A session delegates file reads to [decoder workers](#323-add-decoder-workers).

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

The [stream example](../../../pascal/std/audio/examples.md#inspect-an-audio-file) read 16-bit stereo silence at 48000 Hz.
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

### 3.2.1. Open a session and own the output thread

Run [`Threads.Run`](../../../pascal/std/execution/threads.md) once in the application.
[`Session.OpenSimulated`](../../../pascal/std/audio/session.md#start-a-session) reserves one child for output.
The worker creates the mixer before it confirms startup. A failed or pending start releases its resources.
The simulated device requests exact frame counts through `Advance`. Each request returns a stereo block.
Only these requests advance the output clock. The worker waits for commands or closure between requests.

`Close` stops admission, wakes the worker and joins it. The worker settles accepted work before it exits.
Closing an active session ends paused voices and unfinished fades at the current output boundary.
The [lifetime tests](../../../pascal/std/audio/testing.md#check-the-output-thread) check startup, failure, automatic release and reopening.

### 3.2.2. Queue commands and events

The caller uses `Play`, `PlayStream`, `Control` and `SetBusGain`. It collects `Started`, `Ended`, `Failed` and `Rejected` with `Poll`.
Bounded [mailboxes](../../../pascal/std/execution/mailboxes.md) keep commands in order.
Each admitted voice has an ID and space for its terminal report.
[Queue limits](../../../pascal/std/audio/session.md#handle-full-queues) keep a device request and shutdown available under pressure.
The worker uses the same mixer as `Render`. The [sample checks](../../../pascal/std/audio/testing.md) include a complete stereo WAV replay.

### 3.2.3. Add decoder workers

[`PlayStream`](../../../pascal/std/audio/session.md#stream-an-audio-file) reserves one child per active file.
The decoder opens the WAV or MP3 file and supplies blocks of up to 1024 frames.
The mixer holds at most 8192 source frames per stream. It starts after 3072 frames or at the end of a shorter file.
On starvation it advances the output clock and preserves the missing source position.

A seek or loop change invalidates pending reads. The decoder prepares loop wraps inside each block.
The session closes the files and joins the workers on shutdown.
The [stream tests](../../../pascal/std/audio/testing.md#check-file-streams) check the [buffering rules](formats.md#input-and-buffering),
parallel effects, cancellation with a full buffer and recovery after errors.

## 3.3. Write to a device

The [output thread](../../../pascal/std/audio/session.md) opens and releases the device.
It waits for buffer space or a control signal and follows the [callback restriction](../../../pascal/std/interop-c.md#callbacks-and-context).
It stops device activity after the last packet drains and all voices finish or pause.
Closing wakes the native wait. The session keeps the signals alive until all workers exit.

The [device API](../../../pascal/std/audio/device.md#handle-device-errors) distinguishes absence, permission denial, a busy device, unsupported format and device loss.
A terminal device failure produces `OutputFailed` and a `Failed` event for each affected voice.
The host can reopen the output or continue silently. The window and simulation remain independent.

Use the [playback example](../../../pascal/std/audio/examples.md#play-on-a-device) to select a device or play a WAV or MP3 file.
The [device checks](../../../pascal/std/audio/testing.md#device-results) cover Windows endpoints, WSLg and two isolated Linux audio servers.

### Windows

1. Initialize COM on the output thread. Activate the selected endpoint and query its shared mix format.
2. Initialize an event-driven [WASAPI render stream](https://learn.microsoft.com/en-us/windows/win32/coreaudio/rendering-a-stream).
   Use 48000 Hz stereo float samples and let Windows convert to the endpoint mix.
   Register a [buffer event](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-seteventhandle) and fill the initial buffer before starting.
3. Wait on audio and control events. Compute available frames from capacity and padding.
   Pair each successful nonempty buffer acquisition with one release. Convert only complete frames.
4. On stop or device invalidation, settle outstanding buffers and release interfaces on the output thread.
   Balance successful COM initialization on every exit.

### Linux

The [Linux clients](../../../pascal/std/audio/device.md#linux) send 48000 Hz stereo `float32` samples.
The server can convert the stream to the sink format. The [WSLg sink](playback.md#linux-server-playback) ran at 44100 Hz.

## 3.4. Verify playback

The [playback benchmark](../../../pascal/std/audio/benchmark.md#measure-playback) exercises the real session worker in both modes.
The ten-minute Windows and [Linux runs](playback.md#linux-server-playback) met the underrun requirement.
See the [verification record](playback.md) for the test conditions and results.
Use these criteria when you repeat the run.

- Use the same offline mixer for reference output and device writes.
  Force short writes, starvation, device removal, queue exhaustion and simultaneous stop and close.
- Measure command processing, allocation and [heap pauses](../../../pascal/program-structure/native-heap.md) under load.
  Separate simulated request time from mixing time. Reuse mix and conversion storage where measurements justify it.
  Bound command processing per device block. Keep disk, UI, decoder and application callback waits off the output thread.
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

## 3.5. Add PulseAudio

The installed `libpulse.so.0` connects to [WSLg](https://github.com/microsoft/wslg#pulse-audio-plugin), PulseAudio or [pipewire-pulse](https://docs.pipewire.org/page_module_protocol_pulse.html).
The [PulseAudio main loop](https://www.freedesktop.org/software/pulseaudio/doxygen/mainloop.html) dispatches control requests, stream events and underflow notices on the output thread.
The client selects the server default or a specific `pulse:` sink. A one-frame clip can start and drain.

## 3.6. Add native PipeWire

The installed `libpipewire-0.3.so.0` opens a [native PipeWire stream](https://docs.pipewire.org/page_streams.html).
The registry provides the `pipewire:` sinks. The session manager identifies the default sink.
The output thread fills mapped buffers on the main loop. It leaves [`PW_STREAM_FLAG_RT_PROCESS`](https://docs.pipewire.org/group__pw__stream.html) unset.
Both clients follow the [callback rules](../../../pascal/std/interop-c.md#callbacks-and-context).

Automatic selection tries PipeWire first. It tries PulseAudio if the native client, service or default sink is unavailable.
An explicit ID stays on its service. An access error reaches the caller. Device loss ends playback until the application reopens the session.
The [Linux checks](playback.md#linux-server-playback) cover both clients and automatic fallback.

## 3.7. Remove direct ALSA access

The SDK uses only the two server clients for Linux device playback. The desktop server can still use ALSA to drive the hardware.
The SDK ships neither client library and starts no server. When neither service offers a playback endpoint, opening returns `NoOutput`.
The [device tests](../../../pascal/std/audio/testing.md#check-native-output) verify simulated playback without either service.
The [fault tests](../../../pascal/std/audio/testing.md#force-output-faults) exercise the shared output worker independently of the server.
