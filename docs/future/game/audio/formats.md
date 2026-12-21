# Audio sources and file formats

Deliver buffered and streamed PCM for [milestone 3](README.md) first.
Use the same FPAS decoder contract for sound effects and background music.
Keep each format in a private unit under `src/fpas/std/audio/`.
Never call a platform codec, external player or third-party decoder.

## Input and buffering

1. Probe a bounded prefix. Dispatch on the file signature and validated headers.
   Distinguish an unknown format, an unsupported feature, truncated data, invalid content, an exceeded limit and an I/O failure.
2. Open the source in the decoding worker for streamed files. Read bounded [file chunks](../../../pascal/std/io/fs/file.md).
   Track byte offsets and decoded frame positions separately. Check every size, product and offset before reading or allocating.
3. Return a format, an optional total frame count, a seek capability and decoded blocks.
   A decoder call must produce frames, consume input, request more input, finish or return an error.
   Preserve incomplete data across reads. End of file with a partial required unit is truncation.
4. For a clip, charge decoded bytes against a configured limit before appending. Start with 16 MiB per clip.
   On overflow, fail without publishing a partial clip. Let the caller select streaming explicitly.
5. For a stream, start with eight blocks of 1024 frames. Prefill three before playback.
   Stereo `float32` uses 65536 bytes for these eight blocks. Budget compressed input, decoder state and in-flight copies separately.
   A full queue stops the producer. On starvation, insert silence for that voice, count missing frames and keep its source position.
6. On seek, increment the stream generation. Drop stale results, restore decoder history and prefill before resuming.
   On a loop, prepare the next start before the end or report that gapless playback is unavailable.
   Finish only after the last valid frames drain. Cancellation releases the reader even when its queue is full.

## First decoder. WAV

- Parse [RIFF and WAVE](https://learn.microsoft.com/en-us/windows/win32/xaudio2/resource-interchange-file-format--riff-) with little-endian lengths.
  Bound each chunk to its containing region. Skip unknown chunks and account for the pad byte after odd lengths.
- Start with one format chunk and one data chunk. Validate channel count, sample rate, block alignment and byte rate.
  Reject inconsistent lengths and duplicate required chunks. Do not assume a 44-byte header.
- Deliver mono and stereo signed 16-bit PCM first. Then add unsigned 8-bit, signed 24-bit and 32-bit PCM and finite 32-bit IEEE samples.
  Check the raw bits with [float conversion](../../../pascal/std/interop-c.md#raw-floats). Reject NaN and infinity.
- Compute seek positions in whole frames. Test the first frame, final frame, exact end, past end and integer overflow.
- Compare a streamed clip with the buffered result for every input split in short fixtures.
  Include channel reversal, negative extrema, empty input, an unknown chunk and a missing pad byte.

## Next decoder. MP3

Complete this work independently of the first playable game.
Start with [MPEG-1 Layer III](https://www.iso.org/standard/22412.html), then cover the lower rates in [MPEG-2 Layer III](https://www.iso.org/standard/26797.html).
Track other layers, free-format streams and unofficial rate extensions as unsupported until each has tests.

| Step | FPAS work | Evidence |
| --- | --- | --- |
| 1. Framing | Bound and skip supported metadata. Validate version, layer, rate, bitrate, padding and frame length. Check the next boundary before accepting a sync candidate. | False sync in metadata, truncated headers, changing bitrates and malformed lengths |
| 2. Main data | Parse side information and the [bit reservoir](https://www.rfc-editor.org/rfc/rfc3119.html). Enforce granule and channel bit budgets. | Valid references to earlier frames, insufficient history, a split at every header byte |
| 3. Spectral values | Decode scale factors and Huffman values. Requantize, reorder short blocks and recover stereo. | Independent intermediate values for mono, stereo, joint stereo and mixed blocks |
| 4. Synthesis | Apply alias reduction where required, inverse transforms, window overlap, inversion and polyphase synthesis. | Reference PCM with measured peak and mean-square errors across frame boundaries |
| 5. Seeking and loops | Build a bounded sparse index. Decode from an earlier safe point to restore reservoir and filter history. Apply valid [delay and padding](https://wiki.hydrogenaudio.org/index.php?title=MP3) once. | Compare random seeks to sequential decoding. Verify both ends of a loop and files without trimming metadata. |

Use independent conformance data with recorded provenance and expected tolerances.
Apply the relevant [MPEG compliance criteria](https://www.iso.org/standard/22691.html) before claiming conformance.
Synthetic fixtures test the parser but cannot establish full decoding accuracy.
Do not promise a sample-exact loop when source trimming information is unavailable.

## Later formats

| Format | Separate delivery | Acceptance |
| --- | --- | --- |
| [FLAC](https://www.rfc-editor.org/rfc/rfc9639.html) | Metadata, frame verification, fixed and linear prediction, residuals and channel reconstruction | Bit-exact decoded integers before conversion, corrupt frames and seek equivalence |
| [Ogg](https://www.rfc-editor.org/rfc/rfc3533.html) | Page checksums, lacing, packet continuation, stream identity and positions | Split packets, missing pages and explicit handling of chained streams |
| [Vorbis](https://xiph.org/vorbis/doc/Vorbis_I_spec.html) | Headers, codebooks, floors, residue, channel coupling and overlap | Independent PCM comparisons including short and long windows |
| [Opus](https://www.rfc-editor.org/rfc/rfc6716.html) | Follow the [decoder updates](https://www.rfc-editor.org/rfc/rfc8251.html) and [Ogg mapping](https://www.rfc-editor.org/rfc/rfc7845.html). Cover SILK, CELT and hybrid decoding. | Conformance vectors, pre-skip, output gain, seeking and end trimming |

Keep one acceptance record per format. Generate small malformed fixtures in FPAS.
Check memory at two stream durations with the same limits. Include the seek index and all retained metadata.
Keep any external test corpus separate from the SDK and runtime. Record a missing independent reference as an open check.
