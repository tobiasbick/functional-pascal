# Native TLS

The native host runs the [TLS client and server](../../std/net/tls.md) on a nonblocking TCP
socket. Each stream slot owns the descriptor and a platform TLS context.
The caller receives the slot only after the handshake succeeds. The
dispatcher releases both resources on failed acquisition. An idle read can time out or be cancelled without losing buffered input.
Terminal failures retire both directions. The last active transfer releases
the provider state and socket.

TCP and TLS share the [network event loop](native-tcp.md#event-loop). A
TLS operation parks only when it needs socket readiness. The start of
each operation defines one monotonic timeout budget. The handshake keeps
the same budget that the TCP connect used.

[Host dispatch](../../../../src/fpas/runtime/native/runtime/host/tls.fpas) ·
[Host signatures](../compiler/compiler-ir.md#tls-imports)

## Duplex transfers

The owner and its [borrowed channels](../../std/net/tls.md#duplex-transfers)
share one context. The dispatcher serializes provider calls. During a socket
wait the other direction can run. The [TLS wire transport](../../../../src/fpas/runtime/native/runtime/host/tls/wire.fpas)
keeps a partial send together and reserves output for post-handshake replies.
If a writer needs input, the reader yields its readiness registration.
Retries use the original deadline. Closing wakes the other direction before cleanup.

## Linux

The provider uses OpenSSL 3 and the system trust paths. It sets peer
verification, a minimum of TLS 1.2, and the DNS name before calling
`SSL_connect`. The client sends SNI and disables renegotiation. OpenSSL
can require either read or write readiness during any TLS operation.
After the handshake a memory BIO collects encrypted output. The driver
drains it before suspending on a socket write so the reader can use the
same context while the peer drains its receive buffer.

The production ELF writer includes `libssl.so.3` and `libcrypto.so.3` when
the linked runtime uses those symbols. The [C11 build](../build/snapshot.md) links those
libraries for its embedded runtime.

The [server bindings](../../../../src/fpas/runtime/native/runtime/host/tls/server.fpas) load a PEM chain and check the private key.
The server drives `SSL_accept` with the same readiness and cancellation loop.

[OpenSSL provider](../../../../src/fpas/runtime/native/runtime/host/tls/linux.fpas) ·
[ELF linker](../compiler/native-backend.md#elf-linking)

## FreeBSD

The FreeBSD provider shares the [OpenSSL driver](../../../../src/fpas/runtime/native/runtime/host/tls/linux.fpas) and [server bindings](../../../../src/fpas/runtime/native/runtime/host/tls/server.fpas).
It loads `libssl.so.35` and `libcrypto.so.35` from the base system.
Mutex calls in [TLS locking](../../../../src/fpas/runtime/native/runtime/host/tls/linux.fpas) bind `pthread_mutex_init`, `pthread_mutex_lock`, `pthread_mutex_unlock`, and `pthread_mutex_destroy` to `libthr.so.3`.
The FreeBSD ELF writer includes those three shared libraries when the linked runtime uses their symbols.

## Windows

The provider uses Schannel with automatic server certificate validation
and a DNS target name. It acquires outbound credentials with protocols
below TLS 1.2 disabled and with automatic selection of client
credentials disabled. The provider uses the Windows system libraries.

The driver retains unconsumed cipher bytes between SSPI calls and
retains plaintext when it exceeds the next read's limit. It processes
TLS 1.3 post-handshake messages with the existing security context and
the read operation's timeout. It rejects TLS 1.2 renegotiation. It
releases both SSPI handles when the TLS stream closes.

For inbound connections, Schannel selects the current user's certificate by its SHA-256 hash.
The handshake reads the client hello before the first `AcceptSecurityContext` call.

[Schannel transport](../../../../src/fpas/runtime/native/runtime/host/tls/windows.fpas) ·
[SSPI bindings](../../../../src/fpas/runtime/native/runtime/host/tls/windows/sspi.fpas)

## Tests

Linux and FreeBSD integration tests require the OpenSSL command-line tool. They run
an OpenSSL server on a dynamic loopback port and set trust paths in
isolated client processes. The tests generate certificates in temporary
directories and remove them when the test ends. The client fixture also
checks the [HTTPS client](../../std/net/http.md) using those certificates.

- [TLS test driver](../../../../tests/native/net/tls.fpas)
- [TLS client fixture](../../../../tests/native/net/tls_client.fpas)
- [WebSocket duplex, cancellation and certificate fixture](../../../../tests/native/net/websocket_client.fpas)
