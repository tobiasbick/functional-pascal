/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"
#include "bootstrap_layout.h"

#include <string.h>

typedef struct {
    const char *name;
    uint16_t opcode;
    Id result;
    Id arguments[4];
    unsigned count;
    unsigned selector;
    const char *names[4];
} MemoryCall;

#define ATOMIC_CALLS(suffix, type) \
    {"AtomicLoad" suffix, FPAS_OP_ATOMIC, type, {TY_ADDRESS, TY_UINT}, 2, FPAS_ATOMIC_LOAD, {"Base", "Offset"}}, \
    {"AtomicStore" suffix, FPAS_OP_ATOMIC, TY_VOID, {TY_ADDRESS, TY_UINT, type}, 3, FPAS_ATOMIC_STORE, {"Base", "Offset", "Value"}}, \
    {"AtomicExchange" suffix, FPAS_OP_ATOMIC, type, {TY_ADDRESS, TY_UINT, type}, 3, FPAS_ATOMIC_EXCHANGE, {"Base", "Offset", "Value"}}, \
    {"AtomicCompareExchange" suffix, FPAS_OP_ATOMIC, type, {TY_ADDRESS, TY_UINT, type, type}, 4, FPAS_ATOMIC_COMPARE_EXCHANGE, \
        {"Base", "Offset", "Expected", "Desired"}}, \
    {"AtomicFetchAdd" suffix, FPAS_OP_ATOMIC, type, {TY_ADDRESS, TY_UINT, type}, 3, FPAS_ATOMIC_FETCH_ADD, {"Base", "Offset", "Delta"}}

static const MemoryCall memory_calls[] = {
    ATOMIC_CALLS("I32", FPAS_TYPE_INT32),
    ATOMIC_CALLS("I64", FPAS_TYPE_INT64),
    ATOMIC_CALLS("U32", FPAS_TYPE_UINT32),
    ATOMIC_CALLS("U64", FPAS_TYPE_UINT64),
    {"AtomicFence", FPAS_OP_ATOMIC, TY_VOID, {0}, 0, FPAS_ATOMIC_FENCE, {0}},
    {"CpuPause", FPAS_OP_ATOMIC, TY_VOID, {0}, 0, FPAS_CPU_PAUSE, {0}},
    {"Allocate", FPAS_OP_ALLOC, TY_ADDRESS, {TY_UINT}, 1, 0, {"Bytes"}},
    {"Free", FPAS_OP_FREE, TY_VOID, {TY_ADDRESS}, 1, 0, {"Base"}},
    {"LoadU64", FPAS_OP_LOAD_U64, TY_UINT, {TY_ADDRESS, TY_UINT}, 2, 0, {"Base", "Offset"}},
    {"LoadU8", FPAS_OP_LOAD_U8, TY_BYTE, {TY_ADDRESS, TY_UINT}, 2, 0, {"Base", "Offset"}},
    {"LoadAddress", FPAS_OP_LOAD_ADDRESS, TY_ADDRESS, {TY_ADDRESS, TY_UINT}, 2, 0, {"Base", "Offset"}},
    {"StoreU64", FPAS_OP_STORE_U64, TY_VOID, {TY_ADDRESS, TY_UINT, TY_UINT}, 3, 0, {"Base", "Offset", "Value"}},
    {"StoreU8", FPAS_OP_STORE_U8, TY_VOID, {TY_ADDRESS, TY_UINT, TY_BYTE}, 3, 0, {"Base", "Offset", "Value"}},
    {"StoreAddress", FPAS_OP_STORE_ADDRESS, TY_VOID, {TY_ADDRESS, TY_UINT, TY_ADDRESS}, 3, 0, {"Base", "Offset", "Value"}},
    {"AddressBits", FPAS_OP_CONVERT, TY_UINT, {TY_ADDRESS}, 1, 0, {"Value"}},
    {"AddressFromBits", FPAS_OP_CONVERT, TY_ADDRESS, {TY_UINT}, 1, 0, {"Bits"}},
    {"Zero", FPAS_OP_ZERO_MEMORY, TY_VOID, {TY_ADDRESS, TY_UINT}, 2, 0, {"Base", "Bytes"}},
    {"Copy", FPAS_OP_COPY_MEMORY, TY_VOID, {TY_ADDRESS, TY_ADDRESS, TY_UINT}, 3, 0, {"Destination", "Source", "Bytes"}},
    {"Service", FPAS_OP_RUNTIME_SERVICE, TY_UINT, {TY_UINT, TY_UINT, TY_UINT, TY_UINT}, 4, 0, {"Operation", "First", "Second", "Third"}},
    {"Text", FPAS_OP_STATIC_TEXT, TY_ADDRESS, {TY_STRING}, 1, 0, {"Literal"}},
    {"Callback", FPAS_OP_RUNTIME_CALLBACK, TY_ADDRESS, {0}, 1, 0, {"Routine"}},
    {"Sse32", FPAS_OP_SSE32, TY_UINT, {TY_UINT, TY_UINT, TY_UINT}, 3, 0, {"Operation", "Left", "Right"}},
    {"Invoke", FPAS_OP_INVOKE_NATIVE, TY_UINT, {TY_ADDRESS, TY_ADDRESS, TY_UINT}, 3, 0, {"Code", "Arguments", "Closure"}},
    {"Stack", FPAS_OP_RUNTIME_STACK, TY_ADDRESS, {TY_UINT}, 1, 0, {"Bytes"}},
    {"StaticStorage", FPAS_OP_RUNTIME_IMAGE, TY_ADDRESS, {TY_UINT}, 1, FPAS_IMAGE_STORAGE, {"Bytes"}},
    {"Bindings", FPAS_OP_RUNTIME_IMAGE, TY_ADDRESS, {0}, 0, FPAS_IMAGE_BINDINGS, {0}},
    {"InheritedEnvironment", FPAS_OP_RUNTIME_IMAGE, TY_ADDRESS, {0}, 0, FPAS_IMAGE_ENVIRONMENT, {0}},
    {"CurrentFiber", FPAS_OP_RUNTIME_IMAGE, TY_ADDRESS, {0}, 0, FPAS_IMAGE_CURRENT_FIBER, {0}},
    {"ExecutionCells", FPAS_OP_RUNTIME_IMAGE, TY_ADDRESS, {0}, 0, FPAS_IMAGE_EXECUTION_CELLS, {0}},
    {"FramePointer", FPAS_OP_RUNTIME_IMAGE, TY_ADDRESS, {0}, 0, FPAS_IMAGE_FRAME_POINTER, {0}}
};
#undef ATOMIC_CALLS

static const Import *alias(Generator *g, const Expr *expr)
{
    if (expr->kind != EX_FIELD || expr->left->kind != EX_NAME)
        return NULL;
    return find_import(g->unit, expr->left->name);
}

Id runtime_constant(Generator *g, const Expr *expr, uint64_t *value)
{
    const Import *import = alias(g, expr);
    if (!import)
        return NONE;
    const char *name = spelling(g->c, expr->name);
    if (import->kind == UNIT_MEMORY && strcmp(name, "NullAddress") == 0) {
        *value = 0;
        return TY_ADDRESS;
    }
    if (import->kind != UNIT_LAYOUT)
        return NONE;
    for (size_t i = 0; i < sizeof(runtime_layout) / sizeof(*runtime_layout); ++i) {
        if (strcmp(runtime_layout[i].name, name) == 0) {
            *value = runtime_layout[i].value;
            return TY_UINT;
        }
    }
    fail(g->c, expr->pos, "Unknown runtime layout constant %s", name);
}

static const MemoryCall *memory_call(Generator *g, Expr *call)
{
    const Import *import = alias(g, call->left);
    if (!import || (import->kind != UNIT_MEMORY && import->kind != UNIT_CODEGEN))
        return NULL;
    const char *name = spelling(g->c, call->left->name);
    if (import->kind == UNIT_CODEGEN) {
        static const MemoryCall objects = {"Objects", FPAS_OP_OBJECT_BUNDLE, TY_ADDRESS, {0}, 0, 0, {0}};
        if (strcmp(name, objects.name) != 0)
            fail(g->c, call->pos, "Expected Compiler.Native.Objects");
        return &objects;
    }
    for (size_t i = 0; i < sizeof(memory_calls) / sizeof(*memory_calls); ++i)
        if (strcmp(memory_calls[i].name, name) == 0)
            return &memory_calls[i];
    fail(g->c, call->pos, "Unknown runtime memory function %s", name);
}

Id runtime_call_type(Generator *g, Expr *call)
{
    const MemoryCall *entry = memory_call(g, call);
    return entry ? entry->result : NONE;
}

static Id callback(Generator *g, Expr *argument)
{
    Reference ref = reference(g, argument);
    if (ref.kind != REF_ROUTINE)
        fail(g->c, argument->pos, "Callback needs a runtime routine");
    Function *definition = g->c->routine_symbols.data[ref.id];
    Function *fn = register_unit_routine(g, definition);
    if (!fn->runtime_flags)
        fail(g->c, argument->pos, "Callback needs a runtime routine");
    return fn->index;
}

static Id text(Generator *g, Expr *argument)
{
    if (argument->kind != EX_TEXT)
        fail(g->c, argument->pos, "Text needs a string literal");
    if (!g->c->strings.data[argument->name].usable_name)
        fail(g->c, argument->pos, "Text needs a nonempty string literal without NUL");
    return argument->name;
}

static Id sse_operation(Generator *g, Expr *argument)
{
    if (argument->kind == EX_INT) {
        switch (argument->integer) {
        case 0: case FPAS_OP_ADD: case FPAS_OP_SUB: case FPAS_OP_MUL: case FPAS_OP_DIV:
            return (Id)argument->integer;
        default: break;
        }
    }
    fail(g->c, argument->pos, "Sse32 operation must be 0, 2, 17, 18, or 19");
}

Value compile_runtime_call(Generator *g, Expr *call)
{
    const MemoryCall *entry = memory_call(g, call);
    if (!entry)
        return (Value){NONE, NONE};
    if (call->arguments.count != entry->count)
        fail(g->c, call->pos, "Wrong number of runtime memory arguments");
    Value result = entry->result == TY_VOID ? (Value){TY_VOID, NONE} : slot(g, entry->result);
    Id arguments[4] = {0};
    Id base = 0;
    bool window = entry->opcode == FPAS_OP_RUNTIME_SERVICE || entry->opcode == FPAS_OP_ATOMIC;
    if (window && entry->count) {
        base = g->fn->registers.count;
        for (unsigned i = 0; i < entry->count; ++i)
            (void)reg(g, entry->arguments[i], FPAS_ROLE_VALUE);
    }
    bool used[4] = {false};
    Field fields[4] = {0};
    Id next = 0;
    for (Id i = 0; i < entry->count; ++i)
        fields[i].name = name_id(g->c, entry->names[i]);
    for (Id written = 0; written < entry->count; ++written) {
        Argument argument = call->arguments.data[written];
        Id i = argument_index(g->c, argument, next, fields, entry->count);
        if (used[i])
            fail(g->c, argument.value->pos, "Duplicate runtime memory argument");
        used[i] = true;
        while (next < entry->count && used[next])
            ++next;
        if (entry->opcode == FPAS_OP_STATIC_TEXT)
            arguments[i] = text(g, argument.value);
        else if (entry->opcode == FPAS_OP_RUNTIME_CALLBACK)
            arguments[i] = callback(g, argument.value);
        else if (entry->opcode == FPAS_OP_RUNTIME_STACK || entry->opcode == FPAS_OP_RUNTIME_IMAGE) {
            Expr *size = argument.value;
            if (size->kind != EX_INT || size->integer == 0 ||
                size->integer > FPAS_RUNTIME_STACK_LIMIT || size->integer % 8 != 0) {
                fail(g->c, size->pos, "%s needs an integer literal from 8 to 16384 divisible by eight",
                     entry->opcode == FPAS_OP_RUNTIME_STACK ? "Stack" : "StaticStorage");
            }
            arguments[i] = (Id)size->integer;
        } else if (entry->opcode == FPAS_OP_SSE32 && i == 0)
            arguments[i] = sse_operation(g, argument.value);
        else {
            Id type = entry->arguments[i] == NONE ? g->c->bytes : entry->arguments[i];
            arguments[i] = evaluate(g, argument.value, type).reg;
        }
        if (window)
            EMIT(g, COPY, base + i, arguments[i], 0, 0);
    }
    if (entry->opcode == FPAS_OP_RUNTIME_SERVICE)
        EMIT(g, RUNTIME_SERVICE, result.reg, base, 0, 0);
    else if (entry->opcode == FPAS_OP_ATOMIC)
        EMIT(g, ATOMIC, result.reg, base, entry->count, entry->selector);
    else if (entry->opcode == FPAS_OP_RUNTIME_IMAGE)
        EMIT(g, RUNTIME_IMAGE, result.reg, entry->selector, arguments[0], 0);
    else if (entry->opcode == FPAS_OP_SSE32)
        EMIT(g, SSE32, result.reg, arguments[1], arguments[2], arguments[0]);
    else if (result.type == TY_VOID)
        instruction(g, entry->opcode, arguments[0], arguments[1], arguments[2], 0);
    else
        instruction(g, entry->opcode, result.reg, arguments[0], arguments[1], arguments[2]);
    return result;
}
