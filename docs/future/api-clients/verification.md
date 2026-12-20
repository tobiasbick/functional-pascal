# Verification checklist for API client prerequisites

## Before implementation

- [ ] Compare the proposed unit with the current exports and handbook.
- [ ] Record the protocol revision, supported features, limits and failure cases.
- [ ] Define ownership for buffers, callbacks, tasks, sessions and native handles.
- [ ] Identify missing native operations. Keep portable protocol logic in FPAS.
- [ ] Record public names and dependency direction in the namespace policy when approved.

## Automated checks

- [ ] Write FPAS tests in `tests/fpas/`. Put native integration cases in `tests/native/`.
- [ ] Use local peers, synthetic credentials, independent byte fixtures and ephemeral ports.
- [ ] Split short inputs at every byte. Vary chunk sizes for large inputs.
- [ ] Check empty input, exact limits, one byte over each limit, truncation and overflow.
- [ ] Exercise consumer stop, cancellation, timeout, transport failure and normal shutdown.
- [ ] Count open handles and outstanding tasks before and after repeated failures.
- [ ] Compare peak memory at two input sizes with fixed queues and record limits.
      Streaming memory must stay within the documented buffer budget as input grows.
- [ ] Check that diagnostics omit credentials, signature keys and private payloads.
- [ ] Run without a provider account, external service or paid request.

## Publication

- [ ] Update exports, source comments, contracts, handbook pages and source links.
- [ ] Check formatting and the workspace. Run focused tests and quick verification after each change.
- [ ] Run full verification on native Windows and Linux before closing a phase.
      On WSL, use Linux build tools and a checkout on the distribution's Linux filesystem.
- [ ] Test a small consumer outside the checkout with the published SDK.
- [ ] Record commands, target, results, resource measurements and unresolved cases in the phase document.
- [ ] Update the plan index. Keep a phase open if required evidence is missing.
