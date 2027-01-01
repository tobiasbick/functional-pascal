# Std.Net.Http.Server

Receive one HTTP/1.1 request per TCP connection. The receiver uses RFC 9110 and RFC 9112 framing.
Use the [HTTP client](../http.md) to send requests.

## Listen and stop

1. Bind a [TCP listener](../sockets.md#tcp) with `using const`. Port zero selects an available port.
2. Get the port with `Net.LocalPort(Listener)`. Keep the listener open throughout `Serve`.
3. Call `Server.Serve(Listener, Stop, Handle, Policy)`. The callback can run concurrently.
4. Send a boolean to the stop mailbox or close it. The server stops admitting handlers.
5. The task scope cancels remaining workers after the drain budget and waits for cleanup.
   Release the listener after `Serve` returns.

The example waits for a local request. It discards the body, returns 204 and stops.
Use a free port and send a request from another terminal.

```pascal
program ReceiveOnce;

uses Std.Execution.Mailboxes as Boxes;
uses Std.Net.Http as Http;
uses Std.Net.Http.Server as Server;
uses Std.Net.Sockets as Net;

procedure Run();
begin
  using const Listener: Net.TcpListener := Net.ListenTcp(
    Net.Endpoint(Address := '127.0.0.1', Port := 8080)
  ).Unwrap();
  const Stop: Boxes.Mailbox of [boolean] := Boxes.Open(1);
  discard Server.Serve(
    Listener, Stop,
    function(var Message: Server.Request): result of [Server.Response, Http.HttpError];
    begin
      while (try Server.Read(var Message)).Length() > 0 do
        null;
      end while;

      Boxes.Close(Stop);
      return Ok(Server.Response(Status := 204));
    end function, Server.Options(Workers := 1)
  ).Unwrap();
end procedure;

begin
  Run();
end program;

```

```sh
curl -i http://127.0.0.1:8080/
```

## Read and respond

`Handle(var Message: Server.Request)` returns `result of [Server.Response, Http.HttpError]`.
Read `Message.Method`, the origin-form `Message.Path` including the query, and `Message.Headers`.
Use `Server.Values(Message, Name)` for all matching values in wire order. Names ignore ASCII case.
Keep the request in its callback. Do not share or copy the read cursor.

Call `Server.Read(var Message)` until it returns an empty byte array.
Each successful read returns at most 16384 payload bytes. Transfer framing is removed. Content encodings remain intact.
Only the final empty read confirms that chunk trailers passed validation.
A read error closes the connection. Discard all provisional data on error.
A malformed head never reaches the callback. A malformed body can fail during the callback.

Accept one Host field. Use one Content-Length, one chunked transfer coding, or neither for an empty body.
The receiver rejects duplicate lengths, mixed framing, invalid chunks, reserved trailer fields, CONNECT, upgrades and Expect.
It validates and discards trailers.

Return a status from 200 through 599, optional headers and a byte array.
The server sets Connection and Content-Length and omits the body for HEAD.
Keep the body empty for 204, 205 and 304. A callback error produces 500 unless the read failed.
An invalid response closes the connection. An early response also closes it, even with unread bytes.

## Limits and deployment

| Option | Default | Scope |
| --- | ---: | --- |
| Workers | 4 | Concurrent connections including handshakes. The OS owns the listen backlog. No application queue. |
| MaxHeaderBytes | 16384 | Head including the request line and CRLF, each chunk line and the trailer section separately |
| MaxBodyBytes | 1048576 | Sum of all payload bytes |
| IdleMs | 5000 | Time between successful transfers |
| TotalMs | 30000 | HTTP I/O deadline across request and response |
| HandshakeMs | 5000 | Separate TLS handshake deadline |
| DrainMs | 5000 | One budget for all remaining workers |

Use positive worker counts and timeouts. Zero drain time requests immediate cancellation.
I/O deadlines do not preempt application code. Keep callbacks cancellable.

With `Credential := None`, bind to loopback or a private interface behind a trusted TLS terminator.
Restrict access to the proxy. Remove untrusted forwarding headers there. Preserve the signed bytes.
For direct HTTPS set `Credential := Some(Selector)`. See [server credentials](../tls.md#server-credentials).

## Signed callbacks

Initialize [HMAC](../../crypto/hmac.md) with the shared key. Feed the signed metadata and every body block in order.
Validate the full tag, timestamp and delivery ID before parsing JSON or starting application work.
Reject duplicate signature fields. Use an atomic, bounded replay cache shared by the handlers.
The consumer owns the signing rules. The receiver does not select a provider or JSON format.

## Source and tests

- [Receiver](../../../../../src/fpas/std/net/http/server.fpas)
- [Signed callback, framing and shutdown tests](../../../../../tests/fpas/std/net/http/receiver.fpas)
- [Duplex callback test](../../../../../tests/fpas/std/net/websocket.fpas)
- [TLS tests](../../../../../tests/native/net/tls.fpas)
