/* [Documentation](../../../docs/pascal/program-structure/runtime/runtime-bindings.md#entry-bindings) */

#ifndef FPAS_RUNTIME_ENTRIES_H
#define FPAS_RUNTIME_ENTRIES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Maximum bytes in a raw runtime stack frame or a single static reservation. */
enum { FPAS_RUNTIME_STACK_LIMIT = 16384 };

/* Kinds of address that the bundled runtime source exporter provides. */
enum {
    FPAS_IMAGE_STORAGE,
    FPAS_IMAGE_BINDINGS,
    FPAS_IMAGE_ENVIRONMENT,
    FPAS_IMAGE_CURRENT_FIBER,
    FPAS_IMAGE_EXECUTION_CELLS,
    FPAS_IMAGE_FRAME_POINTER
};

/* Bit 0 marks a runtime routine. Bits 8-15 hold a runtime entry id, or zero when the routine is not an entry. */
enum {
    FPAS_FUNCTION_RUNTIME = 1,
    FPAS_RUNTIME_ENTRY_SHIFT = 8,
    FPAS_RUNTIME_ENTRY_RAW_ALLOCATE = 1,
    FPAS_RUNTIME_ENTRY_RAW_FREE = 2,
    FPAS_RUNTIME_ENTRY_SET_EXIT_CODE = 3,
    FPAS_RUNTIME_ENTRY_OWNER_ATTACH = 4,
    FPAS_RUNTIME_ENTRY_OWNER_DETACH = 5,
    FPAS_RUNTIME_ENTRY_OWNER_START_RELEASE = 6,
    FPAS_RUNTIME_ENTRY_OWNER_NEXT_RELEASE = 7,
    FPAS_RUNTIME_ENTRY_VALUE_INITIALIZE = 8,
    FPAS_RUNTIME_ENTRY_VALUE_JOIN = 9,
    FPAS_RUNTIME_ENTRY_STRING_LENGTH = 10,
    FPAS_RUNTIME_ENTRY_STRING_SPAN = 11,
    FPAS_RUNTIME_ENTRY_HOST_BYTES = 12,
    FPAS_RUNTIME_ENTRY_TASK_CANCELLED = 13,
    FPAS_RUNTIME_ENTRY_FOREIGN_FLOAT = 14,
    FPAS_RUNTIME_ENTRY_BOX_NUMBER = 15,
    FPAS_RUNTIME_ENTRY_BORROW_CONFLICTS = 16,
    FPAS_RUNTIME_ENTRY_BORROW_END = 17,
    FPAS_RUNTIME_ENTRY_BORROW_UNWIND = 18,
    FPAS_RUNTIME_ENTRY_BORROW_REGISTER = 19,
    FPAS_RUNTIME_ENTRY_MANAGED_VALUE = 20,
    FPAS_RUNTIME_ENTRY_MANAGED_DICTIONARY = 21,
    FPAS_RUNTIME_ENTRY_MANAGED_PLACE = 22,
    FPAS_RUNTIME_ENTRY_MANAGED_INTERN = 23,
    FPAS_RUNTIME_ENTRY_MANAGED_SCOPE = 24,
    FPAS_RUNTIME_ENTRY_MANAGED_FRAME = 25,
    FPAS_RUNTIME_ENTRY_MANAGED_READ = 26,
    FPAS_RUNTIME_ENTRY_MANAGED_HOST = 27,
    FPAS_RUNTIME_ENTRY_MANAGED_TASK = 28,
    FPAS_RUNTIME_ENTRY_TASK_POLL = 29,
    FPAS_RUNTIME_ENTRY_MANAGED_NUMBER = 30,
    FPAS_RUNTIME_ENTRY_C_STRING = 31,
    FPAS_RUNTIME_ENTRY_C_FLOAT_ARGUMENT = 32,
    FPAS_RUNTIME_ENTRY_C_POINTER_ARGUMENT = 33,
    FPAS_RUNTIME_ENTRY_C_POINTER_RESULT = 34,
    FPAS_RUNTIME_ENTRY_C_SYMBOL = 35,
    FPAS_RUNTIME_ENTRY_C_LIBRARIES_CLOSE = 36,
    FPAS_RUNTIME_ENTRY_DEBUG_SESSION = 37,
    FPAS_RUNTIME_ENTRY_PROCESS = 38,
    FPAS_RUNTIME_ENTRY_RESOLVE_OBJECT = 39,
    FPAS_RUNTIME_ENTRY_MAX = FPAS_RUNTIME_ENTRY_RESOLVE_OBJECT
};

/* Return the runtime entry id in flags, or zero when the routine is not an entry. */
static inline uint32_t fpas_function_entry(uint32_t flags)
{
    return (flags >> FPAS_RUNTIME_ENTRY_SHIFT) & 0xffu;
}

/* Return whether flags uses only the runtime bit and a known entry id. An entry id requires the runtime bit. */
static inline bool fpas_function_flags_valid(uint32_t flags)
{
    uint32_t entry = fpas_function_entry(flags);
    return (flags & ~0x0000ff01u) == 0 && entry <= FPAS_RUNTIME_ENTRY_MAX &&
           (entry == 0 || (flags & (uint32_t)FPAS_FUNCTION_RUNTIME) != 0);
}

/* Return NULL when flags is valid. Otherwise return a borrowed diagnostic. */
static inline const char *fpas_function_flag_error(uint32_t flags)
{
    uint32_t entry = fpas_function_entry(flags);
    if (fpas_function_flags_valid(flags)) {
        return NULL;
    }
    if ((flags & ~0x0000ff01u) == 0 && entry >= 1 && entry <= FPAS_RUNTIME_ENTRY_MAX) {
        return "A runtime entry requires a runtime routine";
    }
    return "Unknown function flag";
}

#endif
