/* [Documentation](../../docs/pascal/program-structure/build/bootstrap-source.md#entry-and-state) */

#include "compiler.h"
#include "host/catalog.h"

static void host_import(Compiler *c, const char *name, Id result, const Id *types, size_t count)
{
    Function fn = {.result = result};
    for (size_t i = 0; i < count; ++i)
        PUSH(c, fn.parameters, ((Field){.type = types[i]}));
    FpasImport entry = {name_id(c, name), signature(c, &fn), FPAS_HOST_API_VERSION};
    PUSH(c, c->imports, entry);
}

void initialize_prelude(Compiler *c)
{
    c->bytes = compound(c, TY_ARRAY, TY_BYTE, 0);
    c->strings_type = compound(c, TY_ARRAY, TY_STRING, 0);
    Type *io = allocate(c, 1, sizeof(*io));
    io->kind = TY_ENUM;
    io->name = name_id(c, "IoError");
    io->error = true;
    const char *names[] = {"NotFound", "AccessDenied", "Limit", "Timeout", "Other",
                           "AlreadyExists", "NotEmpty", "WrongType", "CrossDevice", "InvalidPath", "InvalidText",
                           "Busy", "DiskFull", "TerminalInputRequired",
                           "TerminalOutputRequired", "TerminalInputAndOutputRequired"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
        PUSH(c, io->variants, ((Variant){.name = name_id(c, names[i]), .message = NONE}));
    Id error = add_type(c, io);
    c->read_result = compound(c, TY_RESULT, c->bytes, error);
    c->write_result = compound(c, TY_RESULT, TY_UINT, error);
    c->path_result = compound(c, TY_RESULT, TY_STRING, error);
    c->list_result = compound(c, TY_RESULT, c->strings_type, error);
    host_import(c, "fs.read", c->read_result, (Id[]){TY_STRING}, 1);
    host_import(c, "fs.write", c->write_result, (Id[]){TY_STRING, c->bytes, TY_UINT}, 3);
    host_import(c, "fs.resolve_path", c->path_result, (Id[]){TY_STRING, TY_BOOL}, 2);
    host_import(c, "fs.list", c->list_result, (Id[]){TY_STRING}, 1);
}
