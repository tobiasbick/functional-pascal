# Std.Net.WebSocket

Use this [RFC 6455](https://www.rfc-editor.org/rfc/rfc6455) client for duplex text and binary messages.
For one-way HTTP events, see [server-sent events](http/sse.md).

## Connect

Call `Open(Scope, Url, Options)` inside [Tasks.Run](../execution/tasks.md).
Reserve one free task per connection. Keep the client in that scope.
Use one consumer for `Receive`. Multiple tasks can call `Send`.
The owner starts a reader in a nested scope and serializes outgoing frames.
Incoming traffic can reach `Receive` while a write waits for the peer.
New sends and pending replies wake the writer. Idle connections wait for events
without periodic reads.

The example expects an echo server on the loopback interface.

```pascal
program Chat;

uses Std.Execution.Tasks as Tasks;
uses Std.Net.WebSocket as Ws;

function Talk(Scope: Tasks.Scope): result of (boolean, Ws.Failure);
begin
  const Link: Ws.Client := try Ws.Open(Scope, 'ws://127.0.0.1:8080/chat', Ws.Options());
  discard try Ws.Send(Link, Ws.Message.Text('hello'));
  const Reply: option of Ws.Message := try Ws.Receive(Link, 5000);
  discard try Ws.Send(Link, Ws.Message.Close(Some(1000), ''));
  discard try Ws.Receive(Link, 6000);
  return Ok(Reply = Some(Ws.Message.Text('hello')));
end function;

begin
  if not Tasks.Run(Talk, 2).Unwrap() then
    panic('Expected an echo');
  end if;
end;

end program;

```

Use an absolute `ws://` or `wss://` URL without a fragment.
For `wss`, use a DNS name that matches the [TLS certificate](tls.md).
Set `Options.Proxy` to an [HTTP proxy configuration](http.md).
The client uses absolute-form requests for plain connections and CONNECT for TLS.
Use `Headers` for application fields. FPAS supplies the host and protocol fields.
List acceptable subprotocols in `Protocols`. Read `Client.Protocol` after the handshake.
An empty string means the server did not select a protocol.
The client rejects unsolicited extensions and does not follow redirects or reconnect.

## Send and receive

- `Send(Link, Item)` returns `Ok(true)` when the queue accepts the message.
  This result does not confirm delivery. On `Failure.Full`, wait before retrying.
- `Receive(Link, TimeoutMs)` returns `Ok(None)` on timeout. Zero checks once.
  A timeout leaves the connection open. Read again for the next event.
- `Message.Text(Value)` and `Message.Binary(Data)` contain complete messages.
  FPAS fragments large sends and validates UTF-8 after it assembles incoming text.
- `Message.Ping(Data)` and `Message.Pong(Data)` carry up to 125 bytes.
  Automatic pong replies take priority between frames, including between fragments.
  A reply waits for any frame already in progress, subject to `WriteTimeoutMs`.
- Send `Message.Close(Some(1000), '')` for normal shutdown.
  A close without a status uses `None` and an empty reason.
  Stop sending and read until the peer close, a terminal failure or your own deadline.
  FPAS echoes a peer close unless it has already started sending its own close.
  After buffered messages, `Receive` returns the terminal outcome on subsequent calls.
- `Cancel(Link)` interrupts pending I/O and waits for cleanup. Scope exit cancels unfinished work.

## Limits and failures

| Option | Default | Scope |
| --- | ---: | --- |
| `OpenTimeoutMs` | 30000 | Resolution, connection, TLS and upgrade |
| `WriteTimeoutMs` | 10000 | One application frame except close |
| `CloseTimeoutMs` | 5000 | Close exchange from the start of transmission, or one automatic control reply |
| `FrameBytes` | 65536 | Payload per frame, from 2 through 2147483647 bytes |
| `MessageBytes` | 1048576 | Assembled text or binary payload, from 1 through 2147483647 bytes |
| `Capacity` | 8 | Entries per incoming, outgoing and control queue, from 1 through 65536 |

Use positive timeouts. Each upgrade header section has a 65536-byte limit.
Allow memory for all three queues, one message per direction in progress, frame buffers and encoding copies.
A full incoming or automatic reply queue terminates the connection with `Full` and attempts close code 1008.

`Failure.Handshake` indicates a failed upgrade. `Transport(Cause)` carries an HTTP transport error,
including certificate failure or unexpected EOF. `Protocol(Code)` identifies invalid framing (1002),
invalid UTF-8 (1007) or oversized input (1009). `CloseTimeout` means the close deadline expired.
`Invalid` rejects local settings or messages. `Random` indicates unavailable secure randomness.
`Closed` indicates a stopped worker or closed send queue.
A valid peer close is a message with an optional status and a reason.

## Source

- [Public API](../../../../src/fpas/std/net/websocket.fpas) and [options and events](../../../../src/fpas/std/net/websocket/model.fpas)
- [Connection ownership](../../../../src/fpas/std/net/websocket/connection.fpas) and [duplex loop](../../../../src/fpas/std/net/websocket/duplex.fpas)
- [Upgrade](../../../../src/fpas/std/net/websocket/upgrade.fpas) and [private handshake digest](../../../../src/fpas/std/net/websocket/challenge.fpas)
- [Frame codec](../../../../src/fpas/std/net/websocket/frames.fpas)

## Tests

- [Local peer and protocol checks](../../../../tests/fpas/std/net/websocket.fpas) (uses a pure-FPAS RFC 6455 SHA-1 handshake check across platforms; file descriptor leak check runs on Linux)
- [Native TLS integration](../../program-structure/runtime/native-tls.md#tests)
