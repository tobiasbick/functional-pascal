# MP3 verification

This record covers [format step 2](formats.md#mp3) in the working tree based on `5e67766f6`.
The [decoder profile](../../../pascal/std/audio/mp3.md) applies to both clips and file streams.
The checks below measure decoding accuracy and playback. They do not establish ISO conformance.

## Reproduce the project checks

Run the [audio tests](../../../pascal/std/audio/testing.md) on Windows x86-64 and Linux x86-64 under WSL.
Use `bin/fpas.exe` on Windows. Set `FPAS_TEST_AUDIO=yes` to include native playback.
Set `FPAS_TEST_AUDIO_CLIENT=pulse` for the WSLg PulseAudio endpoint.

```sh
bin/fpas test --jobs 1 tests/fpas/std/audio-tests.fpasproj
bin/fpas test --jobs 1 --release tests/fpas/std/audio-tests.fpasproj
bin/fpas test --jobs 1 --release --filter Tests.Native.Audio tests/native/native-tests.fpasproj
```

Both platforms checked 56 projects and passed seven CTests.
The full runs passed 3063 workspace tests on Windows with `verify.cmd full` and 3110 in WSL with `sh ./verify full`.
The full runs included nine MP3 tests on Windows and ten in WSL.
The separate audio runs included all 11 MP3 tests and passed in both development and release modes.
Windows passed 66 audio tests per mode and WSL passed 67. Both passed eight native audio tests.

The [portable tests](../../../pascal/std/audio/mp3.md#tests) include two generated signals.
FFmpeg 8.0.1 encoded both with libmp3lame without a Xing header or ID3v2 tag.
The mono input was a 45 ms, 997 Hz sine at 48000 Hz and 64 kbit/s.
The stereo input used 440 and 880 Hz at amplitude 0.1 for 20 ms at 24000 Hz and 48 kbit/s.
Each file contains three compressed frames. Compare selected sample values with FFmpeg float output to within 0.00001.
The tests need no external decoder or downloads.

The seek test repeats the mono signal 116 times and compares eight out-of-order reads with sequential decoding.
It crosses 32-frame index boundaries and the 65536-byte read window.
The loop test compares the output with the source at the start and end of a 91-frame loop.
It seeks while reads are pending and closes the active session.
A separate invalid reservoir test checks that another voice continues.

## Independent sample comparisons

For the additional release checks, use FFmpeg 8.0.1 with libmp3lame quality 3.
Generate a 410 ms signal at each of the six supported rates, with one and two channels.
The left input combines 440 Hz with a 3400 Hz burst for 12 ms every 70 ms.
The right input combines 443 Hz and 2750 Hz.
Keep the encoder metadata. Decode each MP3 separately to interleaved little-endian float samples with FFmpeg.
Compare all values with `Clip.Decode`, including both ends after trimming.

| Check | Limit | Windows and WSL result |
| --- | --- | --- |
| Frame count | Exact | All 12 files matched |
| Maximum absolute error | 0.00001 | Below 0.00000137 |
| Mean squared error per file | 0.00000000001 | Below 8.80 × 10⁻¹⁴ |

The two portable signals and the 3-second stream below also matched the independent sample counts.
Their peak errors stayed below 0.00000028.

For 12 additional stereo files, use the lowest and highest indexed bit rates at each supported sample rate.
Encode 1.81 seconds without Xing or ID3v2 metadata. Use a 440 Hz burst on the left and a 4100 Hz tone on the right.
All sample counts matched and maximum errors stayed below 0.00000121.

On each system, 896 positional reads across the 24 bit rate tests, both portable signals and both longer streams
matched the independent float references within 0.00000137.
Each file contributed 32 requests of 1139 frames, including a request at the final frame and one at the start.
The other positions used successive values of `seed = (seed * 16807) mod 2147483647` modulo the source length.
The initial seed was 4101. The first two iterations used the fixed positions.

For a separate check, read the [Layer III vectors](https://github.com/lieff/minimp3/tree/master/vectors) as bitstreams and signed little-endian 16-bit references.
Divide reference values by 32768 and limit the FPAS samples to the signed 16-bit range before comparison.
Use 0.00005 as the maximum absolute difference. The largest observed difference was 1/32768.
The largest mean squared error over the compared samples was below 8.67 × 10⁻¹¹ on both systems.

| Vector names | Result |
| --- | --- |
| `l3-test45`, `l3-test46`, `M2L3_bitrate_16_all`, `M2L3_bitrate_22_all`, `M2L3_bitrate_24_all`, `M2L3_compl24`, `M2L3_noise` | All samples matched within tolerance. The counts agreed. |
| `l3-he_32khz`, `l3-he_44khz`, `l3-he_48khz`, `l3-si`, `l3-si_block`, `l3-si_huff` | The common prefix matched. Each reference lacked the last 1152 sample values returned by FPAS. These tails remain unverified. |
| `l3-compl` | `Truncated` at an incomplete frame |
| `l3-he_mode` | `Unsupported` on a channel layout change |
| `l3-hecommon` | `InvalidData` for a reserved emphasis value |
| `l3-sin1k0db` | `UnknownFormat` for leading bytes before synchronization |

The SDK excludes the external corpus and tools.
The [Huffman trees](../../../../src/fpas/std/audio/mp3/books.fpas) encode the numeric prefix codes recovered from the public-domain [minimp3 tables](https://github.com/lieff/minimp3/blob/master/minimp3.h).
The [synthesis window](../../../../src/fpas/std/audio/mp3/synthesis.fpas) uses the coefficients of ISO/IEC 11172-3 table B.3.
See the [integer coefficient table](https://github.com/FFmpeg/FFmpeg/blob/master/libavcodec/mpegaudiodsp_data.c).

## Intermediate values

Separate Windows and WSL release probes used the internal decoder units with hand-calculated inputs.
Codebook 1 with bits `00001` and global gain 210 gave the pair 1 and −1.
Adding a right-channel pair of 1 and 0 in mid/side mode produced √2 and 0 for the first line
and −1/√2 on both channels for the second line.
Intensity position 3 split a unit value into 0.5 per channel.
A mixed MPEG-1 block kept eight long bands. Subblock gains 1, 2 and 3 changed a unit multiplier to 1/4, 1/16 and 1/64.

## Native playback

Use the [playback example](../../../pascal/std/audio/examples.md#play-on-a-device) with a release build.
A measurement run used gain 0.02 and read `Audio.Measure()` after `WaitIdle`.
Both Windows WASAPI and WSLg PulseAudio accepted stereo at 48000 Hz.
Both reported zero missing frames and zero underruns on every run below.

| Stereo input | Expected and observed source frames |
| --- | --- |
| 48000 Hz with trim data | 19680 |
| 48000 Hz at 64 kbit/s without trim data | 145152 |
| 24000 Hz with trim data | 9840 |

## Stream memory

Build [music.fpas](../../../../examples/std/audio/music.fpas) with `--release`.
Run it once per file with a stereo 997 Hz signal at 48000 Hz and 64 kbit/s.
Disable Xing and ID3v2 output. The lengths include encoder delay and padding.
Keep the 8192-frame queue, 1024-frame requests, 65536-byte lookahead and 511-byte reservoir limit.
Each index entry holds two 64-bit offsets. These files retain no tag payloads.

| Input duration | Decoded frames | Index entries | Windows peak working set | WSL peak resident set |
| --- | --- | --- | --- | --- |
| 3 s | 145152 | 4 | 16328 KiB | 11424 KiB |
| 60 s | 2881152 | 79 | 17416 KiB | 11632 KiB |

Windows sampled the process peak working set. Linux used `/usr/bin/time` with `%M`.
Both measurements include the running program, mixer, effects, decoder, index and buffers.
All three voices finished in each run. The simulation requested data faster than the decoder could supply it.
Use the separate device checks above for real-time playback.
