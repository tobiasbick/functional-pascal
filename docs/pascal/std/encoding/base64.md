# Std.Encoding.Base64

Use `Encode(Input, Style, Policy)` and `Decode(Input, Style, Policy)` for a complete byte array.
Both operations return a byte array or a `CodecError`. Encoded bytes are ASCII.

| Selection | Meaning |
| --- | --- |
| `Alphabet.Standard` | Use plus and slash |
| `Alphabet.UrlSafe` | Use minus and underscore |
| `Padding.Required` | Add or require the exact number of equals signs |
| `Padding.Omitted` | Omit and reject equals signs |

## Stream bytes

1. Call `Start(false, Style, Policy)` to encode. Use `true` to decode.
2. Pass each chunk to `Feed(var S, Input)`. Process the returned bytes in order.
3. Call `Finish(var S)` once. Append its output even when the last input chunk was empty.

You can read `Decoding`, `Style`, and `Policy` on the state. Keep them unchanged during the stream.
The codec keeps residual bits, counters, and the completion flag private.
Each output must fit in a byte buffer.
The decoder rejects whitespace, mixed alphabets, incomplete groups and nonzero unused bits.
An error carries a zero-based byte position. Missing padding refers to the end of input.
Discard the state after an error. Accept the complete result only after successful finalization.

## Source and tests

- [Codec](../../../../src/fpas/std/encoding/base64.fpas)
- [RFC 4648 and fragmentation tests](../../../../tests/fpas/std/text/base64.fpas)
