# Std.Crypto.Hash

Import `Std.Crypto.Hash` as `Hash`. Both routines return the 32 SHA-256 digest
bytes in standard order.

| Routine | Result |
| --- | --- |
| `Sha256(Data)` | Hash an `array of uint8`. Returns `result of (array of uint8, HashError)`. |
| `Sha256File(Path)` | Read a regular file in blocks and hash its contents. Returns `result of (array of uint8, Fs.IoError)`. |

Use `ToUtf8Bytes()` to hash the UTF-8 bytes of a string. An empty array or file
has the standard SHA-256 digest of an empty input. `HashError.Failed` means the
runtime could not compute the digest.

```pascal run
program HashMessage;

uses Std.Console as Console;
uses Std.Crypto.Hash as Hash;

begin
  const Digest: array of uint8 := Hash.Sha256('abc'.ToUtf8Bytes()).Unwrap();
  if Digest.Length() = 32 then
    Console.WriteLn('SHA-256 computed');
  end if;
end;

end program;

```

```text stdout
SHA-256 computed
```

## Tests

The tests compare known SHA-256 vectors for byte arrays and files, including
a million-byte input. They also check file errors.

[Source](../../../../src/fpas/std/crypto/hash.fpas) ·
[Tests](../../../../tests/fpas/std/crypto/hash.fpas) ·
[Runtime digests](../../program-structure/runtime/runtime-support.md#content-digests)
