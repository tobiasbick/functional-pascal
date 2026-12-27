/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef FPAS_CODEGEN_IMAGE_H
#define FPAS_CODEGEN_IMAGE_H

#include "codegen/buffer.h"
#include "codegen/target.h"
#include "codegen/compile.h"
#include "runtime/runtime.h"
#include "runtime/numbers.h"

#define FPN_IMPORT_ENUM(name) FPN_##name,
typedef enum {
    FPN_RUNTIME_IMPORTS(FPN_IMPORT_ENUM)
#ifdef FPN_TARGET_OS_WINDOWS
    FPN_windows_cookie_init, FPN_windows_cpu_init,
#endif
    FPN_IMPORT_COUNT
} FpnImport;
#undef FPN_IMPORT_ENUM

/* Targets of a relative machine instruction or position-independent table offset. */
typedef enum { FPN_FUNCTION, FPN_INSTRUCTION, FPN_IMPORT, FPN_DATA, FPN_OBJECT_BUNDLE, FPN_FUNCTION_OFFSET,
               FPN_RUNTIME_HOOK, FPN_PLATFORM_SYMBOL, FPN_CALLBACK,
               FPN_SYMBOL_CACHE, FPN_GLOBAL_DATA } FpnTarget;
typedef struct {
    size_t offset, index;
    uint64_t target;
} FpnFixup;

/* A C function that a runtime routine calls and the executable binds at load time. */
typedef struct {
    /* Borrowed library file for the target system and C symbol name, both usable names. */
    FpasString file, symbol;
    /* Image address of the pointer slot that the loader fills, set by the format writer. */
    size_t slot;
} FpnPlatformSymbol;

/* Cached equality mode and number of nested descriptors on the longest field path. */
typedef struct {
    uint8_t kind;
    uint16_t height;
} FpnComparison;

/* A compilation owns its machine-code image and its address fixups. */
typedef struct {
    const FpasProgram *program;
    FpnBuffer file;
    FpnObjectBytes runtime, map;
    size_t object_offset;
    bool lowering_runtime_routine;
    bool direct_objects; /* The default runtime owns all managed access and debugging is off. */
    uint32_t runtime_stack;
    bool includes_objects;
    FpnFixup *fixups;
    size_t fixup_count, fixup_capacity;
    size_t *functions, *instructions;
    size_t import_slots[FPN_IMPORT_COUNT];
    size_t *strings, *libraries, *graphs;
    size_t assertion_layouts; /* Table of type offsets for assertions and typed comparisons. */
    size_t comparison_layouts; /* Comparison descriptors, in type ID order. */
    FpnComparison *comparison_kinds; /* One entry per compound type. */
    size_t debug_cursor; /* Next named binding in function order. */
    bool parallel, global_places, requires_serial_tasks;
    size_t global_data; /* Image address of the global frame, followed by its slots and flags. */
    size_t global_uninitialized, global_concurrent; /* Global access error stubs. */
    size_t overflow, integer_zero_divisor, float_overflow, float_zero_divisor, float_conversion;
    size_t atomic_address; /* Trap for an invalid raw atomic address in an ordinary routine. */
    size_t raw_failure; /* Native exit used by runtime routines. */
    size_t runtime_entries[FPN_IMPORT_COUNT]; /* Stub file offset for a bound import, or SIZE_MAX. */
    size_t runtime_hooks[FPAS_RUNTIME_ENTRY_MAX + 1]; /* Stub file offsets for runtime callbacks. */
    size_t *callbacks; /* C ABI stub file offsets by function, allocated on first use. */
    size_t symbol_cache, symbol_cache_count; /* Writable image address and number of lazy C bindings. */
    FpnPlatformSymbol *platform_symbols; /* Owned load-time C bindings in first-use order. */
    size_t platform_symbol_count, platform_symbol_capacity;
} FpnCode;

/* Find or add the load-time binding of C import and store its index. Report a library without a
 * file for the target system or an allocation failure. */
bool fpn_platform_symbol(FpnCode *code, uint32_t import, size_t *index);
/* Find or add a loader binding for a borrowed library file and symbol name. */
bool fpn_platform_binding(FpnCode *code, FpasString file, FpasString symbol, size_t *index);
/* Reserve aligned, zeroed symbol slots in the writable segment at image_base. */
void fpn_place_symbol_cache(FpnCode *code, FpnBuffer *writable, size_t image_base);
/* Reserve the global frame and its slots, then write the compiler-supplied reference flags. */
void fpn_place_global_data(FpnCode *code, FpnBuffer *writable, size_t image_base);

/* Borrow a verified type layout, or return NULL for a primitive. */
const FpasTypeDescriptor *fpn_type(const FpnCode *code, FpasTypeId id);
/* Select the routines reachable through calls, closures, callbacks, and cleanup. Caller frees the flags. */
bool *fpn_reachable(FpnCode *code, size_t function_count);

/* Architecture hooks: lower IR to machine code and patch relative fixups against code_base. */
bool fpn_generate(FpnCode *code);
bool fpn_patch_fixups(FpnCode *code, uint64_t code_base);
/* Format hook: package the generated machine code into a platform executable. */
bool fpn_emit_executable(FpnCode *code);

#endif
