# Phase 6. Network services

Build on [streams](03-streams.md), [text conversion](04-text.md) and [serialization](05-serialization.md).
The [HTTP client](../../pascal/std/net/http.md) already supports sessions, proxies, retries and streaming.
The [server](../../../src/fpas/std/net/http/server.fpas) closes each connection after one response and accepts a byte array body.

## 6.1. Addressing and name resolution

1. Introduce `Std.Net.Ip` for parsed IPv4 and IPv6 values, prefix lengths, CIDR membership and canonical display.
   Preserve interface scope where required. Keep ports in [socket endpoints](../../pascal/std/net/sockets.md).
2. Keep [system name resolution](../../pascal/std/net/dns.md) for ordinary connections.
   Add a separate typed record query for MX, TXT, SRV and PTR. Define the resolver source, deadline and cancellation behavior.
3. Distinguish no answer, unknown name, temporary failure, unsupported query and malformed response.
   Bound answer counts, name expansion and alias traversal. Preserve TXT segments and SRV priority and weight.
4. Define one internationalized hostname conversion for DNS, [URI](../../pascal/std/net/uri.md) and TLS consumers.
   Keep display text separate from the canonical connection name. Test invalid labels and trailing dots.

## 6.2. Serve persistent HTTP/1.1 connections

- Separate connection lifetime from request lifetime. Retain unread bytes across requests and reset request state after each response.
  Bound idle time, requests per connection, header bytes and active workers.
- Finish or discard an unread request body within a budget before reuse. Close on incomplete or ambiguous framing.
  Preserve response order when a peer sends consecutive requests without waiting.
- Add a streaming response producer alongside the buffered response.
  Select fixed length or chunked transfer once. Handle partial writes, bodyless statuses and HEAD.
  After headers are sent, terminate a failed response without sending a second status.
- Stop admission on shutdown. Drain active requests until a deadline, then cancel remaining work.
  Verify that idle sockets do not retain all workers.

## 6.3. Events, upgrades and cookies

| Work | Contract and check |
| --- | --- |
| Server-sent events | Add an event writer to complement the [SSE reader](../../pascal/std/net/http/sse.md). Check multiline data, IDs, reconnect input, flush and slow consumers. |
| WebSocket server | Reuse [client](../../pascal/std/net/websocket.md) framing with explicit role rules. Transfer connection ownership once on upgrade. Test fragmented messages, ping, close and cancellation. |
| Client cookies | Make the jar optional and session-owned. Define origin, domain, path, expiry, transport and redirect rules. Use an injected clock. |
| Session support | Parse and emit cookie fields. Keep account identity, application session storage and authorization policy with the caller. |

## 6.4. Add HTTP/2 and mail in separate increments

1. Check protocol negotiation on both [TLS providers](../../pascal/std/net/tls.md).
   Record unavailable capabilities. Preserve explicit HTTP/1.1 selection.
2. Implement bounded frame and header processing. Then add stream state, flow control, cancellation and graceful shutdown.
   Test concurrent streams when one reader stalls. Limit header tables and queued output per connection.
3. Add a streaming MIME reader and writer with limits for nesting, header bytes and attachment size.
   Share transfer encodings with existing encoding units.
4. Add SMTP submission followed by IMAP mailbox selection and message retrieval.
   Define supported extensions, transport policy, credentials, command deadlines and partial delivery outcomes.
   Keep provider-specific login flows outside the protocol units.

## Acceptance

- Use local scripted peers for exact byte transcripts and independent peers for interoperability.
  Include IPv4, IPv6, encrypted connections, one-byte reads, truncated frames and disconnects.
- Serve two requests on one connection with the first body split across reads.
  Verify that a failed request cannot supply bytes to the next request.
- Stream events and WebSocket messages through bounded queues. Verify shutdown with both active and idle clients.
- Record HTTP version, negotiated features, mail extension coverage, throughput, memory per connection and open handle counts.

[Roadmap](README.md) · [Verification](verification.md)
