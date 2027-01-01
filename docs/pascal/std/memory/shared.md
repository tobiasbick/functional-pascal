# `Std.Memory.Shared`

Import as `uses Std.Memory.Shared as Shared;`.
This unit creates and opens bounded, user-scoped shared memory regions for single-writer, single-reader message transfer across processes.

## Operations

| Routine | Behavior |
| --- | --- |
| `CreateExclusive(Name, Capacity)` | Create a new region with payload size `Capacity`, initialize the header, and map it |
| `OpenExisting(Name)` | Open an existing region and validate its mapped size, magic, version, flags, and initialization state |
| `Unlink(Name)` | Remove the region name on Linux; no-op returning `Ok(true)` on Windows |
| `Region.Capacity()` | Return the verified payload capacity in bytes |
| `Region.Name()` | Return the region name used to create or open `Region` |
| `Region.WriteMessage(Payload, TimeoutMs)` | Claim the writer turn, publish `Payload`, and return its sequence number |
| `Region.ReadMessage(TimeoutMs)` | Claim the reader turn, copy the published bytes, and release the turn |
| `Region.CloseChannel()` | Store the closed state with release ordering so waiting peers observe `SharedError.Closed` |
| `Region.Retire()` | Close the generation atomically and return the previous turn to the winning peer |

Bind each `Region` with `using const`.
All native addresses and OS handles stay private.

## Fixed header layout

Each region begins with a 64-byte aligned header followed by `Capacity` payload bytes.
The shared layout contains no managed references and no process-local pointers.

| Offset | Field | Type | Value |
| --- | --- | --- | --- |
| `0` | `Magic` | `uint32` | `$53484D46` (`'FSHM'` in little-endian) |
| `4` | `Version` | `uint32` | `1` |
| `8` | `InitState` | `uint32` | `0` initializing, `1` ready |
| `12` | `TurnState` | `uint32` | `0` empty, `1` writing, `2` ready, `3` reading, `4` closed |
| `16` | `Capacity` | `uint64` | Payload capacity in bytes (`1..1073741824`) |
| `24` | `PayloadLength` | `uint64` | Length of the published message (`0..Capacity`) |
| `32` | `Sequence` | `uint64` | Monotonic sequence number of the last published message |
| `40` | `WriterPid` | `uint32` | OS process ID of the creator or last writer |
| `44` | `Flags` | `uint32` | Reserved; must be `0` |
| `48..63` | Reserved | bytes | Zeroed |
| `64..` | Payload | bytes | Message payload bytes |

`OpenExisting` checks the actual mapped size against `64` bytes before reading the header.
It then checks `Magic`, `Version`, `InitState`, `Flags`, `Capacity`, and `MappedBytes >= 64 + Capacity`.
If validation fails, `OpenExisting` unmaps the view and closes the handle before returning the error.

## Names and errors

Region names must contain 1 to 64 ASCII bytes from letters, digits, `_`, `-`, and `.`.
Names cannot start with `.`.
Path separators, colons, spaces, NUL bytes, and non-ASCII text fail with `SharedError.InvalidName`.

`SharedError` defines `InvalidName`, `InvalidCapacity`, `AlreadyExists`, `NotFound`, `AccessDenied`, `SizeMismatch`, `CorruptHeader`, `UnsupportedVersion(Version)`, `Initializing`, `MessageTooLarge`, `TimedOut`, `Closed`, `Busy`, and `Other(Code)`.

## Memory ordering and turn ownership

Cross-process synchronization uses `Runtime.Memory` atomic operations (`LOCK CMPXCHG`, `MFENCE`, and acquire-release loads and stores) directly on aligned header words.
`Std.Execution.Atomics` covers heap-allocated intra-process cells and does not apply to mapped regions.

1. `CreateExclusive` writes all header fields with `InitState = 0`, executes `AtomicFence`, and publishes `InitState = 1` with a release store.
2. `OpenExisting` reads header fields with acquire loads so a peer that observes `InitState = 1` also observes every initialized field.
3. `WriteMessage` transitions `TurnState` from `0` to `1` with `AtomicCompareExchangeU32`, copies the payload, writes `PayloadLength`, `Sequence`, and `WriterPid`, and transitions `1` to `2` with `AtomicCompareExchangeU32`.
4. `ReadMessage` transitions `TurnState` from `2` to `3`, checks `PayloadLength <= Capacity`, copies the payload out, and transitions `3` to `0` with `AtomicCompareExchangeU32`.
5. `CloseChannel` stores `TurnState = 4` with a release store. Finishing a write or read uses compare-exchange so it does not overwrite `TurnState = 4`.

Each wait uses a short `CpuPause` spin (16 iterations) followed by a 1 ms `Std.Execution.Timers.Sleep` backoff.
`TimeoutMs = 0` performs one non-blocking attempt and returns `SharedError.TimedOut` immediately when the turn is unavailable.

This protocol targets one writer and one reader per region.
For bidirectional request-response messaging, open two regions: one for requests and one for responses.
A peer that crashes while holding state `1` or `3` leaves the turn occupied; the other peer observes `SharedError.TimedOut` after its deadline.

## Replace a generation

A timeout cannot prove process exit. Neither host verifies peer death. A slow peer keeps its turn until completion or explicit closure.
Use `CloseChannel` for ordinary shutdown. For recovery, use a unique region name for each generation.

1. After confirmed exit or an explicit decision to abandon the session, either peer can call `Retire()`.
   Only the caller that changes the turn to closed can initiate replacement. Other callers get `SharedError.Closed`.
2. Interpret the returned `Retirement` before deciding whether to resend a message.
3. Call `CreateExclusive` with a fresh name. Tell the peer the name and capacity through the application control channel.
4. The peer calls `OpenExisting`, checks the capacity and acknowledges the exact name before application traffic resumes.
   The acknowledgement can be the first message when the peer is the writer.
5. After local operations finish, release the old views. Remove the old name with `Unlink` on POSIX hosts.
   If the replacement fails, retire that generation too. If the coordinator exits before announcing a replacement, use an external supervisor to agree on a fresh name.

| Retirement | Meaning |
| --- | --- |
| `Empty` | No message was in flight at closure. |
| `Unpublished` | The writer held the turn. Discard its bytes. |
| `Unread` | The writer published a message that no reader claimed. |
| `DeliveryUncertain` | The reader held the turn and may have copied the message. Reconcile delivery before replay. |

Closure is permanent. A late writer cannot publish into the old channel or change the new one.
Reuse of the old name can confuse a delayed opener. A sequence number identifies a message only within its generation.

## Platform lifecycle

| Aspect | Windows | Linux |
| --- | --- | --- |
| Native object name | `Local\fpas-shm-<Name>` | `/fpas-shm-<uid>-<Name>` |
| Scope and permissions | Current session/user via `Local\` | Current UID via `getuid()` and mode `0600` |
| Who can open | Processes in the session with access to the mapping | Processes with read and write access whose real UID matches the owner |
| Exclusive create | `CreateFileMappingW` with `ERROR_ALREADY_EXISTS` closed and rejected | `shm_open(O_RDWR \| O_CREAT \| O_EXCL, 0600)` |
| Mapped size check | `VirtualQuery` (`MEMORY_BASIC_INFORMATION.RegionSize`) | `fstat` (`st_uid == getuid()`, `st_size >= 64`) |
| Who removes the name | Kernel deletes the object automatically when the last handle closes | Caller calls `Unlink(Name)` (`shm_unlink`) |
| Survival after owner exit | Existing handles keep the mapping alive until all processes close them | Existing mappings stay valid even after `Unlink` or creator exit |
| `release procedure Close` | `UnmapViewOfFile`, then `CloseHandle` | `munmap`, then `close(fd)` |

`Close` unmaps the view and closes the host handle. It does not call `Unlink`.
`OpenExisting` returns `SharedError.AccessDenied` if the host denies access or the Linux owner check fails.

## Example

```pascal
program SharedEcho;

uses Std.Memory.Shared as Shared;
uses Std.Test.Assert as Assert;

begin
  const RegionName: string := 'echo-example';
  using const Writer: Shared.Region := Shared.CreateExclusive(RegionName, 64).Unwrap();
  using const Reader: Shared.Region := Shared.OpenExisting(RegionName).Unwrap();

  const Seq: uint64 := Writer.WriteMessage([1, 2, 3, 4], 1000).Unwrap();
  Assert.Equal(cast 1 as uint64, Seq);
  Assert.Equal([cast 1 as uint8, 2, 3, 4], Reader.ReadMessage(1000).Unwrap());
  discard Shared.Unlink(RegionName).Unwrap();
end;

end program;

```

## Sources and tests

- Public unit: [shared.fpas](../../../../src/fpas/std/memory/shared.fpas)
- Layout and validation: [shared/layout.fpas](../../../../src/fpas/std/memory/shared/layout.fpas)
- Host implementation: [shared/host.fpas](../../../../src/fpas/std/memory/shared/host.fpas)
- Native tests: [shared.fpas](../../../../tests/native/memory/shared.fpas)
- [Recovery tests](../../../../tests/native/memory/recovery.fpas) and [peer process](../../../../tests/native/memory/recoveryprobe.fpas)
