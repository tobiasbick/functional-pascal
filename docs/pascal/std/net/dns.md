# Std.Net.Dns

Use `Dns.Resolve(Name)` to get numeric IPv4 and IPv6 addresses with the
operating system resolver. The return type is `result of (array of string, DnsError)`.
The array follows the resolver's order and
contains each address once. Local hosts files and network resolution
follow the operating system's configuration.

Pass an ASCII host name, an internationalized name in ASCII form,
or a numeric IP literal. Put a returned address directly in
`Std.Net.Sockets.Endpoint.Address` and supply the service port separately.
When a connection fails, the caller can try the next address. Use `Dns.ResolveWithin(Name, TimeoutMs)` to bound the wait in milliseconds.
Zero and `Resolve` use the system timeout. Both calls run on an I/O worker.
Cancelling a [task](../execution/tasks.md) stops its wait. The worker can finish later.
On Linux and Windows, up to 32 system lookups can run at once. A further request returns `DnsError.Limit`.
A cancelled or expired lookup keeps its slot until the worker finishes. The runtime discards its result.
File tasks use a separate budget of 32 jobs. Timers and socket readiness can progress while both kinds of work run.
See [resolver ownership](../../program-structure/runtime/native-tcp.md#system-resolver).

| Error | Meaning |
| --- | --- |
| `InvalidName` | The name is empty, exceeds 254 bytes, or contains unsupported characters. |
| `NotFound` | The resolver found no IPv4 or IPv6 addresses. |
| `TryAgain` | The resolver reported a temporary failure. |
| `Timeout` | The wait reached the requested deadline. |
| `Limit` | Memory or another resolver resource was unavailable. |
| `Other` | The resolver reported a different error. |

```pascal run
program ResolveLoopback;

uses Std.Console as Console;
uses Std.Net.Dns as Dns;

begin
  const Addresses: array of string := Dns.Resolve('127.0.0.1').Unwrap();
  Console.WriteLn(Addresses[0]);
end;

end program;

```

```text stdout
127.0.0.1
```

## Tests

Tests resolve localhost and numeric addresses. They check invalid inputs
and use the returned addresses with TCP and UDP.

[Source](../../../../src/fpas/std/net/dns.fpas) ·
[Tests](../../../../tests/fpas/std/net/dns.fpas) ·
[Sockets](sockets.md) ·
[System resolver](../../program-structure/runtime/native-tcp.md#system-resolver)
