# Std.Crypto.Hmac

Use HMAC-SHA-256 (RFC 2104 and RFC 4231) to authenticate a byte sequence with a shared secret.
For a digest without a key, use [Std.Crypto.Hash](hash.md).

| Call | Result on success |
| --- | --- |
| `Sha256(Key, Data)` | A 32-byte tag for the complete message |
| `Start(Key)` | A fresh keyed `State` |
| `Update(var Current, Data)` | Appends bytes in order and returns true |
| `Finish(Current)` | The full tag, without changing the state |
| `Verify(Current, Tag)` | True only for the matching full tag |

All calls return a result with `Hash.HashError`. Pass byte arrays for the key, message and tag.
Decode an encoded tag before verification. A tag of any other length fails.
For a 32-byte tag, verification compares every byte without a mismatch exit.
This does not guarantee constant execution time for an entire request.

The state holds two fixed-size SHA-256 snapshots. It does not retain previous chunks.
Keep the key and state private. Do not log them. The runtime does not promise secure erasure of copies.
Use [secure random bytes](random.md) for a new key. This example uses a synthetic key.

```pascal run
program Authenticate;

uses Std.Console as Console;
uses Std.Crypto.Hmac as Hmac;

begin
  const Key: array of uint8 := 'example'.ToUtf8Bytes();
  const Tag: array of uint8 := Hmac.Sha256(Key, 'hello'.ToUtf8Bytes()).Unwrap();
  var State: Hmac.State := Hmac.Start(Key).Unwrap();
  discard Hmac.Update(var State, 'he'.ToUtf8Bytes()).Unwrap();
  discard Hmac.Update(var State, 'llo'.ToUtf8Bytes()).Unwrap();
  if Hmac.Verify(State, Tag).Unwrap() then
    Console.WriteLn('verified');
  end if;
end;

end program;

```

```text stdout
verified
```

For [HTTP callbacks](../net/http/server.md), verify the original body before parsing JSON.
The consumer defines the signature format, timestamp policy and replay check.

## Source and tests

- [Authentication routines](../../../../src/fpas/std/crypto/hmac.fpas)
- [Incremental SHA-256](../../program-structure/runtime/runtime-support.md#content-digests)
- [Vectors and rejection tests](../../../../tests/fpas/std/crypto/hmac.fpas)
