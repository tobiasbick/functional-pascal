# Phase 7. Cryptography and system providers

Extend [hashing](../../pascal/std/crypto/hash.md), [HMAC](../../pascal/std/crypto/hmac.md) and
[system randomness](../../pascal/std/crypto/random.md) with reviewed provider operations.
Reuse [owned handles](01-resources.md) and [bounded input](03-streams.md).
Keep [TLS](../../pascal/std/net/tls.md) responsible for transport sessions.

## 7.1. Select the provider boundary

1. List target workloads for authenticated file data, signed artifacts, derived keys and password verification.
   Define the data format, key owner, required interoperability and failure behavior for each workload.
2. Inventory available system providers on both native hosts. Record supported operations, provider versions, key storage, disposal behavior and deployment requirements.
   Verify each capability with a small independent fixture before selecting it.
3. Review candidate algorithms, parameters and formats against the applicable published specifications and provider guidance during implementation.
   Record reviewer, reference versions and the exact supported profile before exporting an API.
4. Use established provider implementations. If a capability needs a new third-party DLL, request explicit approval with source, version, license and purpose.
   Report an unavailable capability where no approved provider exists.
5. Keep provider dispatch private. Expose operation-specific errors for unsupported features, invalid input, rejected authentication and provider failure.
   Never substitute another algorithm when a requested profile is unavailable.

## 7.2. Define keys and operations

| Increment | Caller contract | Verification |
| --- | --- | --- |
| Key handles | Generate, import, borrow and dispose keys with explicit allowed uses. Make export a separate capability. | Wrong use, closed handle, failed import and release on each exit |
| Incremental digest | Process bounded byte chunks and finalize once. Reuse the existing digest format. | Compare file, memory and fragmented input against published vectors |
| Authenticated encryption | Keep algorithm, nonce policy, associated data, ciphertext and tag explicit. Release plaintext only after successful verification. | Independent vectors, empty input, changed associated data and rejected tags |
| Digital signatures | Separate private signing handles from public verification keys. Define one encoding per supported profile. | Cross-provider verification, changed message, malformed encoding and wrong key type |
| Key derivation | Distinguish application key derivation from password verification. Check purpose, context and output size. | Published vectors, distinct contexts, size limits and unavailable profiles |
| Password hashing | Store a versioned verifier with parameters. Validate resource limits before provider work. Expose a policy check for renewal. | Match, mismatch, invalid verifier, excessive cost and renewal decision |

## 7.3. Control data lifetime and publication

- Define nonce ownership and behavior across restart, concurrent calls and key replacement before enabling encryption.
  Keep large authenticated message formats separate from ordinary chunked I/O.
- Inventory temporary copies across FPAS values and native calls. Document which buffers can be cleared and which remain outside library control.
  Keep secrets out of printable representations, exceptions, logs, traces and test recordings.
- Use synthetic test keys. Exercise provider initialization failure, cancellation, concurrent disposal and interrupted output.
  Check that failed verification leaves no published destination.

## Acceptance

- Publish a capability matrix with provider identity, operation, profile, target and verified fixture set.
  Distinguish unavailable, untested and verified entries.
- Require independent review of the public contract and provider bindings before release.
  Record open questions without claiming an audit or certification.
- Confirm successful interoperability for every advertised profile. Run negative cases through the same public APIs.
  Verify that errors and diagnostic output contain no key or password bytes.

[Roadmap](README.md) · [Verification](verification.md)
