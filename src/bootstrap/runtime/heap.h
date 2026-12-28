/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef FPAS_NATIVE_HEAP_H
#define FPAS_NATIVE_HEAP_H

#include "runtime/runtime.h"

#include <stdbool.h>
#include <stddef.h>

/* Records, variants and closures store nonempty field masks inline for up to 64 fields.
 * Wider layouts use immutable bitmaps in the executable image. */
typedef struct Object {
    uintptr_t aux; /* String cursor, weak registration or candidate link. */
    size_t bytes, length;
    uint64_t references;
    FpnRoutine routine;
    uint32_t kind, tag, native_code;
    uint8_t state; /* Outstanding reference count work for this object. */
    bool owned;
    uint8_t weak; /* Weak cell and observation flags. */
    uint8_t exclusive; /* Bit 0 permits mutation. Bit 1 certifies counted incoming edges. */
    uint64_t strong; /* Direct holds plus protected native references. */
    struct Object *pending; /* Intrusive link for pending transfers and release. */
    uint64_t drops; /* Old references due at the next commit. */
    uintptr_t fields[];
} Object;

/* Ownership metadata follows the allocated field capacity of an owned value. */
typedef struct FpnOwner {
    uint64_t fields;
    Object *older, **link;
    Object *scope_previous, *release_parent;
    uintptr_t *scope_slot;
    size_t release_fields;
} FpnOwner;

/* Resolve a managed address or report an invalid reference. */
uintptr_t fpn_get_object(uint64_t address);
/* Copy an explicit UTF-8 span to a managed string. */
uintptr_t fpn_string(uintptr_t bytes, uint64_t length);
/* End execution with a runtime diagnostic and unwind the shadow stack. */
_Noreturn void fpn_error(uintptr_t message);
_Noreturn void fpn_fail_prefix(uintptr_t prefix, uintptr_t message);

#endif
