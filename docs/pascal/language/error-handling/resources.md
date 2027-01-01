# Resource ownership and cleanup

A resource type is a record with a `release procedure`, a host resource type, or
an aggregate containing one. Aggregates include records, enums, `option`,
`result`, arrays, and dictionaries with resource values. Every live resource
has a single owner.

## Defining and acquiring resources

```pascal fragment=declarations
type Guard = record
  public Id: int64;

  release procedure Release(Self: Guard);
  begin
    null;
  end procedure;
end record;

function Acquire(Id: int64): Guard;
begin
  return Guard(Id := Id);
end function;
```

- Acquire a resource in a statement list with `using const Name: Guard := Acquire(1);`.
- The initializer must yield fresh ownership (for example from a factory call,
  `try` on a resource-bearing `result`/`option`, or `array.Generate`).
- A failed initializer does not register cleanup for that binding.
- Newly owned temporaries can alternatively be returned directly by a factory,
  wrapped in an ownership-bearing `result`/`option`, or released with `discard`.

## Ownership and borrowing rules

- Passing a `using const` binding as an ordinary argument borrows it
  synchronously for the duration of the call. The caller retains ownership.
- You can pass an owned field of a scoped record or a borrowed parameter
  directly to a routine. For example, `File.ReadChunk(Pair.Read, 5)` borrows
  the reader from an [anonymous pipe](../../std/io/pipes.md#anonymous-streams).
  Bind a temporary record with `using const` before you borrow a field.
  You cannot copy, return, capture or move the field into another record.
- You can pass an array element directly to a routine, as in `File.ReadChunk(Readers[Index], 1)`.
  The array can be a scoped binding, a borrowed parameter or a field of either.
  The compiler checks the index at run time. The owner keeps the element during and after the call.
  Bind a temporary array with `using const` first.
  You cannot copy, return, capture or move the element or pass the owner as a `var` argument.
- The compiler rejects:
  - binding a resource to ordinary `const` or `var`
  - copying a live owner
  - storing resources in globals or dictionary keys
  - capturing a resource outside an [immediate anonymous callback](../functions/closures.md#callback-lifetimes)
  - passing a resource as a `var` parameter
  - returning a `using const` binding or borrowed resource out of its scope
- [`array.Generate(Count, Item)`](../types/arrays.md#array-factories) can produce an owned array.
  Bind it with `using const`. If `Item` fails, the runtime releases completed elements
  in reverse creation order. `array.GenerateParallel` requires non-owning elements.

## Transfer a successful result

To change the error type, match a call that returns a fresh `result` in a `case` statement.
Use one unguarded `Ok(const H: Handle)` pattern and end that arm with `return Ok(H);`.
The error arm receives only the error and can convert it to the caller's error type.

The original result owns the handle while the success arm borrows it for validation.
An early exit releases the handle. The final return removes it from the original result and transfers it to the new result.
You cannot transfer a named result, capture the handle in an escaping closure, or move it a second time.
Use `Ok(_)` when you only need the tag.

In an `ensures` clause, guard a field read with `not R.IsOk() or (R.Unwrap().Id = Expected)`.
Here `R` names the pending result. The read borrows the payload and leaves cleanup with the owner.
The [compiler tests](../../../../tests/fpas/compiler/conformance/language/ownedresults.fpas) check the transfer and cleanup paths.

## Scope-exit cleanup

- Successfully acquired `using const` bindings release in **reverse acquisition
  order** when their enclosing scope exits — on normal exit, `return`, `try`
  propagation, `break`, `continue`, runtime failure, or cancellation.
- Each `release procedure` runs once, even if private in its defining unit.
- Cleanup cannot be interrupted by cancellation. If a release fails while
  another failure is already in flight, the original failure stays primary and
  cleanup failures are recorded as related diagnostics.

The [cleanup example](../../../../tests/fpas/runtime/resource-cleanup.fpas) shows release order. See [error handling](README.md) for propagation.

## Observe cleanup order

Leaving the block releases the second owner first. Both releases finish before the final message.

```pascal run
program Cleanup;

uses Std.Console as Console;

type Guard = record
  public Name: string;

  release procedure Close(Self: Guard);
  begin
    Console.WriteLn(Self.Name);
  end procedure;
end record;

begin
  begin
    using const First: Guard := Guard(Name := 'outer');
    using const Second: Guard := Guard(Name := 'inner');
    Console.WriteLn('working');
  end;

  Console.WriteLn('done');
end;

end program;

```

```text stdout
working
inner
outer
done
```
