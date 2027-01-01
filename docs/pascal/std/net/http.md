# Std.Net.Http

Use `Send` for a buffered HTTP or HTTPS exchange. Use `Exchange` to
produce request bytes and consume response bytes in bounded chunks.
Both calls return the final status, URL, reason phrase, and response fields.

Pass an absolute URL. HTTP accepts DNS names and numeric IPv4 or IPv6
addresses. Numeric addresses skip the system resolver. HTTPS uses a DNS name for SNI and certificate verification, as
described in the [TLS client guide](tls.md). The client resolves names
with [Std.Net.Dns](dns.md) and can try multiple addresses before sending
the request.

For inbound callbacks, use [Std.Net.Http.Server](http/server.md).

## Buffered requests

`Request` holds the URL, method, and ordered application headers.
The method defaults to `GET`. Supply the payload as a byte array.
`Send` opens a fresh HTTP/1.1 connection for each hop.
Use [`SessionSend`](#sessions-and-connection-reuse) to reuse idle connections.
The client supplies `Host`, `Connection`, and the applicable body length or transfer coding.

The example expects a local server listening on port 8080.

```pascal
program FetchPage;

uses Std.Console as Console;
uses Std.Net.Http as Http;
uses Std.Text.Format as Format;

begin
  const Request: Http.Request := Http.Request(Url := 'http://127.0.0.1:8080/page');
  const Answer: Http.Response := Http.Send(Request, [], Http.Options()).Unwrap();
  Console.WriteLn(Format.UInt64(cast Answer.Head.Status as uint64, Format.Radix.Decimal));
end;

end program;

```

A completed HTTP exchange returns the status the server sent, including
4xx and 5xx statuses. Check `Response.Head.Status` when the application
requires a particular status. Use `HeaderValues` for case-insensitive
field lookup. It returns repeated values in wire order. Header values
use code points 0 through 255 to represent individual bytes.

## Stream adapters

Use `ExchangeStreams(Metadata, Frame, Source, Pull, Destination, Push, Limits, Deadline)`
to connect [transfer callbacks](../io/streams/transfer.md#choose-callbacks) to a fresh HTTP exchange.
It borrows both handles and returns the final `ResponseHead` on success.
The source supplies successive blocks according to `Frame`. The client sends each decoded response chunk to `Push`.
It retries only the unwritten suffix before accepting another chunk.
The transfer deadline caps the total HTTP timeout. Cancellation checks run before the exchange and each callback.
An in-progress host call can still finish. Configure the HTTP idle and connection timeouts as well.

`StreamError` preserves the error family for each direction.
`Upload` carries the source failure. `Download(Before, Cause)` counts complete earlier chunks in `Before`.
Add the confirmed prefix from `Cause` for the latest chunk.
`Protocol` carries the HTTP error. `Stopped` indicates an initial deadline failure.
`WouldBlock` stops the exchange when an upload source has no bytes ready. It does not signal a normal end.
Keep the source and destination alive. The exchange does not rewind either handle or roll back earlier output.

The [adapter tests](../../../../tests/native/net/streamadapters.fpas) exercise a fixed upload, chunked response,
output budget and cancellation on local connections.

## Streaming requests and responses

Call `Exchange(Request, Frame, Source, Produce, Destination, Consume, Options)`.
The producer and consumer borrow their respective contexts. For example,
pass an open [file reader and file writer](../io/fs/file.md) as the contexts.
The call returns the final `ResponseHead`.

| Request framing | Producer behavior |
| --- | --- |
| `BodyMode.NoBody` | The client skips the producer. |
| `BodyMode.Fixed(Length)` | Supply exactly `Length` bytes. An early final response can end the upload sooner. |
| `BodyMode.Chunked` | Supply chunks until an empty array signals the end. |

`Produce(Source, Offset, Limit)` returns at most `Limit` bytes. `Offset`
counts bytes supplied so far. It does not confirm delivery to the server.

For a streaming upload, `Exchange`, `ExchangeRetryable`, and `SessionExchange` start reading
after the request headers, including over TLS and through proxies.
Informational responses such as 100 and 103 allow the upload to continue.
A final response such as 413 stops demand for more chunks. The client
finishes any callback in progress and can discard buffered request data.
Keep both contexts alive until the call returns. Callbacks run serially,
and the client joins its I/O tasks before returning. Buffered requests
still finish sending before they read the response.

`Consume(Destination, Head, Data)` receives nonempty response chunks.
The first chunk prevents further [retries](#retries) for this request.
Return `Ok(true)` to continue.
Return `Ok(false)` to stop with `HttpError.ConsumerStopped`, or return
an error to stop with that error. If a later read or framing check fails,
earlier chunks can already have reached the consumer.

The client reads fixed-length, chunked, and connection-delimited response
bodies. It removes HTTP message framing and validates the trailer syntax.
By default, the payload keeps its content coding. Enable [gzip decoding](#content-decoding) with `Decompress`.
The client skips informational responses before the final response. Protocol upgrades produce `HttpError.Protocol`.

## Limits and redirects

| Option | Default | Scope |
| --- | --- | --- |
| `ConnectTimeoutMs` | 30000 | DNS, all candidate addresses and TLS setup for one hop |
| `IdleTimeoutMs` | 30000 | Time between successful reads or writes after connection setup |
| `TotalTimeoutMs` | `Some(30000)` | Entire exchange, including redirects |
| `MaxHeaderBytes` | 65536 | Request head, response status and fields, chunk-size lines, and trailers |
| `MaxBodyBytes` | `Some(16777216)` | Final response payload (decoded when `Decompress` is true) |
| `MaxWireBytes` | `None` | Optional limit on payload bytes before content decoding |
| `MaxRedirects` | 5 | Number of redirects followed. Zero returns the first response. |
| `Decompress` | `false` | Advertise `Accept-Encoding: gzip` when absent and decode gzip bodies incrementally |
| `Proxy` | `None` | Explicit HTTP proxy URL, proxy credentials, and bypass rules |
| `Retry` | `MaxAttempts := 1` | Opt-in retry policy for repeatable requests |

The header limit must be between 1 and 1048576 bytes. It applies separately
to the outgoing head, accumulated incoming heads, each chunk-size line, and
the trailers. Declared lengths and received chunks are checked before they
add bytes to the response.

Set `TotalTimeoutMs := None` to stream without a total deadline.
Set `MaxBodyBytes := None` to stream without a cumulative payload limit.
Use both settings for an open event stream. `Send` and `SessionSend` reject either omission.
For buffered responses, `MaxBodyBytes` must not exceed [`Std.Bytes.MaxLength`](../bytes.md).
A byte limit of `Some(0)` accepts only an empty body.
If the client does not decode the body, the smaller of the two limits applies.
The client checks each declared length before delivery.
For a close-delimited response, it delivers the allowed prefix and checks for EOF.
Each transfer and consumer call handles at most 16384 payload bytes.
A larger HTTP chunk crosses multiple transfers. Set application record limits separately.

### Deadlines and cancellation

All time limits use positive monotonic milliseconds. The earliest deadline wins.
The total deadline wins a tie. The connection budget starts before lookup on each hop.
After setup, only a successful nonempty read or write resets the idle clock.
Reading buffered bytes, parsing fields and calling application code do not reset it.

`HttpError.Timeout(During, Expired)` identifies the stage and budget.
`Stage` has the values `Resolve`, `Connect`, `SecureConnect`, `Upload`, `Headers` and `Body`.
`SecureConnect` includes TCP setup and the TLS handshake.
`Budget` has the values `Connect`, `Idle` and `Total`.

Run the exchange in a [task](../execution/tasks.md) to cancel it from another task.
Call `Tasks.Cancel` and then `Tasks.Join`. A cancelled task returns `None` after cleanup.
A finished task keeps its result. At a pending wait, cancellation takes precedence over readiness.
The client releases each owned connection when its scope ends.
A [system lookup](../../program-structure/runtime/native-tcp.md#system-resolver) can finish on a worker after cancellation.

Callbacks must cooperate with cancellation. Use cancellable waits and bound CPU work.
The client cannot preempt a callback. It preserves callback errors and explicit consumer stops.
After a successful callback, the next deadline check includes the time spent in the callback.

### Redirects

The client follows 301, 302, 303, 307, and 308 responses with a `Location`
field. It resolves relative locations against the current URL. For 303 it
uses GET, or preserves HEAD. For 301 and 302 it changes POST to GET and
removes its body. Other followed redirects preserve the method.

A change of origin drops application headers. HTTPS downgrades return
`InvalidRedirect`. If a redirect would send a body to another origin, the client returns `RedirectBody`.
On the same origin, the client can replay buffered bodies and `ExchangeRetryable` uploads.
For `ExchangeRetryable`, the producer must support restarting at offset zero on a redirect.
The client calls `ResetSource` only before a retry.
If a redirect requires `Exchange` or `SessionExchange` to replay an upload, the call returns `RedirectBody`.
Direct calls open a fresh connection for each hop.
Sessions check the destination and proxy before selecting an idle connection.

## Sessions and connection reuse

Call `OpenSession(Within, Config)` to create a persistent `Session` inside a
caller-owned [task scope](../execution/tasks.md). Use `SessionSend` and
`SessionExchange` to reuse idle HTTP/1.1 connections across requests.
The session worker requests one chunk at a time after sending the request headers.
If connection setup or a proxy tunnel fails, the session never calls the producer.
The caller runs the callbacks and retains ownership of open files.
Ensure the task scope concurrency limit accommodates the session coordinator,
open connection workers, and concurrent callers.

In `SessionOptions`, use positive values for `MaxIdleTimeMs`, `MaxTotalConnections` and `MaxConnectionsPerOrigin`.
The per-origin limit must not exceed the total limit.
Set `MaxQueuedRequests` to zero to reject callers when no slot is available.
If a caller cancels or times out, its queue slot becomes available to another caller.
At the connection limit, the pool can close an idle connection to serve a queued request for another origin.
The pool partitions idle connections by origin, proxy, TLS mode, and proxy credentials. A connection is
returned to the pool only when the upload completed, the response was fully
consumed, no unread bytes remain and the peer allows keep-alive. An early
response during an incomplete upload, cancellation, a consumer stop or
truncation retires that connection. A later request can open a fresh one.

Both shutdown calls stop admission, reject queued callers and close idle connections.
`DrainSession(Client)` waits for active exchanges. `CancelSession(Client)` requests their cancellation.
Concurrent shutdown calls can wait for the same workers. After shutdown, either call returns immediately.

## Proxies

Set `Options.Proxy` to a `ProxyConfig` with an `http://` proxy URL, optional
`Proxy-Authorization` value, and `Bypass` host rules (`host`, `.suffix`,
`host:port`, or `*`). Plain HTTP requests use absolute-form targets through
the proxy. HTTPS requests open an HTTP `CONNECT` tunnel and upgrade the socket
with [Std.Net.Tls.Upgrade](tls.md) to verify the target certificate.

Proxy credentials stay separate from application headers and are rejected in
`Request.Headers`. Redirects recompute proxy routing and bypass rules per hop.

## Retries

By default, `RetryPolicy.MaxAttempts` is 1. This count includes the initial request.
When the limit exceeds 1, the client can retry responses with a status in `RetryStatuses`
and some transport failures.
The default methods are GET, HEAD, OPTIONS, PUT, DELETE and TRACE.
Enable `AllowNonIdempotent` only when the server can handle duplicate submissions.
For a streaming request with a body, use `ExchangeRetryable` and supply a reset function.

The client stops retrying as soon as it passes response bytes to `Consume`.
For example, it can retry an empty 503 response. If the next 503 response delivers
a chunk to `Consume` and completes, the call returns status 503 with `Attempts` set to 2.
For buffered calls, the client can discard a response body and retry.

All attempts share the original total deadline. The returned `ResponseHead.Attempts` gives the attempt count.
By default, the client honors `Retry-After` in seconds or as an HTTP date, up to `MaxDelayMs`.
Without a usable header, the client calculates an exponential delay with random jitter.
It rounds the jitter down to whole milliseconds.
For example, `Http.RetryDelayMs(1, Http.RetryPolicy(), None, 0, 0.125)` returns 112 ms.

## Content decoding

Set `Options.Decompress := true` to enable incremental [gzip decoding](../compress/gzip.md).
The client adds `Accept-Encoding: gzip` if the request has no `Accept-Encoding` field.
It decodes responses with exactly one `Content-Encoding` field whose value is `gzip` or `x-gzip`, ignoring case.
Other encodings and combinations pass through unchanged.
Decoded chunks can reach the streaming consumer before the decoder checks the final checksum.
The original response headers remain in `ResponseHead.Headers`.
`MaxBodyBytes` limits decoded output. `MaxWireBytes` limits the payload before decoding.

## Errors

Use `HttpError` to distinguish failures in each part of the exchange.

| Errors | Condition |
| --- | --- |
| `InvalidUrl`, `InvalidMethod`, `InvalidHeader`, `InvalidOptions` | The request or its configuration failed validation. |
| `NameResolution`, `Connect`, `Certificate`, `Tls`, `Transport` | Resolving, opening, verifying, or using the connection failed. |
| `Protocol`, `Truncated`, `Decode` | The server sent invalid HTTP framing, invalid gzip data, or ended early. |
| `Timeout`, `HeaderLimit`, `BodyLimit` | The exchange exceeded its time, metadata, or payload budget. |
| `InvalidRedirect`, `RedirectLimit`, `RedirectBody` | The redirect could not be followed under the exchange rules. |
| `ProxyAuth`, `ProxyConnect` | The HTTP proxy rejected authentication or refused the `CONNECT` tunnel. |
| `SessionClosed`, `QueueFull` | The session is closing or its waiter queue is full. |
| `UploadLength`, `ConsumerStopped` | The producer supplied an invalid chunk or the consumer stopped. |

## Tests

Loopback tests cover fragmented response framing, streaming through file
handles, validation, limits, redirects, connection pooling, proxies, retries,
and incremental gzip decoding. The TLS integration fixture also exercises HTTPS
with a trusted and an untrusted local certificate.

- [Deadline and cancellation tests](../../../../tests/fpas/std/net/http/deadlines.fpas)
- [Session and pooling tests](../../../../tests/fpas/std/net/http/sessions.fpas)
- [Proxy and CONNECT tests](../../../../tests/fpas/std/net/http/proxies.fpas)
- [Retry and backoff tests](../../../../tests/fpas/std/net/http/retries.fpas)
- [HTTP gzip compression tests](../../../../tests/fpas/std/net/http/compression.fpas)
- [Long stream tests](../../../../tests/native/net/streams.fpas) and [multipart and SSE client](../../../../tests/native/net/http_stream.fpas)
- [HTTP tests](../../../../tests/fpas/std/net/http.fpas)
- [Streaming tests](../../../../tests/fpas/std/net/http/streaming.fpas)
- [Scripted loopback server](../../../../tests/fpas/std/net/http/server.fpas)
- [TLS and HTTPS integration tests](../../program-structure/runtime/native-tls.md#tests)

## Source

- [Public client](../../../../src/fpas/std/net/http.fpas)
- [Exchange, redirects, and retries](../../../../src/fpas/std/net/http/exchange.fpas)
- [Concurrent upload and response](../../../../src/fpas/std/net/http/duplex.fpas)
- [Direct and tunnel hop execution](../../../../src/fpas/std/net/http/direct.fpas)
- [Persistent session client](../../../../src/fpas/std/net/http/session.fpas)
- [Session pool coordinator](../../../../src/fpas/std/net/http/session/pool.fpas)
- [Session connection worker](../../../../src/fpas/std/net/http/session/worker.fpas)
- [Proxy routing and CONNECT tunnel](../../../../src/fpas/std/net/http/proxy.fpas)
- [Retry policy and Retry-After parser](../../../../src/fpas/std/net/http/retry.fpas)
- [Request and response model](../../../../src/fpas/std/net/http/model.fpas)
- [URLs and origins](../../../../src/fpas/std/net/http/target.fpas)
- [Header fields](../../../../src/fpas/std/net/http/headers.fpas)
- [TCP and TLS adapters](../../../../src/fpas/std/net/http/transport.fpas)
- [Buffered wire I/O](../../../../src/fpas/std/net/http/wire.fpas)
- [Request serialization and upload](../../../../src/fpas/std/net/http/upload.fpas)
- [Response status and framing](../../../../src/fpas/std/net/http/response/head.fpas)
- [Response body reader](../../../../src/fpas/std/net/http/response/body.fpas)
