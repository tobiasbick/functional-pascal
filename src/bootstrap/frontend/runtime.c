/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#include "frontend/parser.h"
#include "ir/runtime_entries.h"

#include <string.h>

const char *runtime_annotation(const Parser *p, const Expr *expr)
{
    if (expr->kind != EX_FIELD || expr->left->kind != EX_NAME)
        return NULL;
    const Import *import = find_import(p->unit, expr->left->name);
    return import && import->kind == UNIT_RUNTIME ? spelling(p->c, expr->name) : NULL;
}

static uint32_t entry_id(const char *name)
{
    static const char *const entries[FPAS_RUNTIME_ENTRY_MAX + 1] = {
        NULL, "raw_allocate", "raw_free", "set_exit_code",
        "owner_attach", "owner_detach", "owner_start_release",
        "owner_next_release", "value_initialize", "value_join", "string_length", "string_span", "host_bytes",
        "task_cancelled", "foreign_float", "box_number", "borrow_conflicts", "borrow_end", "borrow_unwind",
        "borrow_register", "managed_value", "managed_dictionary", "managed_place",
        "managed_intern", "managed_scope", "managed_frame", "managed_read", "managed_host", "managed_task",
        "task_poll", "managed_number", "cstr", "c_float_argument", "c_pointer_argument", "c_pointer_result",
        "c_symbol", "c_libraries_close", "debug_session", "process", "resolve_object"
    };
    for (uint32_t i = 1; i <= FPAS_RUNTIME_ENTRY_MAX; ++i)
        if (entries[i] && strcmp(entries[i], name) == 0)
            return i;
    return 0;
}

uint32_t runtime_annotation_flags(Parser *p, const AnnotationList *list)
{
    bool routine = false;
    uint32_t id = 0;
    for (Id i = 0; list && i < list->items.count; ++i) {
        const AnnotationMark *mark = &list->items.data[i];
        const char *name = runtime_annotation(p, mark->name);
        if (!name)
            continue;
        if (strcmp(name, "Routine") == 0) {
            if (routine || mark->arguments.count)
                fail(p->c, mark->pos, "Runtime.Routine takes no arguments and can occur once");
            routine = true;
        } else if (strcmp(name, "Entry") == 0) {
            if (id || mark->arguments.count != 1)
                fail(p->c, mark->pos, "Runtime.Entry requires one entry name");
            Argument arg = mark->arguments.data[0];
            if (arg.name != NONE || arg.borrow || arg.value->kind != EX_TEXT)
                fail(p->c, mark->pos, "Runtime.Entry requires a string literal");
            id = entry_id(spelling(p->c, arg.value->name));
            if (!id)
                fail(p->c, mark->pos, "Unknown runtime entry");
        } else {
            fail(p->c, mark->pos, "Unknown runtime annotation %s", name);
        }
    }
    if (id && !routine)
        fail(p->c, list->pos, "Runtime.Entry needs Runtime.Routine");
    return routine ? FPAS_FUNCTION_RUNTIME | (id << FPAS_RUNTIME_ENTRY_SHIFT) : 0;
}
