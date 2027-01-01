# Std.Net.Sockets

Import `Std.Net.Sockets` to exchange TCP bytes or UDP datagrams. Bind
each `TcpListener`, `TcpStream`, or `UdpSocket` with `using const` to close it
when the scope ends.

Use `PullTcp` and `PushTcp` as [byte transfer callbacks](../io/streams/transfer.md#choose-callbacks)
for `TcpStream`. They preserve socket errors and the remaining wait.
UDP datagrams have message boundaries and use `SendTo` and `ReceiveFrom`.

## Endpoints

An `Endpoint` contains a numeric IP literal in `Address` and a host-order
`uint16` in `Port`. Use `127.0.0.1` or `::1` for local tests. Use port zero
with `ListenTcp` or `BindUdp` to let the operating system select a free port.
IPv6 sockets accept IPv6 traffic. An IPv6 literal can include a decimal scope
ID such as `fe80::1%3`. Use [Std.Net.Dns](dns.md) to resolve host names.

## TCP

| Routine | Result |
| --- | --- |
| `ListenTcp(At)` | An owned listener bound to the endpoint |
| `LocalPort(Listener)` | The port of a bound listener |
| `ConnectTcp(At, TimeoutMs)` | An owned stream connected to the endpoint |
| `Accept(Listener, TimeoutMs)` | An owned stream for the next client. The listener remains open. |
| `ShareListener(Listener)` | Borrow a listener. Call `Channel.Accept(TimeoutMs)` from one task at a time. |

| Routine | Result |
| --- | --- |
| `Read(Stream, MaxBytes, TimeoutMs)` | Up to `MaxBytes` bytes. An empty successful array means EOF. |
| `Write(Stream, Data, TimeoutMs)` | The number of bytes accepted from the beginning of `Data`. |
| `ShutdownWrite(Stream)` | Send EOF to the peer. Keep the read direction open. Repeat safely. |

`Read` accepts sizes from 1 to 65536. An invalid size returns `SocketError.Limit`.
`Write` attempts to send up to 65536 bytes. Use its result to advance past
bytes already sent. Reading or writing can transfer fewer bytes than requested.
Use a length field or delimiter when the application protocol needs messages.

Keep the listener open until all accepting tasks finish. See the [HTTP receiver](http/server.md).

## UDP

| Routine | Result |
| --- | --- |
| `BindUdp(At)` | An owned UDP socket bound to the endpoint |
| `UdpLocalPort(Socket)` | The port of a bound UDP socket |
| `SendTo(Socket, Destination, Data, TimeoutMs)` | The complete size of one accepted datagram |
| `ReceiveFrom(Socket, MaxBytes, TimeoutMs)` | One datagram with its sender, retained bytes, and truncation flag |

`SendTo` accepts an empty payload. If the payload is too large for UDP, it
returns `SocketError.Limit`. Acceptance by the local OS does not guarantee delivery.

`ReceiveFrom` accepts limits from 0 to 65535 bytes. It consumes one datagram.
If the payload exceeds `MaxBytes`, `Data` contains its prefix and
`Truncated` is true. An empty datagram returns empty `Data` with
`Truncated` false. A zero-byte limit still receives the sender and reports
whether the datagram had data. Reply to `Sender` with `SendTo`.

## Timeouts and concurrent calls

Timeouts are `uint64` milliseconds. Zero attempts the operation immediately.
A wait that expires returns `SocketError.Timeout`.
A TCP stream supports one read and one write at the same time. `ShutdownWrite` uses the write direction.
A UDP socket supports one receive and one send at the same time.
A second call in the same direction returns `SocketError.Busy` immediately.
These limits apply across the owner and all channel copies.
Port queries, accept and TLS upgrade require exclusive access to their resource.
Cancellation and timeout release only the affected direction.

## Sharing a socket between tasks

Keep the owner in a `using const` binding. Call `ShareTcp(Stream)` or `ShareUdp(Socket)` and pass the resulting channel to a task.
Capture only the channel. The compiler rejects captures of the owner with `FP3064`.
Join the tasks before the owner leaves scope. Closing the owner interrupts pending transfers.
A channel that outlives its owner returns `SocketError.ConnectionClosed`.

Use `TcpChannel.Read`, `Write` and `ShutdownWrite` with the same arguments as the owner calls after the stream argument.
Use `UdpChannel.SendTo` and `ReceiveFrom` in the same way.
Use one writer task to keep a sequence of partial writes together.

```pascal run
program SharedSocket;

uses Std.Console as Console;
uses Std.Execution.Tasks as Tasks;
uses Std.Net.Sockets as Net;

function Exchange(Scope: Tasks.Scope): result of (boolean, Net.SocketError);
begin
  using const Owner: Net.UdpSocket := try Net.BindUdp(
    Net.Endpoint(Address := '127.0.0.1', Port := 0)
  );
  const Local: Net.Endpoint := Net.Endpoint(
    Address := '127.0.0.1',
    Port := try Net.UdpLocalPort(Owner)
  );
  const Channel: Net.UdpChannel := try Net.ShareUdp(Owner);
  const Reader: Tasks.Handle of (Net.Datagram, Net.SocketError) := Tasks.Start(
    Scope, function(): result of (Net.Datagram, Net.SocketError) begin
      return Channel.ReceiveFrom(1, 2000);
    end function
  );
  discard try Channel.SendTo(Local, [42], 2000);
  const Packet: Net.Datagram := try Tasks.Join(Reader).Unwrap();
  return Ok(Packet.Sender = Local);
end function;

begin
  if Tasks.Run(Exchange, 1).Unwrap() then
    Console.WriteLn('Received from the same socket');
  end if;
end;

end program;

```

```text stdout
Received from the same socket
```

## Socket errors

| Variant | Meaning |
| --- | --- |
| `InvalidAddress` | The address is malformed or a destination uses port zero. |
| `AddressInUse` | The endpoint is already bound. |
| `ConnectionRefused` | The remote endpoint refused the connection. |
| `ConnectionClosed` | The connection was reset or its write side is closed. |
| `Unreachable` | The operating system could not reach or select the address. |
| `AccessDenied` | The operating system denied access. Winsock can report this for a port with exclusive ownership. |
| `Limit` | The size is invalid or a resource limit prevented the operation. |
| `Timeout` | The operation did not complete within its budget. |
| `Busy` | Another operation uses the same direction or needs exclusive access. |
| `Other` | The operating system reported a different error. |

```pascal run
program LocalListener;

uses Std.Console as Console;
uses Std.Net.Sockets as Tcp;

begin
  using const Server: Tcp.TcpListener := Tcp.ListenTcp(
    Tcp.Endpoint(Address := '127.0.0.1', Port := 0)
  ).Unwrap();
  if Tcp.LocalPort(Server).Unwrap() > 0 then
    Console.WriteLn('TCP listener open');
  end if;
end;

end program;

```

```text stdout
TCP listener open
```

The following program sends a datagram over IPv4 loopback and reads its
first byte.

```pascal run
program LocalDatagram;

uses Std.Console as Console;
uses Std.Net.Sockets as Net;

begin
  const Local: Net.Endpoint := Net.Endpoint(Address := '127.0.0.1', Port := 0);
  using const Receiver: Net.UdpSocket := Net.BindUdp(Local).Unwrap();
  using const Sender: Net.UdpSocket := Net.BindUdp(Local).Unwrap();
  const Destination: Net.Endpoint := Net.Endpoint(
    Address := Local.Address,
    Port := Net.UdpLocalPort(Receiver).Unwrap()
  );
  discard Net.SendTo(Sender, Destination, [1, 2], 2000).Unwrap();
  const Packet: Net.Datagram := Net.ReceiveFrom(Receiver, 1, 2000).Unwrap();
  if Packet.Truncated then
    Console.WriteLn('Received a datagram prefix');
  end if;
end;

end program;

```

```text stdout
Received a datagram prefix
```

## Tests

The tests use IPv4 and IPv6 loopback. They check port allocation, timeouts,
partial writes, binary transfers, half-close, and peer EOF. They also check
cancellation and more pending connections than the I/O worker pool has slots.
The UDP tests cover datagram boundaries, replies to senders, truncation,
empty payloads, and socket cleanup on cancellation. They race a read against cancellation and timeout,
rebind the same port and check that timers run during a pending receive.

[Source](../../../../src/fpas/std/net/sockets.fpas) ·
[Socket tests](../../../../tests/fpas/std/net/sockets.fpas) ·
[Duplex tests](../../../../tests/fpas/std/net/duplex.fpas) ·
[Scheduling tests](../../../../tests/fpas/std/net/scheduling.fpas) ·
[Datagram tests](../../../../tests/fpas/std/net/datagrams.fpas) ·
[Native network I/O](../../program-structure/runtime/native-tcp.md)

