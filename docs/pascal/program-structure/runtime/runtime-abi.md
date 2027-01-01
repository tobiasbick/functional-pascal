# Native runtime entry points

The x64 emitter calls same-image runtime routines through platform ABI stubs.
When no override is bound for an entry ID, FPAS ABI wrappers run the operation
directly without packing an argument vector. When an override is bound, they
pack arguments into a stack vector and dispatch through the entry table.
The backend selects [runtime entry overrides](runtime-bindings.md#entry-bindings)
during the build.

Argument vectors and temporary roots use
[`Runtime.Memory.Stack`](../compiler/compiler-ir.md#runtime-stack-storage).
Their storage belongs to the calling routine. The shadow frame still tracks
live managed values and ownership. Host cleanup calls a native address
generated for the FPAS release routine.

FPAS declares the process, heap, scheduler, host, and debugger cells with
[`Runtime.Memory.StaticStorage`](../compiler/compiler-ir.md#runtime-image-addresses).
Raw allocation and termination call the platform CRT.

`fpn_arc_make` receives the kind, field count, field address, reference mask or element format, routine address, tag and optional reuse token.
It returns one direct strong hold. By default, the caller retains the token until it installs that result.
Bit 33 transfers the field holds and any recursive token to the constructor on success.
A null field address for a reference array requests zeroed slots.
`fpn_arc_split` consumes a [recursive constructor](../compiler/native-ownership.md#recursive-constructors) donor and returns an empty private node or null.
`fpn_arc_retire` receives the last direct hold. It releases a fully counted value or schedules a pending drop.
See [constructor reuse](../compiler/native-ownership.md#constructor-reuse) and [frame holds](../compiler/native-heap.md#frame-holds).

`fpn_string_at` returns an unboxed Unicode scalar at the requested index.
`fpn_string_hash` computes the FNV-1a UTF-8 hash directly from a string's bytes without allocation.
`fpn_value_text` converts a printable value to a managed string for console output.
It takes the value bits, the type ID and a layout selector. The selector is null for primitive types.
`fpn_string_from_utf8` validates a UTF-8 byte-array slice and copies it into one `string` or `option of [string]`.
It counts scalars during validation and stores the count in the string for subsequent length and index operations.
When `Optional` is nonzero and validation fails, it returns the interned empty variant (`None`).
`fpn_number_convert` validates the scalar range when the target type is `char`.

`fpn_compare_values` accepts 0 for structural equality, 1 for ordered comparison,
and 2 for equality of two `array of float64` values. `fpn_contains` accepts 0 for
ordinary lookup and 1 for direct `float64` elements.
For nested `float64` fields, each operation takes the address of a type descriptor
in place of the mode. Its first word holds a signed 32-bit displacement from the
end of that word to the layout table. Its second word holds the 32-bit type ID.
Membership uses the element type. Equality uses the operand type.

`fpn_field_update`, `fpn_array_update`, `fpn_array_append`, `fpn_dict_update` and `fpn_dict_erase` consume their source value.
They change an [exclusive object](../compiler/native-heap.md#exclusive-values) in place.
`fpn_dict_remove` keeps the source available and calls operation 9 of `managed_dictionary`.
The compiler uses this entry when the application overrides the runtime.
Shared arrays, records and non-owning dictionaries can retain their identity on a bit-identical store.
`fpn_c_copy_bytes` checks address arithmetic, allocates a packed byte array and copies the requested range.
The caller keeps the source memory readable until the copy completes.

`fpn_dict_update` can return a shared [dictionary snapshot](../compiler/native-compiler.md#runtime-collections).
Dictionary reads use logical slots. A mutable borrow of a snapshot first copies the entries to flat storage.

`fpn_array_fill` takes the array kind, the element count, one evaluated value and its storage format.
The allocator clears the payload. For a nonzero value, the runtime writes one element and copies
the initialized prefix into the remaining space. A repeated reference loses exclusive access.

For arrays, the fourth `fpn_make` argument carries the compact element type ID.
A null field pointer requests space for later initialization. Literals supply one word per input.
The batch mode carries the primitive type ID in bits 16 through 23.
Zero selects word-sized storage. See the [object layout](../compiler/native-layout.md#object-kinds).

For dictionaries with nested `float64` keys, the fourth `fpn_make` argument
points to the key descriptor. Dictionary objects retain the address in the
reference-mask slot. The runtime reads dictionary references from the tag.
Comparison and hashing use the field types to treat signed zeros as equal and
preserve the stored bits.
For packed array keys, the hash reads each sampled element at its storage width.
It ignores unused capacity and maps both signed zeros to zero for `float16` and `float32`.

See the [field layout reader](../../../../src/fpas/runtime/native/runtime/comparison/layout.fpas)
and [dictionary key hashing](../../../../src/fpas/runtime/native/runtime/comparison/hashing.fpas).

## Bootstrap and native builds

The [C11 snapshot](../build/snapshot.md) includes the runtime for Stage 1.

Stage 1 and the published compiler link the program with the selected members of the [runtime archive](../build/runtime-archive.md).
The executable loader resolves its system imports. The native Windows startup calls FPAS directly.

## Source

- [Runtime import order](../../../../src/fpas/compiler/compiler/backend/bindings/imports.fpas)
- [Values, strings, arrays, and dictionaries](../../../../src/fpas/runtime/native/runtime/abi/values.fpas)
- [Ownership and scopes](../../../../src/fpas/runtime/native/runtime/abi/ownership.fpas)
- [Places and borrows](../../../../src/fpas/runtime/native/runtime/abi/places.fpas)
- [Numeric dispatch](../../../../src/fpas/runtime/native/runtime/abi/numbers.fpas)
- [Frames, startup, failures, and process operations](../../../../src/fpas/runtime/native/runtime/abi/process.fpas)
- [Graph, task batch, task scope, and mailbox calls](../../../../src/fpas/runtime/native/runtime/abi/tasks.fpas)
- [Raw allocation and termination](../../../../src/fpas/runtime/native/runtime/abi/raw.fpas)
- [Managed service dispatcher and backend object lookup](../../../../src/fpas/runtime/native/runtime/abi/services.fpas)
- [Host calls and release routine](../../../../src/fpas/runtime/native/runtime/host.fpas)
- [Debugger entry points](../../../../src/fpas/runtime/native/runtime/debugger.fpas)
