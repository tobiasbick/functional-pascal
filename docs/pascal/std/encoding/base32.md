# Std.Encoding.Base32

Use `Encode(Input, Policy)` and `Decode(Input, Policy)` for a complete byte array.
Both operations return a byte array or a `CodecError`.
Encoded bytes use the uppercase RFC 4648 Base32 alphabet (`A`–`Z` and `2`–`7`).

| Selection | Meaning |
| --- | --- |
| `Padding.Required` | Add or require the exact number of equals signs |
| `Padding.Omitted` | Omit and reject equals signs |

## Stream bytes

1. Call `Start(false, Policy)` to encode. Use `true` to decode.
2. Pass each chunk to `Feed(var S, Input)`. Process the returned bytes in order.
3. Call `Finish(var S)` once. Append its output even when the last input chunk was empty.

You can read `Decoding` and `Policy` on the state. Keep them unchanged during the stream.
The codec keeps residual bits, counters, and the completion flag private.
When `Feed` returns an error, it leaves `S` unchanged.
Discard the state after an error. Accept the complete result only after `Finish` succeeds.

## Validation rules

Each output must fit in `Std.Bytes.MaxLength` bytes.
The decoder accepts only uppercase `A`–`Z` and `2`–`7`.
It rejects lowercase letters, `0`, `1`, `8`, `9`, whitespace, and all other bytes with `CharacterAt`.
A complete group has 8 data characters.
Valid partial final groups contain 2, 4, 5, or 7 data characters with 6, 4, 3, or 1 equals signs.
The decoder rejects invalid final group lengths (1, 3, and 6) and nonzero unused bits with `TailAt`.
It rejects misplaced, excess, missing, and forbidden padding, and any byte after padding, with `PaddingAt`.
An error carries a zero-based byte position. Missing padding refers to the end of input.
Calls to `Feed` or `Finish` after `Finish` return `ClosedAt`.

## Source and tests

- [Codec](../../../../src/fpas/std/encoding/base32.fpas)
- [RFC 4648 and fragmentation tests](../../../../tests/fpas/std/encoding/base32.fpas)
- [Stream partitions](../../../../tests/fpas/std/encoding/partitions.fpas) cover every split combination through eight bytes and 32 generated combinations per longer input.
