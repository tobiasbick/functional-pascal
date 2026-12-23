# Play sound on a device

Use [`Std.Audio`](../audio.md) for native playback on x86-64 Windows and Linux.
The [session](session.md) owns a mixer and a playback endpoint on its output thread.
It needs no window, graphics library or application callback.
Run the [silent probe](examples.md#play-on-a-device) first to check the selected endpoint.

## Select an output

1. Call `A.Session.Outputs()` to list the playback endpoints in the current process.
2. Show each `A.Endpoint.Name` in the application. Use `Default` to mark the system default.
3. Pass the selected `Id` in `A.Options(OutputId := Id)`. Leave `OutputId` empty for automatic selection.
4. In a [thread scope](../execution/threads.md), bind `using const Audio: A.Session := try A.Session.Open(Within, Settings)`.
5. Read `Audio.OutputInfo()` to check which endpoint opened.

An empty list means the system exposed no playback endpoints.
An ID is local to the host. A device can disappear between enumeration and opening.
The session checks an explicit ID again and opens only that endpoint.
An embedded zero character in an ID gives `InvalidOptions`.

`OutputInfo()` returns `Some(Info)` for native output and `None` for simulated output.
The values describe the device at startup.

| `A.OutputInfo` field | Meaning |
| --- | --- |
| `Endpoint` | The selected ID, name and default flag |
| `SampleRate` | Frames per second in the Windows shared mix or the Linux client stream |
| `Channels` | Channel count of that mix or stream |
| `BufferFrames` | Capacity of the client buffer in 48000 Hz stereo frames |
| `PeriodFrames` | Windows engine period, PulseAudio minimum request or initial PipeWire request in 48000 Hz frames |

The mixer always produces stereo at `A.MixRate`. The device buffer can hold several mixer blocks.
`Options.BlockFrames` limits each mixer request. The buffer capacity alone cannot tell you the delay to the speakers.

Use [`Measure()`](session.md#measure-a-session) to count underruns during playback.
On Windows the worker counts an empty client queue when it refills a running stream.
PulseAudio reports stream underflows. PipeWire estimates missed refills from its graph clock and queued frames.
The normal drain at the end of playback does not count. A zero count cannot rule out a fault beyond the client buffer.

## Play and finish

Call `Play` for a clip or `PlayStream` for a [WAV, MP3 or FLAC file](session.md#stream-an-audio-file).
The output thread fills each buffer that the client requests.
It waits for space, a command, a decoder reply or a startup deadline.
When all voices finish or pause, it drains the last packet and waits for commands.
A later play or resume command starts it again.

In a game, call [`Poll()`](session.md#collect-events) until it returns `None`. Keep processing window events during playback.
`Ended` reports the mixer position. The device can still hold samples for that voice.

In a console program, call `Audio.WaitIdle(TimeoutMs)` before leaving the scope.

- `Ok(true)` means all unpaused voices have finished and the device buffer has drained. Paused voices can remain.
- `Ok(false)` means the wait expired. Playback continues. You can wait again.
- `Error(Problem)` reports a command or device error. Check `Poll()` for the cause of an output failure.

A pending file start also keeps the wait active. A failed voice can leave the device idle.
Check the terminal events even after `Ok(true)`.
`Close()` cancels queued playback and joins the workers. Use `WaitIdle` first to hear the final samples.
`Advance` is available only on [simulated output](session.md#send-commands).

## Handle device errors

| `AudioError` | Action |
| --- | --- |
| `NoOutput` | List the endpoints again or let the application continue without sound. |
| `AccessDenied` | Check access to the selected endpoint. |
| `DeviceBusy` | Choose another endpoint or retry after the current client releases it. |
| `UnsupportedFormat` | Choose an endpoint that accepts the playback format. |
| `DeviceLost` | Close the session. Open a new one when a device is available. |
| `OutputTimeout` | Check the device or audio service. The active output thread waited two seconds without a wakeup. |
| `DeviceError(Code)` | Record the native error code with the operation and OS. |

After a terminal device failure, `Poll` reports `OutputFailed(Reason, OutputFrame)` once.
Each affected voice gets `Failed`. Collect the remaining events even if the device has stopped.
The application decides whether to open another session.

## Windows

Automatic selection uses the Windows multimedia playback endpoint.
The output thread opens a [shared WASAPI stream](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-initialize) for 32-bit floating-point stereo samples.
Windows converts the rate and channel layout for the endpoint mix.
The thread waits on a [buffer event](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-seteventhandle) and a control event.
It converts the [default engine period](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getdeviceperiod) to the nearest client frame.
It reads the [current padding](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getcurrentpadding) to determine how many frames fit.

## Linux

Device playback needs a running audio server and its installed client library.
The SDK does not bundle these libraries or start a server.
Without an available endpoint, `Outputs()` returns an empty list and `Open` returns `NoOutput`.
The [offline mixer](mixer.md) and [simulated sessions](session.md) need neither service.

Automatic selection prefers native PipeWire. It tries PulseAudio if the native client, service or default sink is unavailable.
The list shows PipeWire sinks when available. Otherwise it shows PulseAudio sinks.
An explicit ID selects only its own service. Access errors and device loss never cause a switch to another endpoint.
Both clients process audio and control events on the output thread.

### Native PipeWire

The native client uses `libpipewire-0.3.so.0`.
The registry supplies playback nodes and the session manager identifies the default sink.
The ID starts with `pipewire:`.

The [native stream](https://docs.pipewire.org/page_streams.html) requests 48000 Hz interleaved stereo `float32` samples.
The worker fills a mapped buffer in mixer blocks and submits only the frames it wrote.
`BufferFrames` reports the capacity of one mapping. The graph can request a smaller number of frames per cycle.
If the graph gives no frame count, the worker uses up to 1024 frames.
The worker deactivates the stream after a drain. The next play request activates it again.

### PulseAudio

The output thread uses the installed `libpulse.so.0` and the configured PulseAudio server.
This includes [WSLg](https://github.com/microsoft/wslg#pulse-audio-plugin) and [pipewire-pulse](https://docs.pipewire.org/page_module_protocol_pulse.html).
The client uses the desktop default unless you select a `pulse:` ID.

The client sends interleaved stereo `float32` samples at 48000 Hz.
The server can convert this rate for the selected sink.
For example, the [WSLg check](testing.md#device-results) used a 48000 Hz stream and a 44100 Hz sink.
The reported buffer size and minimum request size come from the server in units of stereo frames.

## Source

- [Control and device notifications](../../../../src/fpas/std/audio/device/signals.fpas)
- [COM references and error codes](../../../../src/fpas/std/audio/device/windows/com.fpas)
- [Windows playback endpoints](../../../../src/fpas/std/audio/device/windows/endpoints.fpas)
- [WASAPI render client](../../../../src/fpas/std/audio/device/windows/wasapi.fpas)
- [Linux endpoint selection](../../../../src/fpas/std/audio/device/linux/discovery.fpas)
- [Linux endpoint snapshots](../../../../src/fpas/std/audio/device/linux/catalog.fpas)
- [Linux playback selection](../../../../src/fpas/std/audio/device/linux/playback.fpas)
- [PipeWire context and loop](../../../../src/fpas/std/audio/device/linux/pipewire/connection.fpas)
- [PipeWire registry and default sink](../../../../src/fpas/std/audio/device/linux/pipewire/endpoints.fpas)
- [PipeWire format negotiation](../../../../src/fpas/std/audio/device/linux/pipewire/format.fpas)
- [PipeWire stream events](../../../../src/fpas/std/audio/device/linux/pipewire/stream.fpas)
- [PipeWire buffers and clock](../../../../src/fpas/std/audio/device/linux/pipewire/buffers.fpas)
- [PipeWire playback](../../../../src/fpas/std/audio/device/linux/pipewire/playback.fpas)
- [PulseAudio connection and event loop](../../../../src/fpas/std/audio/device/linux/pulse/connection.fpas)
- [PulseAudio sinks](../../../../src/fpas/std/audio/device/linux/pulse/endpoints.fpas)
- [PulseAudio stream](../../../../src/fpas/std/audio/device/linux/pulse/playback.fpas)
- [Device checks](testing.md#check-native-output)
