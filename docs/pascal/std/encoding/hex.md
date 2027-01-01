# Std.Encoding.Hex

Use `Encode(Input)` and `Decode(Input)` for a complete byte array.
Both routines return a byte array or a `CodecError`.
`Encode` emits lowercase ASCII digits (`0`..`9` and `a`..`f`).
`Decode` accepts `0`..`9`, `a`..`f`, and `A`..`F`.

## Stream bytes

1. Call `Start(false)` to encode. Call `Start(true)` to decode.
2. Pass each chunk to `Feed(var S, Input)`. Process the returned bytes in order.
3. Call `Finish(var S)` once to validate the end of the stream.

You can read `Decoding` on `State`. Keep it unchanged during the stream.
The codec keeps byte offsets, the pending high nibble, and the completion flag private.
When decoding, `Feed` carries an unpaired high nibble to the next call.

## Errors

Each error variant carries a zero-based input byte position.

| Variant | Cause |
| --- | --- |
| `CharacterAt(Position)` | Input contains a byte outside `0`..`9`, `a`..`f`, and `A`..`F`. |
| `OddLengthAt(Position)` | A decoded stream ends with an unpaired high nibble at `Position`. |
| `LimitAt(Position)` | Output exceeds `Bytes.MaxLength`, or the byte offset overflows `int64`. |
| `ClosedAt(Position)` | The caller called `Feed` or `Finish` after `Finish`. |

`Decode` rejects prefixes such as `0x`, separators such as space, `-`, and `:`, and non-ASCII bytes.
If `Feed` returns an error, `S` remains unchanged.
`Finish` marks `S` closed before checking for an odd-length tail.
After `Finish` returns, any subsequent `Feed` or `Finish` returns `ClosedAt(Position)`.

## Source and tests

- [Codec](../../../../src/fpas/std/encoding/hex.fpas)
- [RFC 4648 and fragmentation tests](../../../../tests/fpas/std/encoding/hex.fpas)
- [Stream partitions](../../../../tests/fpas/std/encoding/partitions.fpas) cover every split combination through eight bytes and 32 generated combinations per longer input.
