# Native network I/O

The runtime implements [`Std.Net.Sockets`](../../std/net/sockets.md) with
nonblocking OS sockets and the existing task dispatcher.
[TLS client streams](native-tls.md) use the same event loop.

## Event loop

The runtime tries nonblocking accept, read and write operations before registering for readiness.
An immediate result or a zero timeout needs no registration.
On Linux, the owner checks the descriptor with a zero-timeout `poll` and registers `EPOLLONESHOT` interest with `epoll` if necessary.
The event carries only a wakeup tag. After a wakeup the owner checks the descriptor again.
The socket stores the active mask. A second direction adds its interest with `EPOLL_CTL_MOD`.
Completion removes only that direction. The last waiter removes the registration. A late event cannot access a previous task's stack or complete a new read.
A `Sync` mutex in [the completion queue](../../../../src/fpas/runtime/native/runtime/host/events.fpas) protects the queue pointer and wait counter.
Each `epoll_wait` poll drains the internal wakeup pipe.

Windows uses `WSAEventSelect` for socket readiness. A Windows thread pool
wait callback posts a wake packet to the shared I/O completion port. The
packet contains no task address. The dispatcher notifies waiting tasks when it receives a socket packet with key 0.
It consumes its own wake signals with key 1 without sending another notification.
Both directions share one Winsock event and one thread pool wait.
The first blocked transfer subscribes to read, write and close notifications.
It retries the operation after registration to catch readiness changes before the wait.
Connect subscribes before the first call because it can complete only once.
Each waiter saves notifications for the other direction before it rearms the wait.
The last waiter drains callbacks before closing the event.
Overlapped [named pipe operations](native-execution.md#native-channels) post
their I/O completions directly to the same port.

A pending socket or pipe operation parks its task. An idle dispatcher waits on the
completion queue. A call on the root stack drives the same queue until its
socket becomes ready. Socket waits use the remaining monotonic budget.
Task cancellation wakes the dispatcher. It does not need a periodic timer.
See [I/O lifetime](native-execution.md#io-lifetime) for cleanup and worker cancellation.

- [Completion queue](../../../../src/fpas/runtime/native/runtime/host/events.fpas)
- [Socket readiness and cancellation](../../../../src/fpas/runtime/native/runtime/host/network/wait.fpas)
- [Host adapter](../../../../src/fpas/runtime/native/runtime/host/adapter.fpas)

## Host operations

The host resource table owns descriptors and validates each guest token.
A [channel](../../std/net/sockets.md#sharing-a-socket-between-tasks) copies the owner's token. It cannot release the descriptor.
The slot tracks read and write borrows separately. Release marks the socket as closing and wakes pending tasks.
It waits for both borrows to end before closing the descriptor. A new owner receives a different token.
Accept borrows a listener and installs a separate stream token. Each
outstanding call owns its native buffers until completion. Cancellation drops
the registration and closes an acquired descriptor if the caller cannot
receive it. UDP sends one complete datagram. UDP receives one datagram and
publishes the retained bytes, the original sender, and a truncation flag.
Linux uses `MSG_TRUNC` to obtain the original length. Windows reads the whole
datagram to keep its sender available even when the caller requests a prefix.

[TCP requests](../../../../src/fpas/runtime/native/runtime/host/tcp.fpas) ·
[UDP requests](../../../../src/fpas/runtime/native/runtime/host/udp.fpas) ·
[Host signatures](../compiler/compiler-ir.md#tcp-imports) ·
[Resource slots](native-execution.md#native-resource-slots)

## Platform bindings

The OS validates numeric IPv4 and IPv6 addresses. The runtime binds sockets
in network byte order. Linux uses close-on-exec sockets and suppresses
`SIGPIPE` during writes. Windows initializes Winsock on the first request
and balances it when the host session closes.

[Shared socket bindings](../../../../src/fpas/runtime/native/runtime/host/network/sockets.fpas) ·
[TCP bindings](../../../../src/fpas/runtime/native/runtime/host/tcp/platform.fpas) ·
[Numeric addresses](../../../../src/fpas/runtime/native/runtime/host/network/addresses.fpas) ·
[Platform types and readiness values](../../../../src/fpas/runtime/native/runtime/host/network/abi.fpas)

## System resolver

HTTP and WebSocket connections bypass the system resolver for numeric IPv4 and IPv6 destinations.

The runtime calls `getaddrinfo` on an I/O worker with a private request snapshot.
The root stack waits on the completion queue. Tasks park until the deadline or a wake signal.
The adapter checks cancellation and expiry before it collects a reply.

If the caller stops waiting, the pool marks the lookup as abandoned under its lock.
The worker frees the address list, balances its Winsock reference and resets the slot.
If the worker already finished, the adapter resets the slot instead.
A native system call can continue after task cleanup. Host shutdown joins these workers.
The pool admits up to 32 simultaneous lookups, including abandoned calls.

The [resolver test](../../../../tests/native/net/resolver.fpas) adds a delay to a private runtime copy.
The [client](../../../../tests/native/net/resolver_client.fpas) checks the root deadline and task cancellation before that delay ends.
It also fills all 32 lookup slots and delays a file write. A timer and loopback TCP transfer must still finish.
After cancellation, the client verifies that a fresh lookup can use a released slot.

[Resolver implementation](../../../../src/fpas/runtime/native/runtime/host/dns.fpas) ·
[DNS host signature](../compiler/compiler-ir.md#dns-import)

