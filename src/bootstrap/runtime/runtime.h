/* [Documentation](../../../docs/pascal/program-structure/compiler/native-compiler.md) */

#ifndef FPAS_RUNTIME_H
#define FPAS_RUNTIME_H

#include <stdint.h>

struct Object;

/* Read-only location change in a generated routine. Path offset is relative to the end of its field. */
typedef struct {
    uint32_t instruction, line;
    int32_t path_offset;
} FpnTracePoint;

/* Debug binding stored after trace points in a generated routine layout. */
typedef struct {
    uint32_t slot, first, past, type;
    int32_t name_offset; /* Relative to the end of this field. */
} FpnDebugBinding;

/* Generated routine layout. Trace points, debug bindings, slot reference flags, and stack maps follow the header. */
typedef struct {
    uint32_t count, captures, parameters, trace_count;
    int32_t name_offset; /* Relative to the end of this field. */
    uint32_t debug_count;
    uint32_t safepoints; /* Number of stack maps, numbered from 1. */
    uint32_t maps;       /* Byte offset of the stack map offsets from the layout start, or zero. */
    uint32_t code_offset;/* Byte offset from the layout start to the routine code, or zero for IR trace points. */
    uint32_t pc_table;   /* Byte offset from the layout start to the code-offset PC table, or zero. */
} FpnFrameLayout;

/* One entry in the shadow stack of native functions. */
typedef struct FpnFrame {
    struct FpnFrame *previous; /* Borrowed link to the caller frame. */
    uintptr_t *slots;          /* Borrowed array of machine words. */
    const uint8_t *references; /* One compiler-supplied reference flag per slot. */
    uint32_t count;            /* Extent of slots and references. */
    uint32_t safepoint;        /* Current stack map of the routine, or zero for the reference flags only. */
    struct Object *owners;    /* Newest independent owner in this frame. */
    struct Object *scoped;    /* Most recently registered scoped owner. */
    struct Object *discarded; /* Owners displaced by dictionary construction. */
    struct Object *releasing; /* Active path through an owned aggregate. */
    struct Object *returning; /* Rooted owner waiting to enter the caller. */
    const FpnFrameLayout *layout; /* Read-only generated routine metadata, or NULL for a root. */
    uint32_t instruction; /* Current function-local instruction. */
    uint32_t debug_line; /* Last source line seen by the debugger. */
    uint64_t debug_id; /* Session-local identity assigned when the frame is first observed. */
    const char *debug_file; /* Executable-owned source path of the last debug location. */
} FpnFrame;

/* The generated entry point of an FPAS routine. */
typedef uintptr_t (*FpnRoutine)(const uintptr_t *arguments, uintptr_t closure);

enum { FPN_STRING, FPN_ARRAY, FPN_RECORD, FPN_CLOSURE, FPN_VARIANT, FPN_REFERENCE_ARRAY, FPN_FILE, FPN_DICT,
       FPN_PLACE, FPN_BORROW, FPN_NUMBER };
enum { FPN_PLACE_ROOT, FPN_PLACE_SLOT, FPN_PLACE_KEY };
enum { FPN_DICT_KEY_SHIFT = 2 };
#define FPN_OWNED_SHAPE (UINT64_C(1) << 32)

/* Native runtime imports, in code generator order. */
#define FPN_RUNTIME_IMPORTS(X) \
    X(enter) X(leave) X(finish) X(string) X(join) X(make) X(get) X(tag) X(closure) X(enum_value) \
    X(push) X(pop) X(drop) X(raise) X(error) X(cstr) X(symbol) \
    X(start) X(arguments) X(length) X(utf8_bytes) X(bytes_slice) X(take) X(append_owned) X(host_call) \
    X(array_join) X(array_append_one) X(array_replace) X(array_update) X(global_start) \
    X(string_chr) X(string_at) X(compare_values) X(contains) X(dict_get) X(dict_key) X(dict_replace) X(field_replace) \
    X(place_root) X(place_extend) X(borrow_begin) X(borrow_load) X(borrow_store) X(borrow_end) \
    X(check_root) X(check_borrow) X(platform) X(executable_path) X(set_exit_code) \
    X(box_number) X(number_op) X(number_convert) X(number_compare) X(foreign_float) \
    X(poll) X(in_task) X(run_graph) X(run_batch) X(debug_start) X(debug_tick) \
    X(dict_try_get) X(dict_remove) X(array_slice) X(c_pointer_argument) X(c_pointer_result) X(c_float_argument) \
    X(raw_allocate) X(raw_free) X(raw_fail) X(use_runtime_hook) X(runtime_service) X(string_hash) X(string_from_utf8)

#endif
