# `Std.Test.Property`

`Std.Test.Property` runs deterministic property-based tests with bounded random
choices, automatic shrinking, replayable JSON recordings, and fresh-process
confirmation. Import it with `uses Std.Test.Property as Property;`.

Use [`Std.Test`](../test.md) to discover tests and
[`Std.Test.Assert`](assert.md) for assertion failures.

## Public types

| Type | Description |
| --- | --- |
| `Choice` | Recorded bounded draw with `Low`, `High`, `Value`, and `GroupId`. |
| `Config` | Run limits: `RootSeed`, `Cases`, `MaxRejects`, `MaxChoices`, `MaxDepth`, `MaxLength`, `MaxShrinkSteps`, `GeneratorId`, and `GeneratorVersion`. |
| `ChoiceError` | Error variants: `BudgetExceeded`, `DepthExceeded`, `InvalidRange`, `Truncated`, `ExtraChoices`, and `IncompatibleChoice`. |
| `Source` | Live or replay choice stream for one property execution. |
| `ScheduleDecision` | Optional deterministic scheduler record with `Step`, `MonotonicNs`, `CandidateIds`, `ChosenId`, and `Reason`. |
| `Recording` | Complete version-1 snapshot of one failing case and its choices. |
| `RecordError` | Encoding or validation error: `TooLarge`, `InvalidJson`, `UnsupportedVersion`, `MissingField`, `InvalidField`, `InvalidChoice`, and `WriteFailed`. |
| `Confirmation` | Fresh-process replay outcome: `Confirmed`, `Inconsistent`, or `RuntimeFault`. |
| `Verdict` | Property result: `Pass`, `Reject(Reason)`, or `Fail(Label, Detail)`. |
| `RunStatus` | Final run status: `Passed`, `Failed`, or `Inconclusive`. |
| `RunReport` | Summary containing status, counts, failing seed, original and reduced recordings, shrink statistics, and replay failure. |

`DefaultMaxJsonBytes` sets the default JSON size limit to `262144` bytes (256 KiB).

## Public routines

| Area | Routines |
| --- | --- |
| Configuration and seeds | `DefaultConfig`, `DeriveCaseSeed` |
| Choice sources | `NewLiveSource`, `NewReplaySource`, `RecordedChoices`, `ChoiceCount`, `FinishReplay` |
| Primitive generators | `NextUInt64`, `NextInt64`, `NextBool`, `NextChoiceIndex`, `NextBytes`, `NextScalar`, `NextString`, `NextAsciiString` |
| Groups and depth | `BeginGroup`, `EndGroup`, `EnterDepth`, `LeaveDepth` |
| Generic combinators | `NextOption`, `NextArray` |
| Execution and replay | `Run`, `Replay`, `ReplayWithConfig`, `ReplayCases`, `AssertPassed` |
| Recordings | `ToJson`, `FromJson` |
| Child confirmation | `FormatResultMarker`, `ConfirmInFreshProcess` |

## Seed derivation

`DeriveCaseSeed` computes a SHA-256 digest over these little-endian fields:

1. `GeneratorVersion` (`uint32`, 4 bytes)
2. `RootSeed` (`uint64`, 8 bytes)
3. UTF-8 byte length of `TestName` (`uint32`, 4 bytes)
4. UTF-8 bytes of `TestName`
5. `CaseIndex` (`uint64`, 8 bytes)

It returns the first 8 digest bytes as a little-endian `uint64`. Equal inputs
produce the same seed on Windows and Linux regardless of worker count or
discovery order.

## Choice generation

`NextUInt64` samples inclusively from `[Low, High]`, including the full
`0..18446744073709551615` range.

`NextInt64` handles the full signed `int64` range without overflow. For
mixed-sign intervals, it draws a sign bit and a magnitude so shrinking moves
values toward zero.

`NextScalar` excludes UTF-16 surrogates (`$D800..$DFFF`). `NextString` encodes
valid scalars as UTF-8. `NextAsciiString` draws printable ASCII codes `32..126`.

`NextBytes`, `NextString`, `NextAsciiString`, `NextOption`, and `NextArray`
wrap their choices in shrinkable groups. Length limits clamp to
`Config.MaxLength`.

In replay mode, `Source` never reads the pseudorandom generator. Every draw must
match the saved `Low` and `High` bounds. `FinishReplay` fails with
`ExtraChoices` if unconsumed choices remain.

## Shrinking

When `Run` observes `Verdict.Fail(Label, Detail)`, it reduces the recorded
choice stream without mutating the original recording.

Shrinking enforces strict progress using `(Choices.Length(), ValueComplexity)`:

- `ValueComplexity` sums each choice's distance from `0` (when `Low = 0`) or
  `Low`.
- A candidate replaces the best stream only when `Check` replays cleanly,
  consumes all choices, and returns `Verdict.Fail` with the exact same `Label`.

Each pass repeats while progress occurs within `Config.MaxShrinkSteps`:

1. Remove spans sharing a non-negative `GroupId`, largest spans first.
2. Remove binary-chunk slices from half the stream length down to `1`.
3. Shorten length prefixes together with their trailing elements.
4. Binary-search scalar choice values toward `0` or `Low`.

When the step budget runs out, `RunReport.ShrinkExhausted` is `true` and
`RunReport.Reduced` holds the smallest confirmed stream.

## Replay JSON format

`ToJson` and `FromJson` use format version `1` and reject payloads larger than
`MaxBytes` UTF-8 bytes.

```json
{
  "formatVersion": 1,
  "generatorId": "fpas.property",
  "generatorVersion": 1,
  "testName": "AdditionCommutes",
  "rootSeed": "1",
  "caseIndex": 0,
  "caseSeed": "1234567890123456789",
  "failureLabel": "mismatch",
  "choices": [
    {
      "low": "0",
      "high": "100",
      "value": "42",
      "groupId": -1
    }
  ],
  "schedule": []
}
```

Unsigned 64-bit fields (`rootSeed`, `caseSeed`, `low`, `high`, `value`, and
`monotonicNs`) use base-10 decimal strings. This preserves all 64 bits across
JSON parsers.

`FromJson` validates `formatVersion`, required fields, ASCII decimal digits for
`uint64` strings, non-negative `caseIndex` and `schedule.step`, and
`low <= value <= high` for every choice. The `schedule` field is optional and
defaults to `[]`.

## Fresh-process confirmation

`ConfirmInFreshProcess` serializes a `Recording` to a scoped temporary file,
spawns the target executable with `EnvVarName` set to that file path, and
waits up to `TimeoutMs` milliseconds. The temporary directory is deleted on
every return path.

The child must write a result marker line:

```text
FPAS_PROPERTY_RESULT=<status>|<label>|<detail>
```

Use `FormatResultMarker(Status, Label, Detail)` to produce the line. It
escapes `\`, `|`, LF, and CR so fields remain single-line and unambiguous.

- If the child exits with a nonzero code or a signal, confirmation returns `RuntimeFault` even after a valid marker.
- If the child exits successfully and the last valid marker has status `fail` and matches `Rec.FailureLabel`,
  confirmation returns `Confirmed(FailureLabel, Detail)`.
- If a valid marker reports a different status or label, confirmation returns
  `Inconsistent`.
- If the child fails to start, times out, or emits no valid marker,
  confirmation returns `RuntimeFault`.

## Replay in `@Test.Theory`

Pass saved recordings to `ReplayCases` inside a `@Test.Theory` provider to run
each regression recording as an independent test case:

```text
@Test.Theory('Saved regressions')
function Regressions(): array of Test.TestCase;
begin
  return Property.ReplayCases('case', LoadRecordings(), CheckProperty);
end function;
```

## Example

This program runs a property check and prints its pass status and case count.

```pascal run
program PropertyDemo;

uses Std.Console as Console;
uses Std.Test.Property as Property;

function CheckNonNegativeSquare(var Src: Property.Source): Property.Verdict;
begin
  case Property.NextInt64(var Src, -100, 100) of
    when Error(_):
      return Property.Verdict.Reject('choice error');
    when Ok(const Value: int64):
      if Value * Value >= 0 then
        return Property.Verdict.Pass;
      end if;

      return Property.Verdict.Fail('negative-square', 'square was negative');
  end case;
end function;

begin
  const Settings: Property.Config := Property.DefaultConfig() with
    RootSeed := 42;
    Cases := 25;
  end with;
  const Report: Property.RunReport := Property.Run(
    'NonNegativeSquare',
    Settings,
    CheckNonNegativeSquare
  );
  if Report.Status = Property.RunStatus.Passed then
    Console.WriteLn($'passed={Report.PassedCases}');
  else
    Console.WriteLn('failed');
  end if;
end;

end program;

```

```text stdout
passed=25
```

## Sources

- [Std.Test.Property](../../../../src/fpas/std/test/property.fpas)
- [Std.Test.Property.Choices](../../../../src/fpas/std/test/property/choices.fpas)
- [Std.Test.Property.Shrink](../../../../src/fpas/std/test/property/shrink.fpas)
- [Std.Test.Property.Record](../../../../src/fpas/std/test/property/record.fpas)
- [Std.Test.Property.Process](../../../../src/fpas/std/test/property/process.fpas)
- [Property tests](../../../../tests/fpas/std/testing/property.fpas)
- [Shrink tests](../../../../tests/fpas/std/testing/shrink.fpas)
- [Replay tests](../../../../tests/fpas/std/testing/replay.fpas)
- [Child process and cross-worker replay tests](../../../../tests/native/testing/testing.fpas)
