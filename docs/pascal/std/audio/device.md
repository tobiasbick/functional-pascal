# Play sound on a device

Use [`Std.Audio`](../audio.md) for native playback on x86-64 Windows and Linux.
The [session](session.md) owns a mixer and a playback endpoint on its output thread.
It needs no window, graphics library or application callback.
Run the [silent probe](examples.md#play-on-a-device) first to check the selected endpoint.

## Select an output

1. Call `A.Session.Outputs()` to list the playback endpoints in the current process.
2. Show each `A.Endpoint.Name` in the application. Use `Default` to mark the first candidate.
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
| `SampleRate` | Frames per second in the Windows shared mix or the Linux hardware stream |
| `Channels` | Channel count of that mix or stream |
| `BufferFrames` | Capacity of the client buffer in 48000 Hz stereo frames |
| `PeriodFrames` | Default Windows engine period or negotiated Linux period in 48000 Hz frames |

The mixer always produces stereo at `A.MixRate`. The device buffer can hold several mixer blocks.
`Options.BlockFrames` limits each mixer request. The buffer capacity alone cannot tell you the delay to the speakers.

Use [`Measure()`](session.md#measure-a-session) to count underruns during playback.
On Windows the worker counts an empty client queue when it refills a running stream.
On Linux it counts recoveries after the device runs out of samples.
The normal drain at the end of playback does not count. A zero count cannot rule out a fault beyond the client buffer.

## Play and finish

Call `Play` for a clip or `PlayStream` for a [WAV file](session.md#stream-a-wav-file).
The output thread fills the buffer before it starts playback.
It waits for space, a command, a decoder reply or a startup deadline.
When all voices finish or pause, it drains the last packet and stops the device clock.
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

The session uses the [ALSA kernel PCM interface](https://github.com/torvalds/linux/blob/master/include/uapi/sound/asound.h) through glibc.
It lists playback nodes such as `/dev/snd/pcmC0D0p` in name order.
Automatic selection tries each node until one accepts interleaved signed 16-bit little-endian stereo at 48000 Hz.
`Default` marks the first candidate. The selected endpoint can differ from the desktop default.
A desktop audio server can already own the device. A system with only a server connection can return `NoOutput`.

The mixer limits each sample to the range from −1 to 1.
For the [16-bit conversion](../../../../src/fpas/std/audio/pcm.fpas), the driver scales by 32768 and rounds halfway values away from zero.
It maps the positive limit to 32767 and the negative limit to −32768.

The output thread waits on the PCM descriptor and a control descriptor.
It retains unwritten frames after a short write and prepares the device again after an underrun.
The session uses no extra audio library or server process.
It leaves the hardware mixer controls unchanged. If playback completes in silence, check the selected output and its mute switch.

## Source

- [Control and device notifications](../../../../src/fpas/std/audio/device/signals.fpas)
- [COM references and error codes](../../../../src/fpas/std/audio/device/windows/com.fpas)
- [Windows playback endpoints](../../../../src/fpas/std/audio/device/windows/endpoints.fpas)
- [WASAPI render client](../../../../src/fpas/std/audio/device/windows/wasapi.fpas)
- [Linux playback nodes](../../../../src/fpas/std/audio/device/linux/endpoints.fpas)
- [Linux PCM layout and negotiation](../../../../src/fpas/std/audio/device/linux/parameters.fpas)
- [Linux PCM playback](../../../../src/fpas/std/audio/device/linux/pcm.fpas)
- [Device checks](testing.md#check-native-output)
