# Calling C libraries

A `library` declaration names a shared C library. A top-level `function` or
`procedure` whose heading ends in `external Library name 'symbol';` is
implemented by that library's exported C function. Call it like any other
FPAS routine. A native executable uses the library candidates for its host OS.

Put the directory that contains `fpas` on your `PATH`.
Save this program as `demo.fpas` in an empty directory.

```pascal
program FfiDemo;

uses Std.Process as Process;

library Console
  windows './console.dll';
  linux './libconsole.so';
  freebsd './libconsole.so';
end library;

function WriteLine(Text: string): int32 external Console name 'console_write_line';

begin
  if WriteLine('Hello from FPAS on ' + Process.Platform()) <> 0 then
    panic('console_write_line failed');
  end if;
end program;

```

Save this C implementation as `console.c` in the same directory.

```c
#include <stdint.h>
#include <stdio.h>

#ifdef _WIN32
__declspec(dllexport)
#endif
int32_t console_write_line(const char *text)
{
    return puts(text) == EOF ? -1 : 0;
}
```

Run the commands from that directory so the library paths resolve correctly.
On x86-64 Linux or WSL, build the shared library and the program with these commands.

```sh
cc -shared -fPIC console.c -o libconsole.so
fpas build demo.fpas ./demo
./demo
```

On Windows, open a Visual Studio developer shell for x64 and change to the example directory.
The first command builds `console.dll` with MSVC.

```sh
cl /LD console.c
fpas build demo.fpas .\demo.exe
.\demo.exe
```

The program prints `Hello from FPAS on linux` or `Hello from FPAS on windows`.

## Count bytes with a system library

This program uses a library that the target system supplies.
The [target directive](../basics/target-directives.md) selects the symbol and return type.
Both functions count bytes before the terminating zero. The four scalars in `café` occupy five UTF-8 bytes.

```pascal run
program ByteCount;

uses Std.Console as Console;

library Host
  linux 'libc.so.6';
  freebsd 'libc.so.7';
  windows 'kernel32.dll';
end library;

#if target.os = 'windows'
function ByteLength(Text: string): int32 external Host name 'lstrlenA';
#else
function ByteLength(Text: string): uint64 external Host name 'strlen';
#endif
begin
  const Text: string := 'café';
  Console.WriteLn(ByteLength(Text));
end program;

```

```text stdout
5
```

Compare the [FPAS string operations](../types/strings.md#count-scalars-and-bytes).
Use `Text.ToUtf8Bytes().Length()` for FPAS text that can contain an embedded zero.

## Library declarations

Start each block with `library` and a local identifier. Close it with `end library;`.
Use one `base` entry or list files by operating system. You cannot combine the two in one block.

```pascal fragment=declarations
library Codec
  base 'codec';
end library;
```

The base name must contain at least one character. Use ASCII letters, digits, `_`, and `-`.
The compiler derives `codec.dll` for Windows, `libcodec.so` for Linux and FreeBSD, and `libcodec.dylib` for macOS.

List the files per operating system when the names differ or need a version
or path. The runtime tries the files of its own system in order and keeps the
first one that loads:

```pascal fragment=declarations
library Sqlite
  windows 'sqlite3.dll';
  linux 'libsqlite3.so.0', 'libsqlite3.so';
  freebsd 'libsqlite3.so.0', 'libsqlite3.so', '/usr/local/lib/libsqlite3.so';
end library;

function SqliteVersion(): int32 external Sqlite name 'sqlite3_libversion_number';
```

Each of `windows`, `linux`, `freebsd`, and `macos` appears at most once. See
[native targets](../../program-structure/projects/native-targets.md) for supported builds.
An omitted system has no library candidates. Calls to its bindings report `FP5203`.
Use an absolute path to select an exact file. Relative paths and bare filenames
follow the platform loader's search policy.

A library is private to its program or unit. In a unit, export the bindings
with `public function ... external ...;`. `name` gives the case-sensitive C
symbol. Library files and symbols are nonempty and contain no NUL.

## Variadic C calls

Put `; ...` after one or more fixed parameters in an external function,
external procedure, or C function pointer type. Pass each fixed argument by
position or by name. After the fixed parameters have values, pass extra
arguments by position. Use a typed value or a `cast` for each extra numeric argument.

```pascal fragment=declarations
library Formatting
  base 'formatting';
end library;

function FormatNumber(Template: string; ...): int32 external Formatting name 'format_number';

function FormatCount(): int32;
begin
  return FormatNumber('%d', cast 3 as int32);
end function;
```

Extra arguments accept C-compatible scalar and pointer types, `string`,
`option of [string]`, and C-layout records and unions that can pass by value.
C promotes `int8`, `int16`, `uint8`, `uint16`, and `boolean` to `int32`.
It promotes `float32` and `C.Float32Bits` to C `double`. FPAS has no `va_list`
or variadic callback adapter.

## Optional symbols and exported data

`C.Available(Binding)` checks a named external routine or data binding.
It loads the declared library on demand and returns `false` when the library
or symbol is missing. A required call or read still reports `FP5203`.

A top-level `const` with `external` binds to the address of a C variable when
first read. Use `cpointer of T` for a variable declared as `T` in C.
Use `C.Load` and `C.Store` to access the pointed-to value.

```pascal fragment=declarations
library Counters
  base 'counters';
end library;

const Counter: cpointer of int32 external Counters name 'counter';
```

To select a library path at run time, use the scoped
[`C.Open`](../../std/interop-c.md#libraries-opened-at-run-time) API.

## Selecting behavior per system

Use [target directives](../basics/target-directives.md) when the compiler must
select declarations or C signatures for a target operating system and architecture.

Use `Process.Platform()` to select an operation at run time. It returns `'windows'`,
`'linux'`, or `'freebsd'` for the operating system of the executable. The runtime loads a
dynamic library at the first call of one of its bindings. When the C APIs differ,
declare one binding per system and select the binding with `case`.

```pascal fragment=process-declarations
library Kernel32
  windows 'kernel32.dll';
end library;

library LibC
  linux 'libc.so.6';
  freebsd 'libc.so.7';
end library;

function WindowsProcessId(): uint32 external Kernel32 name 'GetCurrentProcessId';

function PosixProcessId(): int32 external LibC name 'getpid';

function ProcessId(): int64;
begin
  case Process.Platform() of
    when 'windows':
      return cast WindowsProcessId() as int64;
    else
      return cast PosixProcessId() as int64;
  end case;
end function;
```

## Types

| FPAS type | C type | Position |
| --- | --- | --- |
| `int8`, `int16`, `int32`, `int64` | `int8_t`, `int16_t`, `int32_t`, `int64_t` | Parameter and result |
| `uint8`, `uint16`, `uint32`, `uint64` | `uint8_t`, `uint16_t`, `uint32_t`, `uint64_t` | Parameter and result |
| `float32`, `float64` | `float`, `double` | Parameter and result |
| `C.Float32Bits`, `C.Float64Bits` | Raw IEEE 754 `float`, `double` | Parameter and result |
| `boolean` | `_Bool` | Parameter and result |
| [C target types](../../std/interop-c.md#target-types) | Target-dependent integer types | Parameter and result |
| Fieldless enum with [`@C.Enum`](../../std/interop-c.md#annotations) | `enum` | Parameter and result |
| `string`, `option of [string]` | `const char *` (NUL-terminated UTF-8; `None` maps to `NULL`) | Parameter and result |
| `C.WString`, `option of [C.WString]` | `const wchar_t *` (UTF-16, Windows only) | Parameter and result |
| `cpointer of T` | Non-null `T *` for a C-compatible or opaque type | Parameter and result |
| `option of [cpointer of T]` | `T *` that can be `NULL` | Parameter and result |
| [`@C.Layout` record or union](../types/records.md#c-layout-records) | `struct` or `union` by value | Parameter and result |
| `var` of a C-compatible type `T` | Non-null `T *` pointing to a temporary copy | Parameter |
| `procedure` | `void` | Result |

Match the widths in the C declaration on each target. For a `string` or
`option of [string]` parameter, the runtime supplies a NUL-terminated UTF-8
buffer or `NULL` for `None`. C can read that buffer until the call returns.
An embedded NUL byte fails with `FP5206` before the call. On Windows,
`C.WString` and `option of [C.WString]` convert between UTF-8 and NUL-terminated
UTF-16 at the call boundary. Using `C.WString` in a C import on another target
is a compile-time error.

For a `string` or `C.WString` result, the runtime copies the borrowed text
before it returns to FPAS. `NULL` for a non-optional string result or invalid
UTF-8 or UTF-16 fails with `FP5206`. If the caller must release the returned
text, declare the result as `cpointer of C.Char`, copy it with `C.CopyText`,
and call the library's release routine.

A `var` parameter accepts any [C-compatible type](../../std/interop-c.md#c-compatible-types).
The runtime passes the address of a temporary copy and copies the value back
after the call. Use `option of [cpointer of T]` for an optional output.

For a record with a flexible array member, declare the parameter or result
as `cpointer of T`. The rule also applies to function pointers and callbacks.

Apply `@C.SaveError` to a C import that reports errors through `errno` on Linux
or `GetLastError` on Windows. The call stub saves the error code immediately
after the C function returns. Call `C.LastError()` to read the saved code on
the current thread. Calls without `@C.SaveError` do not overwrite it.

The target C ABI selects registers, the stack, or an indirect copy for an
aggregate passed by value. Changes to a value parameter in C do not change
the FPAS value. Use typed pointers to share records or buffers that C writes
or retains. A [C block](../../std/interop-c.md#blocks) owns memory for the call
and any later use by C.

## Typed C pointers

`cpointer of T` accepts a [C-compatible type](../../std/interop-c.md#c-compatible-types)
or an opaque type. For example, `cpointer of uint8` describes a C
`uint8_t *`. Use the [raw operations](../../std/interop-c.md#raw-operations),
`C.Element`, `C.Callback`, or C field addresses (`Pointer.Field`) without a
`library` declaration. Declare a `library` only for `external` bindings.
Pointer equality compares addresses of the same type.

### Function pointers

Use `cpointer of function(...): T` or `cpointer of procedure(...)` for a C
function address. The signature defines the C parameter and result types.
Use the parameter names of the pointer's signature for named arguments.
The call uses the conversions of a C import. No `library` declaration is
required to call a C function pointer.

A generic declaration can use a type parameter in a C function pointer signature.
The compiler checks each concrete parameter and result type against the C import rules.
For example, a value parameter can accept `string`, but a `var` parameter cannot.

Use `option of [cpointer of function(...): T]` if C can supply a null address.
A C layout record can store a function pointer in either form. An FPAS
callable value can carry a closure environment and has a separate type.

Use [`C.Callback`](../../std/interop-c.md#callbacks-and-context) to pass a
named FPAS routine to C.

## Opaque C pointers

Declare an opaque C type as `type Buffer = opaque;`. Use that name as the
target of `cpointer of Buffer`. Each opaque declaration defines a separate type.

```pascal fragment=declarations
library Memory
  windows 'msvcrt.dll';
  linux 'libc.so.6';
  freebsd 'libc.so.7';
end library;

type Buffer = opaque;

type Address = cpointer of Buffer;

function Resize(
  Existing: option of [Address];
  Bytes: uint64
): option of [Address] external Memory name 'realloc';

procedure Free(Value: Address) external Memory name 'free';
```

Call `Resize(None, cast 32 as uint64)` to pass C `NULL`. At the call boundary,
`Some(AddressValue)` passes the address. A C `NULL` result becomes `None`.
A non-null result becomes `Some(AddressValue)`. If C returns `NULL` for a
plain `cpointer` result, the runtime reports `FP5206`.

The C API controls the lifetime of its addresses. Wrap an owned address in a
record with a `release procedure` that calls the matching C release routine.
Acquire the record with `using const` for scope-exit cleanup. Keep borrowed
addresses within the lifetime specified by the C API.
See [resource ownership](../error-handling/resources.md).

## Runtime behavior

C calls are synchronous. Parallel initializers permit the [SDK scalar math imports](../../program-structure/compiler/native-libraries.md#load-time-math-imports).
Application-declared C imports are forbidden in parallel initializers. The runtime
loads dynamic libraries on demand and keeps them until shutdown. It caches successful
symbol lookups. A library without a file for the running system,
a library that does not load and a missing symbol report
`FP5203`. Returning a non-finite `float32`/`float64` value (`NaN` or infinity)
fails with `FP5206`. The declaration must match the native signature. The platform
loader supplies a symbol address, so verification can check the IR
signature and call sites but not the C prototype. The library runs inside
the program's process with its OS rights. Run only trusted libraries and programs that
import them.

Native executables use the System V AMD64 calling convention on Linux x86-64
and the Microsoft x64 calling convention on Windows x86-64.
See [native code generation](../../program-structure/compiler/native-compiler.md).
See the [dynamic C library loader](../../program-structure/compiler/native-libraries.md)
for symbol caching, shutdown order, and the SDK math imports that bind at startup.

## Runtime routines

Mark an external routine with `@Runtime.Routine` to call C from FPAS runtime
code. Such a binding passes only `boolean`, `Runtime.Memory.Address`, and
integers up to 64 bits. The executable binds it when the program starts, so a
missing library or symbol stops the program before it runs. See
[C calls from runtime routines](../../program-structure/compiler/compiler-ir.md#c-calls-from-runtime-routines).
Use [callbacks into runtime routines](../../program-structure/compiler/compiler-ir.md#callbacks-into-runtime-routines)
to pass a runtime routine address to a C function.

The [foreign-call tests](../../../../tests/fpas/compiler/conformance/language/foreign.fpas) check binding declarations.
The [native interop tests](../../../../tests/native/ffi/interop.fpas)
check C layout, pointer access, and diagnostics with C test libraries.
See [functions and procedures](README.md) for FPAS routine declarations.
