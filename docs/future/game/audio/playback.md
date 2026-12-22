# Playback measurements

Use the [release benchmark](../../../pascal/std/audio/benchmark.md#measure-playback) and the [device tests](../../../pascal/std/audio/testing.md#check-native-output) to repeat these checks.
The [phase 3.4 criteria](README.md#34-verify-playback) separate mixer work, command handling, device playback and loopback delay.

Both x86-64 builds used 32 looping effects and two independent streams of [Harbor Chimes](../../../pascal/std/audio/examples.md#create-a-stereo-file).
The effects use 44100 Hz source samples at 16 speeds. Each WAV contains 384000 stereo frames at 48000 Hz.
The mixer runs at 48000 Hz. The program mutes its master bus before it starts a voice.
The decoder threads, mixing, sample transfer and device waits still run.

## Windows playback

The reference endpoint used shared WASAPI with a 48000 Hz stereo mix.
The [default engine period](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getdeviceperiod) was 480 client frames.
The client buffer held 1056 frames. The mixer rendered at most 256 frames per call.
The worker filled the remaining space with shorter blocks.

After five seconds of warmup, the caller changed the effects gain ten times per second.
It read the [worker counters](../../../pascal/std/audio/session.md#measure-a-session) once a second.
Each full block spans 5.333 ms. The time distribution includes all full blocks.
The deadline check includes every block and uses its actual frame count.

| Run | Seconds | Frames | Calls | Full blocks | Median ms | p99 ms | Maximum ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 600.012 | 28799520 | 119998 | 60000 | 1.490 | 2.660 | 4.362 |
| 2 | 600.012 | 28800000 | 120000 | 60000 | 1.417 | 2.571 | 4.600 |

| Run | Late calls | Missing stream frames | Empty queues | Commands | Command time ms | CPU seconds | Peak resident bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 0 | 0 | 0 | 6000 | 246.328 | 240.875 | 21692416 |
| 2 | 0 | 0 | 0 | 6000 | 223.670 | 229.453 | 21540864 |

Both runs passed the ten-minute check. Run 2 overlapped SDK builds and workspace tests.
The runtime reported zero live managed bytes at exit in both runs.

The output clock counts rendered frames. A measurement can fall on either side of a device wake.
The worker checked [padding](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getcurrentpadding) when refilling the running stream.
It excluded the initial fill and normal drain. This check covers the application queue only.
CPU time sums user and kernel time across the process. Peak resident size includes startup.

## Simulated playback

The caller requested 16 warm-up blocks, then 301 blocks of 256 frames.
It submitted one gain change before each measured call to `Advance`.
Time on the output thread covers the mixer call. Time in `Advance` also includes scheduling and delivery of the reply.

| Host | Operation | Median ms | p99 ms | Maximum ms |
| --- | --- | ---: | ---: | ---: |
| Windows | Mix | 0.938 | 1.722 | 1.948 |
| Windows | Advance | 1.028 | 1.823 | 2.170 |
| Linux in WSL | Mix | 1.175 | 2.792 | 3.185 |
| Linux in WSL | Advance | 3.390 | 5.324 | 6.099 |

| Host | Late calls | Missing stream frames | Command time ms | Wall ms | CPU ms | Peak resident bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Windows | 0 | 0 | 5.499 | 327.672 | 484.375 | 15278080 |
| Linux in WSL | 0 | 0 | 109.777 | 1157.311 | 1657.515 | 10383360 |

Both runs rendered 77056 frames and processed 301 gain changes.
A slow simulated reply can exceed the block duration even when the mixer finishes on time.
A simulated device has no hardware queue to underrun.

## Allocation and heap pauses

Separate Windows profiles include startup and shutdown.
The device profiles use sampling and cover five seconds of warmup and ten seconds of playback.
The simulated profiles use routine instrumentation.
`allocatedBytes` counts all managed allocation requests. `peakHeapBytes` measures the maximum live heap.
`arcNs` sums the [heap transfer pauses](../../../pascal/program-structure/native-heap.md) over the run.
All four profiles reported zero local transfers. They do not give the longest individual pause.

| Output | Feed storage | Managed bytes | Native bytes | Peak heap bytes | Shared commits | Total pause ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Simulated | Copy unread samples on refill | 32301422 | 26692289 | 4503774 | 9 | 4.912 |
| Simulated | Eight pages per feed | 12720861 | 7097217 | 4419662 | 5 | 2.034 |
| WASAPI | Copy unread samples on refill | 277882700 | 217579971 | 4542021 | 67 | 60.832 |
| WASAPI | Eight pages per feed | 109362405 | 48593099 | 4440557 | 28 | 27.687 |

Copying the unread samples on each refill accounted for 19647112 managed bytes in the simulated profile.
The [feed](../../../pascal/std/audio/mixer.md#supply-a-feed) now accepts aligned decoder pages by reference.
A partial write preserves the rest of the page. Both workloads requested about 61% fewer managed bytes.
The peak heap changed much less. The mixer still returns an independent sample array for each output block.

## Linux server playback

The [steady benchmark](../../../pascal/std/audio/benchmark.md#run-on-the-default-device) ran on x86-64 Ubuntu 26.04 in WSL 2.
Each run used a five-second warmup, a ten-minute measurement and 6000 gain changes.
The mixer produced 48000 Hz stereo with a limit of 256 frames per block. The master gain stayed at zero.
Each run had to process at least 28512000 frames, or 99% of the expected count, with zero unexpected underruns.

| Client | Server | Endpoint | Period in frames | Buffer in frames | Sink rate in Hz |
| --- | --- | --- | ---: | ---: | ---: |
| [PulseAudio](README.md#35-add-pulseaudio) | WSLg PulseAudio 17 | `pulse:RDPSink` | 512 | 3072 | 44100 |
| PulseAudio | `pipewire-pulse` | `pulse:fpastest` | 512 | 3072 | 48000 |
| [Native PipeWire](README.md#36-add-native-pipewire) | PipeWire 1.6.2 | `pipewire:fpastest` | 1024 | 12288 | 48000 |

On WSLg, the native PipeWire service was unavailable. The session selected PulseAudio automatically.
`pactl` showed a 48000 Hz stereo `float32` input and a 44100 Hz signed 16-bit RDP sink. The server converted the rate.

Two isolated PipeWire instances used WirePlumber and a virtual stereo sink each.
One exposed the PulseAudio protocol with the native socket unavailable to the test client.
The other ran without `pipewire-pulse`. Both accepted 48000 Hz stereo `float32` streams.
`pw-top` showed a native graph period of 1024 frames. The native buffer size is the capacity of one mapping.
The PulseAudio values describe the minimum request and target buffer length.

Each client passed the first run before [step 3.7](README.md#37-remove-direct-alsa-access).
The second runs used the final SDK sources. All three ran in parallel with builds and other audio tests.
Use these results to check sustained playback. The background workload varied between runs.

| Server | Run | Frames | Late calls | Starved frames | Underruns | CPU seconds | Peak resident bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| WSLg | 1 | 28804096 | 11 | 0 | 0 | 348.052 | 16392192 |
| WSLg | 2 | 28802560 | 75 | 0 | 0 | 360.341 | 16666624 |
| `pipewire-pulse` | 1 | 28801024 | 1 | 0 | 0 | 343.735 | 16060416 |
| `pipewire-pulse` | 2 | 28798976 | 44 | 0 | 0 | 352.948 | 16883712 |
| Native PipeWire | 1 | 28800000 | 0 | 0 | 0 | 335.165 | 17051648 |
| Native PipeWire | 2 | 28800000 | 0 | 0 | 0 | 338.605 | 17461248 |

| Server | Run | Full blocks | Median ms | p99 ms | Maximum ms | Command time ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| WSLg | 1 | 112516 | 0.947 | 2.960 | 6.659 | 2551.098 |
| WSLg | 2 | 112510 | 0.967 | 3.896 | 7.202 | 2817.803 |
| `pipewire-pulse` | 1 | 112504 | 0.943 | 2.643 | 5.433 | 2564.849 |
| `pipewire-pulse` | 2 | 112496 | 0.964 | 3.730 | 7.521 | 2735.899 |
| Native PipeWire | 1 | 112500 | 0.962 | 2.123 | 5.088 | 2392.738 |
| Native PipeWire | 2 | 112500 | 0.953 | 2.094 | 4.885 | 2494.661 |

A late mixer call can finish while the server still has frames to play.
PulseAudio reports stream underflows. The PipeWire client estimates a gap when the queue is empty and the graph clock has advanced past the submitted frames.
In separate fault checks, suspending the playback process for 400 ms produced an underrun on each client.

The [virtual sink recordings](../../../pascal/std/audio/testing.md#compare-a-virtual-sink) matched all 28800 reference samples on each client.
Both recordings ended in silence. These tests establish the client rate and sample order.
The physical device rate, speaker latency and drift between independent clocks remain unmeasured.

## Linux guest loopback reference

These guest measurements used direct PCM output. They do not measure either server client.
A diskless Linux guest used the kernel [ALSA loopback driver](https://github.com/torvalds/linux/blob/master/sound/drivers/aloop.c).
The guest had no host audio input or output. The playback and capture endpoints each used signed 16-bit stereo at 48000 Hz.
Both reported a 128-frame period and a 1024-frame buffer.

1. Start capture on the paired endpoint. Save the time around the start request.
2. After at least 4800 captured frames, read the monotonic clock immediately before `Play`.
3. Play 16 single-frame pulses with left and right amplitudes of 0.5 and −0.5, 4800 frames apart.
4. Save the times and boundaries of the capture reads. Check the samples after recording two seconds.
5. Find the first pair of 16384 and −16384. Estimate its time from the capture start and its frame index.
   Compare each later index with the first index plus the expected spacing.

The repeatable test used one emulated CPU and an instruction clock with one virtual nanosecond per guest instruction.
All three runs found every pulse. The first pulse occurred at frame 5520 and the last at frame 77520.
The maximum deviation from the expected positions was zero frames.

| Run | Estimated time to first pulse ms | Time to first read with a pulse ms | Late mixer calls | ALSA underruns |
| --- | ---: | ---: | ---: | ---: |
| 1 | 15.658 | 15.996 | 1 | 0 |
| 2 | 15.450 | 15.996 | 1 | 0 |
| 3 | 15.739 | 15.996 | 1 | 0 |

These times use the guest clock. Both endpoints share that clock. This test cannot measure drift between independent physical clocks.
With the emulator following host time, one run recovered from nine underruns. The last pulse arrived 2608 frames late.
Two diagnostic runs with a 256-frame period and a 2048-frame buffer had no underruns.
They used a different conversion loop and the first pulse took 55 to 58 ms.
A separate HD Audio recording reproduced a 512-frame stereo pattern and all 4800 frames of a reference tone.

## Shutdown and failure

The [scripted endpoint](../../../pascal/std/audio/testing.md#force-output-faults) checks short and blocked writes, cancellation, timeout and device loss.
The [sample and queue tests](../../../pascal/std/audio/testing.md#compare-the-samples) cover starvation, queue exhaustion and exact mixer output.
The worker processes at most 64 messages before the next device check. Each file has a decoder thread.

A Windows process opened and closed the default endpoint five times to warm up.
It then repeated 100 cycles in the same thread scope. Each cycle used a muted looping clip and two WAV streams.
The caller requested a fade, closed twice and checked three starts and three terminal events.
Each new session had an empty event queue and mixed zero frames during the initial idle interval.

After warmup and after the last cycle, the process had 13 threads and 186 handles.
The same counts held after another 1.2 seconds. The runtime audit reported zero live managed bytes on exit.

On each [Linux service](#linux-server-playback), a separate process warmed up with five sessions and repeated 100 cycles.
Each cycle listed endpoints, opened the default, played a muted loop and closed the session twice.
Both snapshots of `/proc/self/fd` and `/proc/self/task` showed seven descriptors and four threads.
The runtime reported zero live managed bytes at exit on all three paths.

Another check kept one muted loop active while 25 sessions opened the same endpoint, drained a short clip and closed.
Each new session rejected the first session's voice ID. The first session kept playing with zero reported underruns.
Stopping an isolated server during playback gave `DeviceLost` on each client.
Removing the selected PipeWire sink also gave `DeviceLost`. A new session used the remaining sink.
An unresponsive PulseAudio server gave `StartupTimeout`. Opening succeeded after the server resumed.

## Linux guest load reference

The VirtualBox HD Audio device offered up to 44100 Hz on both playback nodes.
A direct PCM request for 48000 Hz returned `UnsupportedFormat` before warmup.

For a separate diagnostic run, a temporary SDK copy used 44100 Hz for the mixer and PCM output.
The benchmark used the same 99% frame threshold at that rate.
ALSA selected a 128-frame period and a 1024-frame buffer. The mixer rendered up to 256 frames per call.

| Seconds | Frames | Late calls | Starved frames | Underruns | Commands | CPU seconds | Peak resident bytes |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 600.012 | 25980738 | 6575 | 0 | 948 | 6000 | 609.900 | 14647296 |

Across 58011 full blocks, the median mix time was 1.241 ms, the 99th percentile was 7.019 ms and the maximum was 19.683 ms.
The run failed both the frame count and underrun checks.
