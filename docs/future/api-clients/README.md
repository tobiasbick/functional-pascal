# API clients and real-time media

## Phase 7. Media and alternate transports

Keep audio, WebRTC and SIP separate from the [WebSocket client](../../pascal/std/net/websocket.md).
Review platform capabilities and ownership before selecting public names.
Follow the [namespace policy](../../specs/std-namespaces.md).

Use the [audio output plan](../game/audio/README.md) for local playback and mixing.
Capture, network timing and codec negotiation remain separate work here.

| Work item | Required work | Acceptance |
| --- | --- | --- |
| Audio | Capture, playback, device selection, PCM layouts, resampling, codec negotiation and bounded queues | Loop back a known signal and measure delay, drift and dropped frames |
| WebRTC | Session descriptions, ICE, STUN, TURN, DTLS-SRTP, RTP, RTCP, audio and data channels | Exchange audio and ordered messages with an independent peer over direct and relayed paths |
| SIP | Separate hosted call control from a native endpoint. Specify signaling, dialogs, TLS, media negotiation and termination | Exercise accepted, refused, cancelled and terminated calls against a local test peer |

First inventory native APIs, codec availability and dependencies on Windows and Linux.
Record the source, version, license and purpose of each proposed external component.
Obtain approval before adding any third-party DLL.
Write a separate implementation and interoperability plan for each selected stack before coding it.

Use synthetic audio for automated tests. Test loss, jitter, device removal,
permission denial, renegotiation and cleanup. Record native device checks separately.
Do not count hosted call control as evidence of native SIP or WebRTC support.

Use the [verification checklist](verification.md) for each transport.
Keep each item open until interoperability tests pass on the target platforms.
Record remaining platform gaps here.

## Separate proposals

Use [Std.Ai.OpenAi](../../pascal/std/ai/openai.md) for the shared text, tool and embedding protocol.
Plan the provider SDK and its OpenAPI generator separately. Keep provider-specific policy outside the standard library.
Automatic JSON Schema generation requires reflection support for type kinds, generic arguments, enum variants, defaults and nullability.
