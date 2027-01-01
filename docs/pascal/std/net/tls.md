# Std.Net.Tls

Open an authenticated TLS client stream with
`Connect(At, ServerName, TimeoutMs)`. `At` is a numeric IPv4 or IPv6 TCP
endpoint. Use [Std.Net.Dns](dns.md) to resolve a host name when needed.
Pass the original ASCII DNS name as `ServerName`. Internationalized names
use their ASCII form. A final root dot is optional.

The TLS provider uses `ServerName` for server name indication (SNI) and
certificate name verification. It checks the peer's certificate chain
against the platform trust configuration. Linux uses OpenSSL 3 with its
default trust paths. Windows uses Schannel and the Windows certificate
stores. The client negotiates TLS 1.2 or 1.3, subject to provider and
system policy.

Use `Tls.Pull` and `Tls.Push` as [byte transfer callbacks](../io/streams/transfer.md#choose-callbacks)
on a borrowed `TlsStream`. A clean shutdown ends input. A truncated shutdown returns `TlsError.Truncated`.

| Routine | Result |
| --- | --- |
| `Connect(At, ServerName, TimeoutMs)` | An owned, authenticated `TlsStream` |
| `Upgrade(Stream, ServerName, TimeoutMs)` | Upgrade an open `TcpStream` to an owned, authenticated `TlsStream` |
| `Share(Stream)` | A copyable `TlsChannel` that borrows the open stream |
| `Read(Stream, MaxBytes, TimeoutMs)` | Up to `MaxBytes` plaintext bytes, from 1 to 65536 |
| `Write(Stream, Data, TimeoutMs)` | The number of plaintext bytes accepted from the beginning of `Data` |

Bind a stream with `using const`. Scope exit releases the TLS state and closes
the socket. An empty successful read means the peer sent an authenticated
TLS close notification. Transport EOF before that notification returns
`TlsError.Truncated`. A successful write can accept only part of `Data`.
Advance by the count and send any remaining bytes.

Timeouts count milliseconds. Zero attempts immediate progress. `Connect`
shares one budget between the TCP connection and the TLS handshake. The
deadline controls socket waits. Work inside the platform certificate
provider can take longer.

## Server credentials

Call `Accept(Stream, Credential, TimeoutMs)` on a connected [TCP stream](sockets.md#tcp).
Bind the result with `using const`. Stop using the original stream after the call.
The deadline covers the server handshake. The server does not request a client certificate.

- Linux uses a local PEM file path. Put the leaf certificate first, followed by its chain and matching unencrypted private key.
  Restrict the file to the server account.
- Windows uses 64 hexadecimal digits for the SHA-256 fingerprint of the certificate in the current user's Personal (MY) store.
  The server account needs access to its private key.

Keep credentials local and trusted. Certificate loading uses synchronous provider calls.
Use the [HTTP receiver](http/server.md) to accept HTTPS requests.

## Duplex transfers

Call `Tls.Share(Stream)` and pass the resulting channel to [scoped tasks](../execution/tasks.md).
Join them before the owner's `using const` scope ends. Copies share the same
connection. Keep the token opaque. A stale channel returns `TlsError.Closed`.

One `Channel.Read(MaxBytes, TimeoutMs)` and one `Channel.Write(Data, TimeoutMs)`
can progress together. The same limits apply across all copies and direct
stream calls. A second operation in the same direction returns `Busy`.
Timing out or cancelling an idle read leaves the writer usable.
A transport or protocol failure, or interruption during a partial send,
ends the connection in both directions. Reconnect before retrying.

| Error | Meaning |
| --- | --- |
| `InvalidEndpoint` | The TCP address is malformed or the port is zero. |
| `InvalidName` | The reference identity is outside the supported DNS name syntax. |
| `Certificate` | The platform rejected the server's certificate or identity. |
| `Timeout` | The operation did not complete within its socket wait budget. |
| `Transport` | The TCP connection or data transfer failed. |
| `Protocol` | The provider rejected the handshake or TLS records. |
| `Truncated` | The peer closed TCP before a TLS close notification. |
| `Closed` | The stream is closed or has reached the end of TLS. |
| `Limit` | The size or resources exceeded a supported limit. |
| `Busy` | Another operation occupies the same direction. |
| `Unavailable` | The provider could not initialize the connection. |
| `Other` | The runtime reported a different error. |

## Example

Supply the endpoint and the DNS name of a TLS server that sends a greeting.

```pascal
program ReadGreeting;

uses Std.Console as Console;
uses Std.Net.Sockets as Net;
uses Std.Net.Tls as Tls;
uses Std.Text.Format as Format;

begin
  const At: Net.Endpoint := Net.Endpoint(Address := '192.0.2.1', Port := 443);
  using const Stream: Tls.TlsStream := Tls.Connect(At, 'example.test', 5000).Unwrap();
  const Channel: Tls.TlsChannel := Tls.Share(Stream).Unwrap();
  const Data: array of uint8 := Channel.Read(1024, 5000).Unwrap();
  Console.WriteLn(Format.Int64(Data.Length(), Format.Radix.Decimal));
end;

end program;

```

## Tests

Loopback tests check invalid names, invalid endpoints, and handshake
timeouts. The Linux integration tests use locally generated certificates
to verify chain trust, DNS names, SNI, and authenticated data transfer.
The [duplex fixture](../../../../tests/native/net/tls_client.fpas) checks cancellation, read timeouts and progress under backpressure.
The tests also check that a TCP close without a TLS close notification fails.

[Source](../../../../src/fpas/std/net/tls.fpas) ·
[Tests](../../../../tests/fpas/std/net/tls.fpas) ·
[Providers and integration tests](../../program-structure/runtime/native-tls.md)
