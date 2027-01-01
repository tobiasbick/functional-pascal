# `Std.Interop.C`

C types, C memory layout, and C memory blocks for
[C imports](../language/functions/c-imports.md). Import the unit as
`uses Std.Interop.C as C;`.

## Target types

Use `int32` for C `int` and `uint32` for C `unsigned int`. Use `int16` and
`int64` for `short` and `long long`. These widths are the same on all supported
targets. The unit declares the other C integer types as `distinct` types:

| Type | C type | Windows x86-64 | Linux x86-64 | wasm32 checks |
| --- | --- | --- | --- | --- |
| `C.Char` | `char` | `int8` | `int8` | `int8` |
| `C.Long` | `long` | `int32` | `int64` | `int32` |
| `C.ULong` | `unsigned long` | `uint32` | `uint64` | `uint32` |
| `C.WChar` | `wchar_t` | `uint16` | `int32` | `int32` |
| `C.Size` | `size_t` | `uint64` | `uint64` | `uint32` |
| `C.PtrDiff` | `ptrdiff_t` | `int64` | `int64` | `int32` |

Each type has a pair of checked conversions, such as
`C.ToLong(Value: int64): C.Long` and `C.FromLong(Value: C.Long): int64`.
A value outside the target range fails `requires`. `C.ToULong` and
`C.ToSize` take a non-negative `int64`. Code that converts only through these
routines compiles on every target.

`C.Untyped` is an `opaque` type for C `void`. `cpointer of C.Untyped` is the
`void *` form.

`C.WString` is `distinct string`. Wrap text with `cast Text as C.WString` to
pass or return NUL-terminated UTF-16 text on Windows C imports.

## Raw floats

FPAS `float32` and `float64` values are finite. Use `C.Float32Bits`
(`distinct uint32`) and `C.Float64Bits` (`distinct uint64`) to carry any IEEE
754 bit pattern, including NaN and infinity, across C calls and `@C.Layout`
fields. C imports pass and return them in floating-point registers.

| Routine | Behavior |
| --- | --- |
| `C.ToFloat32(Value: C.Float32Bits): option of [float32]` | Return `None` for NaN or infinity, otherwise `Some(Value)` |
| `C.FromFloat32(Value: float32): C.Float32Bits` | Return the IEEE 754 binary32 bits of `Value` |
| `C.ToFloat64(Value: C.Float64Bits): option of [float64]` | Return `None` for NaN or infinity, otherwise `Some(Value)` |
| `C.FromFloat64(Value: float64): C.Float64Bits` | Return the IEEE 754 binary64 bits of `Value` |
| `C.NaN64(): C.Float64Bits` | Return a quiet IEEE 754 binary64 NaN |
| `C.Infinity64(Negative: boolean): C.Float64Bits` | Return positive or negative binary64 infinity |

## Saved error codes

Apply `@C.SaveError` to a C import that sets `errno` on Linux or `GetLastError`
on Windows. Call `C.LastError(): int32` to read the saved code of the most
recent `@C.SaveError` call on the current thread. Bindings without
`@C.SaveError` leave the saved code unchanged.

## C-compatible types

A C-compatible type has a defined C layout:

| FPAS type | C type | Size and alignment |
| --- | --- | --- |
| `int8` to `int64`, `uint8` to `uint64` | `int8_t` to `uint64_t` | Width of the type |
| `float32`, `float64` | `float`, `double` | 4 and 8 |
| `C.Float32Bits`, `C.Float64Bits` | Raw IEEE 754 `float`, `double` | 4 and 8 |
| `boolean` | `_Bool` | 1 |
| The target types | See [target types](#target-types) | Target-dependent |
| `cpointer of T`, `option of [cpointer of T]` | `T *` | 8 |
| `array of T length N` with a C-compatible `T` | `T[N]` | `N` times the size of `T`, alignment of `T` |
| Record with `@C.Layout` | `struct` | See [C layout records](../language/types/records.md#c-layout-records) |
| Union with `@C.Layout` | `union` | See [C unions](../language/types/records.md#c-unions) |
| Fieldless enum with `@C.Enum` | `enum` | 4 |

`cpointer of T` accepts any C-compatible `T` and any `opaque` type. See
[fixed arrays](../language/types/arrays.md#fixed-arrays) for
`array of T length N`.

## Annotations

| Annotation | Target | C equivalent |
| --- | --- | --- |
| `@C.Layout` | Record or [union](../language/types/records.md#c-unions) | `struct` or `union` |
| `@C.Packed(N)` | C layout record or union | `#pragma pack(N)` |
| `@C.Align(N)` | C layout record, union, or one of their members | `alignas(N)`: request explicit alignment |
| `@C.Bits(Width)` | Integer, `boolean`, or C enum field of a C layout record | Store the field in `Width` bits of the record |
| `@C.Enum` | Fieldless enum | `enum` |
| `@C.SaveError` | C import | Save `errno` or `GetLastError` immediately after the call |

`@C.Packed` accepts 1, 2, 4, 8, and 16. `@C.Align` accepts powers of two
from 1 to 4096. A C enum variant has its backing value as its C value.
Each backing value must fit in `int32`.

For a packed record or union, System V AMD64 caps member alignment even
when a member has `@C.Align`. On Microsoft x64, `@C.Align` on a member can
raise its alignment above the packing limit.

```pascal fragment=declarations
uses Std.Interop.C as C;

@C.Layout
@C.Packed(1)
type Header = record
  Kind: uint8;
  Length: uint32;
end record;

@C.Enum
type Flush = enum
  NoFlush = 0;
  Sync = 2;
  Finish = 4;
end enum;
```

## Blocks

`C.Block of [T]` owns zeroed C memory for `Count` elements of a C-compatible `T`.
The memory has the C alignment of `T`. The block is a resource. Bind it with
`using const`, and release it after C stops using its address.

| Routine | Behavior |
| --- | --- |
| `C.Allocate(Count: int64): C.Block of [T]` | Allocate `Count` zeroed elements. `Count` must be positive |
| `Block.Count(): int64` | Return the element count |
| `Block.ElementSize(): int64` | Return the C `sizeof` of `T` |
| `Block.Address(): cpointer of T` | Return the address of element 0 |
| `Block.Load(Index: int64): T` | Copy one element into FPAS. `Index` must be in the block |
| `Block.Store(Index: int64; Value: T)` | Copy one FPAS value to the element. `Index` must be in the block |
| `Block.Text(): string` | Copy UTF-8 text from a `C.Block of [C.Char]` up to the first NUL. Fails with `FP5206` without NUL or on invalid UTF-8 |
| `C.TextBlock(Text: string): C.Block of [C.Char]` | Allocate a writable `C.Block of [C.Char]` with the UTF-8 bytes of `Text` and a terminating NUL |
| `C.AllocateTrailing(Count: int64): C.Block of [T]` | Allocate one zero-initialized C-layout record with space for `Count` elements of its flexible array member |

`Load` and `Store` convert between the FPAS value and the C bytes. A `_Bool`
byte other than 0 or 1 fails with `FP5206`. An enum value without a variant
fails with `FP5206`. A null plain `cpointer` field fails with `FP5206`.
`C.Allocate` panics when the system cannot reserve the memory.

## Copy a byte range

`C.CopyBytes(Pointer, Bytes)` copies exactly `Bytes` bytes from a `cpointer of uint8` into a new packed `array of uint8`.
The copy preserves embedded zeros and arbitrary binary data. A zero count returns an empty array.
The source owner can release or change the original bytes after the call.

Pass a nonnegative `int64` count. Keep the pointer valid and the entire range readable during the call.
The runtime rejects null addresses and address overflow. It cannot determine the size or lifetime of an external allocation.
Use the [mapping API](io/fs/mapping.md) to check offsets and lengths within a file view.

## C string fields

Use `cpointer of C.Char` for a `const char *` field in a `@C.Layout` record.
Use `option of [cpointer of C.Char]` for a field that can be null. `None` writes a C
`NULL` pointer. `Some(Block.Address())` writes the address of the block.

Reject embedded NUL characters with `#0 in Text` before creating the block.
C reads a string field up to the first NUL byte.

Use `using const` with `C.TextBlock(Text)` to own the NUL-terminated UTF-8
buffer. Store `Block.Address()` in the field. Keep the block alive until C
finishes reading the text. If C retains the pointer, clear it or close its
owner before the block goes out of scope. If C also retains the record
address, keep the record's `C.Block` alive for that period.

The test library copies the field pointers from the record. The
[FPAS test client](../../../tests/native/ffi/text_fields.fpas) releases the
record block after that call and reads the text in later calls. It clears the
retained pointers before the text blocks go out of scope. See the
[C test library](../../../tests/bootstrap/foreign/fpas-ffi-values.c).

## Raw operations

Raw operations require a live address and a range that fits the allocation. The caller checks the lifetime and alignment.
Only `external` bindings require a `library` declaration.

| Routine | Behavior |
| --- | --- |
| `C.Load(Pointer: cpointer of T): T` | Copy the value at the address into FPAS |
| `C.Store(Pointer: cpointer of T; Value: T)` | Copy an FPAS value to the address |
| `C.Offset(Pointer: cpointer of T; Count: int64): cpointer of T` | Move the address by `Count` elements of `T` |
| `C.Element(Pointer: cpointer of array of T length N; Index: int64): cpointer of T` | Return the address of an element of a fixed or flexible C array |
| `C.SizeOf(Type): int64` | Return the C byte size of a C-compatible type at compile time |
| `C.Erase(Pointer: cpointer of T): cpointer of C.Untyped` | Convert to the `void *` form |
| `C.Assume(Pointer: cpointer of C.Untyped): cpointer of T` | Convert from the `void *` form to the expected pointer type |
| `C.CopyText(Text: cpointer of C.Char): string` | Copy NUL-terminated UTF-8 text. Invalid UTF-8 fails with `FP5206` |
| [`C.CopyBytes(Pointer, Bytes)`](#copy-a-byte-range) | Copy binary data into an independent byte array |
| `C.CopyTextBytes(Text: cpointer of C.Char; Bytes: int64): string` | Copy `Bytes` bytes of UTF-8 text, including embedded NUL. Invalid UTF-8 fails with `FP5206` |
| `C.CopyWideText(Text: cpointer of C.WChar): string` | Copy NUL-terminated wide text and convert it to UTF-8. Invalid encoding fails with `FP5206` |

Each routine infers `T` from its arguments or from the expected result type.
A field access such as `PacketAddress.Payload` on a pointer to a C-layout
record returns the address of that field. A flexible array member is a
zero-length array at the end of the record. Use its address with `C.Element`
and check the index against the number of elements allocated by the caller.
A bit-field has no field address. `C.Load` and `C.Store` copy bit-fields as
part of the record. A bit-field value that cannot fit in its width fails
with `FP5206` when written to C memory.

## Callbacks and context

Use `C.Callback(Routine)` with an expected
[C function pointer type](../language/functions/c-imports.md#function-pointers).
Pass a named top-level routine or static record method of that signature.
The address stays stable for the life of the executable.

C supplies the parameters in its platform calling convention. The adapter
copies text into FPAS and copies `var` parameters in and out. Supply distinct
writable storage for each `var` parameter. A callback that returns text must
return a typed C pointer and keep the storage alive while C uses it.

C can call the pointer on a managed thread while that thread is inside a
C call. The callback can call another C routine, including one that calls
back into FPAS. A call from any other thread or outside a C call fails with
`FP5206`. A callback runs to completion on the C stack. A suspension attempt
or a panic stops the program.

Use `C.Pin(Value)` to retain a non-owning value, such as a closure or a record.
Bind the returned `C.Pinned of [T]` with `using const`. Pass `Pin.Handle()` to
C as a `cpointer of C.Untyped`. The handle identifies the pin for as long
as the resource is alive. In the callback, use `C.Recall(Handle)` with the
expected type `T`. An expired handle or a type mismatch fails with `FP5206`.

## Example

The program calls the stream library of the [test libraries](#test-libraries).
The library copies bytes from an input buffer to an output buffer. Mode 1
changes lowercase ASCII letters to uppercase. The C declarations follow:

```c
typedef struct ffi_stream {
    const uint8_t *next_in;
    uint32_t avail_in;
    unsigned long total_in;
    uint8_t *next_out;
    uint32_t avail_out;
    unsigned long total_out;
    const char *message;
    struct ffi_stream_state *state;
    uint8_t tag[3];
    int32_t mode;
} ffi_stream;

enum ffi_flush { FFI_PARTIAL = 0, FFI_FINISH = 1 };

int32_t ffi_stream_init(ffi_stream *stream, int32_t mode, size_t size);
int32_t ffi_stream_run(ffi_stream *stream, enum ffi_flush flush);
int32_t ffi_stream_end(ffi_stream *stream);
```

The FPAS program uses a C layout record, two buffers, a fixed array field,
and the target-dependent `unsigned long` type.

```pascal
program StreamCopy;

uses Std.Interop.C as C;

library StreamLibrary
  windows 'fpas-ffi-stream.dll';
  linux 'libfpas-ffi-stream.so';
  freebsd 'libfpas-ffi-stream.so';
end library;

type State = opaque;

@C.Layout
type FfiStream = record
  public NextIn: option of [cpointer of uint8];
  public AvailIn: uint32;
  TotalIn: C.ULong;
  public NextOut: option of [cpointer of uint8];
  public AvailOut: uint32;
  public TotalOut: C.ULong;
  Message: option of [cpointer of C.Char];
  Internal: option of [cpointer of State];
  public Tag: array of uint8 length 3;
  Mode: int32;
end record;

@C.Enum
type Flush = enum
  Partial = 0;
  Finish = 1;
end enum;

function Init(
  Stream: cpointer of FfiStream;
  Mode: int32;
  Size: C.Size
): int32 external StreamLibrary name 'ffi_stream_init';

function Run(
  Stream: cpointer of FfiStream;
  Mode: Flush
): int32 external StreamLibrary name 'ffi_stream_run';

function Close(Stream: cpointer of FfiStream): int32 external StreamLibrary name 'ffi_stream_end';

begin
  using const Input: C.Block of [uint8] := C.Allocate(64);
  using const Output: C.Block of [uint8] := C.Allocate(64);
  using const Stream: C.Block of [FfiStream] := C.Allocate(1);

  for Index: int64 := 0 to Input.Count() - 1 do
    Input.Store(Index, cast (Index mod 26 + 97) as uint8);
  end for;

  if Init(Stream.Address(), 1, C.ToSize(Stream.ElementSize())) <> 0 then
    panic('ffi_stream_init failed');
  end if;

  Stream.Store(
    0, Stream.Load(0) with (
      NextIn := Some(Input.Address()),
      AvailIn := cast Input.Count() as uint32,
      NextOut := Some(Output.Address()),
      AvailOut := cast Output.Count() as uint32
    )
  );

  if Run(Stream.Address(), Flush.Finish) <> 1 then
    panic('ffi_stream_run did not finish');
  end if;

  const Final: FfiStream := Stream.Load(0);
  discard Close(Stream.Address());
  if (C.FromULong(Final.TotalOut) <> 64) or (Final.Tag <> [70, 70, 73]) then
    panic('unexpected stream state');
  end if;
end program;

```

A binding unit wraps `Init` and `Close` in a record with a `release procedure`.
The example calls them directly to show the C layer.

## Libraries opened at run time

`C.Open(Path: string): result of [C.Library, C.LoadError]` opens a library by
path. It returns `InvalidPath` for an empty path or a path containing NUL and
`CannotOpen` if the platform loader fails. Bind a successful result with
`using const` to close it at scope exit.

`Library.Find(Symbol: string): option of [cpointer of C.Untyped]` searches the
open library for a case-sensitive export. Use `C.Assume` with the expected C
function or data pointer type. Keep the library alive while using any address obtained from it. Neither
operation requires a `library` declaration.

See [optional symbols and exported data](../language/functions/c-imports.md#optional-symbols-and-exported-data)
for lookups through a declared library.

[Scoped library resource](../../../src/fpas/std/interop/c/libraries.fpas)

## Test libraries

The C interop tests use only the C test libraries of this repository. Each
library uses only the C standard library and the operating system API. Its
exported symbols start with `ffi_` and the library topic.

| Library | Test object |
| --- | --- |
| [`fpas-ffi-layout`](../../../tests/bootstrap/foreign/fpas-ffi-layout.c) | `sizeof`, `alignof`, and `offsetof` of test structs, pointer reads and writes, `_Bool`, and enums |
| [`fpas-ffi-stream`](../../../tests/bootstrap/foreign/fpas-ffi-stream.c) | A stream API with a state struct, input and output buffers, and a fixed array field |
| [`fpas-ffi-values`](../../../tests/bootstrap/foreign/fpas-ffi-values.c) | String parameters, results and retained record fields, `var` outputs, non-finite floats, and saved error codes |
| [`fpas-ffi-callbacks`](../../../tests/bootstrap/foreign/fpas-ffi-callbacks.c) | Function pointer calls, callback signatures, and retained context |
| [`fpas-ffi-aggregates`](../../../tests/bootstrap/foreign/fpas-ffi-aggregates.c) | Field addresses, flexible array members, bit-fields, unions, and aggregate calls |
| [`fpas-ffi-variadic`](../../../tests/bootstrap/foreign/fpas-ffi-variadic.c) | Argument promotions, mixed ABIs, and formatting |
| [`fpas-ffi-plugin`](../../../tests/bootstrap/foreign/fpas-ffi-plugin.c) | Scoped loading, symbol lookup, and calls through a loaded address |
| [`fpas-ffi-features`](../../../tests/bootstrap/foreign/fpas-ffi-features.c) | Optional symbols, missing required symbols, and exported C variables |

The aggregate tests compare size, alignment, and field offset under four-byte packing.
The C compiler places an explicitly aligned 64-bit field after a one-byte tag.
A 16-bit field after an eight-byte prefix tests alignment and trailing padding.
The third C record uses the first record's field offset as its prefix length.
FPAS checks this combined layout with a one-byte tag and an explicitly aligned 16-bit field.

The bootstrap build compiles them next to `fpas-native-fixture`. `build.ps1 test --all` or `./build.sh test --all`
builds them and runs the [interop tests](../../../tests/native/ffi/interop.fpas).
The tests run the [layout client](../../../tests/native/ffi/layout.fpas),
the [stream client](../../../tests/native/ffi/stream.fpas), and
the [values client](../../../tests/native/ffi/values.fpas), the
[function pointer client](../../../tests/native/ffi/callback_pointers.fpas),
the [callbacks client](../../../tests/native/ffi/callbacks.fpas), the
[aggregates client](../../../tests/native/ffi/aggregates.fpas), the
[aggregate calls client](../../../tests/native/ffi/aggregate_calls.fpas),
[variadic calls client](../../../tests/native/ffi/variadic_calls.fpas),
[runtime library client](../../../tests/native/ffi/runtime_libraries.fpas),
[exported data client](../../../tests/native/ffi/library_features.fpas), and
[pin tests](../../../tests/native/ffi/pins.fpas), and
[compile-time `C.SizeOf` checks](../../../tests/native/ffi/sizeof.fpas) on Windows and Linux.
The [binding test](../../../tests/native/ffi/bindings.fpas) checks that imported external data uses
the library of its declaring unit when a caller declares another library with the same name.
They also check the compile-time diagnostics.

## Sources

- [Std.Interop.C](../../../src/fpas/std/interop/c.fpas)
- [Native C layout and memory access](../program-structure/compiler/native-layout.md#c-layout)
