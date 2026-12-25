# Std.Crypto.Random

Import `Std.Crypto.Random` as `Random`. Use `RandomBytes(Count)` to read bytes
from the operating system's cryptographic random generator. The count is an
`int64`. A successful result contains exactly that many bytes.

`RandomBytes(0)` returns an empty array without asking the operating system
for random bytes. The function returns `result of (array of uint8, RandomError)`.

| Error | Condition |
| --- | --- |
| `InvalidCount` | The count is negative. |
| `Limit` | The count exceeds the supported array size or the host cannot reserve a temporary buffer. |
| `Unavailable` | The operating system could not supply all the requested bytes. |

On Linux, `Unavailable` also covers a kernel generator that is not ready yet.
Use [`Std.Math.Random`](../math/random.md) for a reproducible sequence.

```pascal run
program SecureBytes;

uses Std.Console as Console;
uses Std.Crypto.Random as Random;

begin
  const Token: array of uint8 := Random.RandomBytes(32).Unwrap();
  if Token.Length() = 32 then
    Console.WriteLn('32 bytes generated');
  end if;
end;

end program;

```

```text stdout
32 bytes generated
```

## Tests

The tests check the length of successful results and invalid counts.

[Source](../../../../src/fpas/std/crypto/random.fpas) ·
[Tests](../../../../tests/fpas/std/crypto/random.fpas) ·
[Runtime generator](../../program-structure/runtime/runtime-support.md#secure-random-bytes)
