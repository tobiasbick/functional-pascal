/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#include "host/catalog.h"

#include <string.h>

#include "host/catalog_shapes.h"

bool fpas_host_parallel_read(FpasHostOperation operation)
{
    return operation == FPAS_HOST_IO_ERROR_CODE || operation == FPAS_HOST_FS_READ || operation == FPAS_HOST_FS_STAT ||
           operation == FPAS_HOST_FS_LIST || operation == FPAS_HOST_FS_READ_LINK ||
           operation == FPAS_HOST_FS_RESOLVE_PATH || operation == FPAS_HOST_PROCESS_ENV ||
           operation == FPAS_HOST_PROCESS_WALL_CLOCK || operation == FPAS_HOST_FS_DIGEST ||
           operation == FPAS_HOST_BYTES_DIGEST || operation == FPAS_HOST_DIGEST_STEP;
}

bool fpas_host_filesystem(FpasHostOperation operation)
{
    return (operation >= FPAS_HOST_STREAM_SHARE && operation <= FPAS_HOST_STREAM_SHARED_CLOSE) ||
           (operation >= FPAS_HOST_STREAM_PAIR && operation <= FPAS_HOST_STREAM_CLOSE) ||
           operation == FPAS_HOST_FS_DIGEST ||
           (operation >= FPAS_HOST_FS_SHARE && operation <= FPAS_HOST_FS_WRITE_AT) ||
           (operation >= FPAS_HOST_FS_READ && operation <= FPAS_HOST_FS_DIR_DELETE) ||
           (operation >= FPAS_HOST_FS_OPEN_UNDER && operation <= FPAS_HOST_WATCH_RELEASE);
}

bool fpas_host_pipe(FpasHostOperation operation)
{
    return (operation >= FPAS_HOST_PIPE_LISTEN && operation <= FPAS_HOST_PIPE_RELEASE) ||
           (operation >= FPAS_HOST_PIPE_SHARE && operation <= FPAS_HOST_PIPE_SHARED_CLOSE);
}

bool fpas_host_process_async(FpasHostOperation operation)
{
    return (operation >= FPAS_HOST_PROCESS_SHARE && operation <= FPAS_HOST_PROCESS_OUTPUT) ||
           (operation >= FPAS_HOST_PROCESS_START && operation <= FPAS_HOST_PROCESS_RELEASE &&
            operation != FPAS_HOST_PROCESS_CLOCK) ||
           (operation >= FPAS_HOST_PROCESS_START_TERMINAL &&
            operation <= FPAS_HOST_PROCESS_START_REDIRECTED);
}

bool fpas_host_process_start(FpasHostOperation operation)
{
    return operation == FPAS_HOST_PROCESS_START ||
           operation == FPAS_HOST_PROCESS_START_TERMINAL ||
           operation == FPAS_HOST_PROCESS_START_REDIRECTED;
}

FpasHostOperation fpas_host_resource_release(FpasHostOperation operation)
{
    if (operation >= FPAS_HOST_CONSOLE_OPEN && operation <= FPAS_HOST_CONSOLE_RELEASE) {
        return FPAS_HOST_CONSOLE_RELEASE;
    }
    if (fpas_host_process_async(operation)) {
        return FPAS_HOST_PROCESS_RELEASE;
    }
    if (operation >= FPAS_HOST_SIGNAL_SUBSCRIBE && operation <= FPAS_HOST_SIGNAL_RELEASE) {
        return FPAS_HOST_SIGNAL_RELEASE;
    }
    if ((operation >= FPAS_HOST_STREAM_PAIR && operation <= FPAS_HOST_STREAM_CLOSE) ||
        (operation >= FPAS_HOST_STREAM_SHARE && operation <= FPAS_HOST_STREAM_SHARED_CLOSE)) {
        return FPAS_HOST_FS_READ_RELEASE;
    }
    if ((operation >= FPAS_HOST_FS_OPEN_UNDER && operation <= FPAS_HOST_FS_READ_RELEASE) ||
        (operation >= FPAS_HOST_FS_SHARE && operation <= FPAS_HOST_FS_WRITE_AT)) {
        return FPAS_HOST_FS_READ_RELEASE;
    }
    if (operation >= FPAS_HOST_FS_TEMP_CREATE && operation <= FPAS_HOST_FS_TEMP_RELEASE) {
        return FPAS_HOST_FS_TEMP_RELEASE;
    }
    if (operation >= FPAS_HOST_FS_DIR_OPEN && operation <= FPAS_HOST_FS_DIR_RELEASE) {
        return FPAS_HOST_FS_DIR_RELEASE;
    }
    if (operation == FPAS_HOST_FS_TRY_LOCK || operation == FPAS_HOST_FS_LOCK_RELEASE) {
        return FPAS_HOST_FS_LOCK_RELEASE;
    }
    if (operation >= FPAS_HOST_WATCH_OPEN && operation <= FPAS_HOST_WATCH_RELEASE) {
        return FPAS_HOST_WATCH_RELEASE;
    }
    if (fpas_host_pipe(operation)) {
        return FPAS_HOST_PIPE_RELEASE;
    }
    if (operation == FPAS_HOST_TLS_UPGRADE || operation == FPAS_HOST_TLS_ACCEPT) {
        return FPAS_HOST_TCP_RELEASE_STREAM;
    }
    if (operation >= FPAS_HOST_TLS_CONNECT && operation <= FPAS_HOST_TLS_RELEASE) {
        return FPAS_HOST_TLS_RELEASE;
    }
    if (operation >= FPAS_HOST_UDP_BIND && operation <= FPAS_HOST_UDP_RELEASE) {
        return FPAS_HOST_UDP_RELEASE;
    }
    if (operation >= FPAS_HOST_TCP_LISTEN && operation <= FPAS_HOST_TCP_RELEASE_STREAM) {
        switch (operation) {
        case FPAS_HOST_TCP_LISTEN:
        case FPAS_HOST_TCP_ACCEPT:
        case FPAS_HOST_TCP_PORT:
        case FPAS_HOST_TCP_RELEASE_LISTENER:
            return FPAS_HOST_TCP_RELEASE_LISTENER;
        default:
            return FPAS_HOST_TCP_RELEASE_STREAM;
        }
    }
    return FPAS_HOST_UNKNOWN;
}

bool fpas_host_acquire(FpasHostOperation operation)
{
    return fpas_host_acquire_from_resource(operation) || fpas_host_process_start(operation) ||
           operation == FPAS_HOST_SIGNAL_SUBSCRIBE ||
           operation == FPAS_HOST_CONSOLE_OPEN ||
           operation == FPAS_HOST_STREAM_PAIR || operation == FPAS_HOST_FS_OPEN_READ ||
           operation == FPAS_HOST_FS_TEMP_CREATE || operation == FPAS_HOST_FS_DIR_OPEN ||
           operation == FPAS_HOST_FS_TRY_LOCK || operation == FPAS_HOST_WATCH_OPEN ||
           operation == FPAS_HOST_PIPE_LISTEN || operation == FPAS_HOST_PIPE_CONNECT ||
           operation == FPAS_HOST_TCP_LISTEN || operation == FPAS_HOST_TCP_CONNECT ||
           operation == FPAS_HOST_UDP_BIND || operation == FPAS_HOST_TLS_CONNECT;
}

bool fpas_host_acquire_from_resource(FpasHostOperation operation)
{
    return operation == FPAS_HOST_STREAM_END || operation == FPAS_HOST_FS_OPEN_UNDER ||
           operation == FPAS_HOST_PIPE_ACCEPT ||
           operation == FPAS_HOST_TCP_SHARED_ACCEPT || operation == FPAS_HOST_TCP_ACCEPT ||
           operation == FPAS_HOST_TLS_UPGRADE || operation == FPAS_HOST_TLS_ACCEPT;
}

bool fpas_host_release(FpasHostOperation operation)
{
    return operation != FPAS_HOST_UNKNOWN && operation == fpas_host_resource_release(operation);
}

static bool matches_name(const FpasProgram *program, uint32_t name, const char *expected)
{
    if (expected == NULL || name >= program->string_count) {
        return false;
    }
    FpasString string = program->strings[name];
    size_t length = strlen(expected);
    return string.bytes != NULL && string.length == length && memcmp(string.bytes, expected, length) == 0;
}

FpasHostOperation fpas_host_import_operation(const FpasProgram *program, size_t import)
{
    if (import >= program->import_count || program->imports[import].version != FPAS_HOST_API_VERSION) {
        return FPAS_HOST_UNKNOWN;
    }
    uint32_t name = program->imports[import].name;
    for (FpasHostOperation op = FPAS_HOST_CONSOLE_WRITE; op < FPAS_HOST_OPERATION_COUNT; ++op) {
        if (matches_name(program, name, catalog[op].name)) {
            return op;
        }
    }
    return FPAS_HOST_UNKNOWN;
}

typedef struct {
    const FpasProgram *program;
    FpasTypeId nominal[HOST_NOMINAL_COUNT];
} Bindings;

static bool matches_type(Bindings *bindings, FpasTypeId id, uint8_t shape);

static bool matches_record(Bindings *bindings, const FpasTypeDescriptor *type, const char *name,
                            size_t count, const char *const *names, const uint8_t *shapes)
{
    if (type->kind != FPAS_TYPE_KIND_RECORD || type->as.record.release_index != 0 ||
        type->as.record.field_count != count || !matches_name(bindings->program, type->as.record.name, name)) {
        return false;
    }
    for (size_t index = 0; index < count; ++index) {
        FpasField field = type->as.record.fields[index];
        if (!matches_name(bindings->program, field.name, names[index]) || !matches_type(bindings, field.type, shapes[index])) {
            return false;
        }
    }
    return true;
}

static bool matches_error(const FpasProgram *program, const FpasTypeDescriptor *type, uint8_t shape)
{
    static const char *const io_names[] = {"NotFound", "AccessDenied", "Limit", "Timeout", "Other",
                                       "AlreadyExists", "NotEmpty", "WrongType", "CrossDevice", "InvalidPath", "InvalidText",
                                       "Busy", "DiskFull", "TerminalInputRequired",
                           "TerminalOutputRequired", "TerminalInputAndOutputRequired"};
    static const char *const socket_names[] = {"ConnectionRefused", "AccessDenied", "Limit", "Timeout", "Other",
        "AddressInUse", "ConnectionClosed", "Unreachable", "InvalidAddress", "Busy"};
    static const char *const tls_names[] = {"Transport", "Certificate", "Limit", "Timeout", "Protocol",
        "Closed", "Truncated", "Unavailable", "InvalidEndpoint", "InvalidName", "Other", "Busy"};
    const char *const *names = io_names;
    size_t count = sizeof(io_names) / sizeof(*io_names);
    const char *family = "IoError";
    if (shape == HOST_SOCKET_ERROR) {
        names = socket_names;
        count = sizeof(socket_names) / sizeof(*socket_names);
        family = "SocketError";
    } else if (shape == HOST_TLS_ERROR) {
        names = tls_names;
        count = sizeof(tls_names) / sizeof(*tls_names);
        family = "TlsError";
    }
    if (type->kind != FPAS_TYPE_KIND_ENUM || type->as.sum.flavor != 2 ||
        type->as.sum.count != count ||
        !matches_name(program, type->as.sum.name, family)) {
        return false;
    }
    for (size_t index = 0; index < type->as.sum.count; ++index) {
        const FpasVariant *variant = &type->as.sum.variants[index];
        if (variant->field_count != 0 || !matches_name(program, variant->name, names[index])) {
            return false;
        }
    }
    return true;
}

static bool matches_nominal(Bindings *bindings, const FpasTypeDescriptor *type, uint8_t shape)
{
    switch (shape) {
    case HOST_IO_ERROR:
    case HOST_SOCKET_ERROR:
    case HOST_TLS_ERROR:
        return matches_error(bindings->program, type, shape);
    case HOST_PROCESS_EVENT: {
        static const char *const names[] = {"Kind", "Code", "Bytes"};
        static const uint8_t shapes[] = {FPAS_TYPE_INT64, FPAS_TYPE_INT64, HOST_BYTES};
        return matches_record(bindings, type, "ProcessEvent", 3, names, shapes);
    }
    case HOST_PROCESS:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "Process") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_PROCESS_RELEASE;
    case HOST_FILE_READER:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "FileReader") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_FS_READ_RELEASE;
    case HOST_TEMPORARY:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "TemporaryEntry") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_FS_TEMP_RELEASE;
    case HOST_DIRECTORY_WATCH:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "DirectoryWatch") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_WATCH_RELEASE;
    case HOST_PIPE:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "Pipe") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_PIPE_RELEASE;
    case HOST_FILE_LOCK:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "FileLock") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_FS_LOCK_RELEASE;
    case HOST_DIRECTORY_CURSOR:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "DirectoryCursor") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_FS_DIR_RELEASE;
    case HOST_TERMINAL:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "Terminal") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_CONSOLE_RELEASE;
    case HOST_SIGNAL_SUBSCRIPTION:
        return fpas_host_resource(type) &&
               matches_name(bindings->program, type->as.resource.name, "SignalSubscription") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_SIGNAL_RELEASE;
    case HOST_TCP_LISTENER:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "TcpListener") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_TCP_RELEASE_LISTENER;
    case HOST_TCP_STREAM:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "TcpStream") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_TCP_RELEASE_STREAM;
    case HOST_UDP_SOCKET:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "UdpSocket") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_UDP_RELEASE;
    case HOST_TLS_STREAM:
        return fpas_host_resource(type) && matches_name(bindings->program, type->as.resource.name, "TlsStream") &&
               fpas_host_import_operation(bindings->program, type->as.resource.release_import) ==
               FPAS_HOST_TLS_RELEASE;
    default:
        return false;
    }
}

static bool matches_type(Bindings *bindings, FpasTypeId id, uint8_t shape)
{
    if (shape <= FPAS_TYPE_STRING) {
        return id == shape;
    }
    const FpasProgram *program = bindings->program;
    const FpasTypeDescriptor *type = fpas_type_descriptor(program->types, program->type_count, id);
    if (type == NULL) {
        return false;
    }
    if (shape == HOST_BYTES || shape == HOST_STRINGS || shape == HOST_UINT64S) {
        FpasTypeId element = shape == HOST_BYTES ? FPAS_TYPE_UINT8 :
                               shape == HOST_STRINGS ? FPAS_TYPE_STRING : FPAS_TYPE_UINT64;
        return type->kind == FPAS_TYPE_KIND_ARRAY && type->as.element == element;
    }

    FpasTypeId *canonical = &bindings->nominal[shape - HOST_IO_ERROR];
    if (*canonical != 0) {
        return *canonical == id;
    }
    if (!matches_nominal(bindings, type, shape)) {
        return false;
    }
    *canonical = id;
    return true;
}

static bool matches_signature(Bindings *bindings, const FpasSignature *signature, const ImportShape *shape)
{
    if (signature->parameter_count != shape->count) {
        return false;
    }
    for (uint32_t index = 0; index < shape->count; ++index) {
        if (fpas_parameter_mode(signature, index) != shape->modes[index] ||
            !matches_type(bindings, signature->parameter_types[index], shape->parameters[index])) {
            return false;
        }
    }
    if (shape->result == FPAS_TYPE_VOID) {
        return signature->result_type == FPAS_TYPE_VOID;
    }
    const FpasProgram *program = bindings->program;
    const FpasTypeDescriptor *type =
        fpas_type_descriptor(program->types, program->type_count, signature->result_type);
    uint8_t error = HOST_IO_ERROR;
    if (shape == &catalog[FPAS_HOST_TCP_SHARE_LISTENER] || shape == &catalog[FPAS_HOST_TCP_SHARED_ACCEPT] ||
        (shape >= &catalog[FPAS_HOST_TCP_LISTEN] && shape <= &catalog[FPAS_HOST_UDP_RELEASE]) ||
        (shape >= &catalog[FPAS_HOST_TCP_SHARE] && shape <= &catalog[FPAS_HOST_UDP_SHARED_RECEIVE])) {
        error = HOST_SOCKET_ERROR;
    } else if ((shape >= &catalog[FPAS_HOST_TLS_CONNECT] && shape <= &catalog[FPAS_HOST_TLS_RELEASE]) ||
               shape == &catalog[FPAS_HOST_TLS_ACCEPT] || shape == &catalog[FPAS_HOST_TLS_UPGRADE] ||
               (shape >= &catalog[FPAS_HOST_TLS_SHARE] && shape <= &catalog[FPAS_HOST_TLS_SHARED_WRITE])) {
        error = HOST_TLS_ERROR;
    }
    return type != NULL && type->kind == FPAS_TYPE_KIND_RESULT &&
           matches_type(bindings, type->as.pair.first, shape->result) &&
           matches_type(bindings, type->as.pair.second, error);
}

/* Accept every catalog host resource recorded while import signatures were matched. */
static bool known_host_resource(const Bindings *bindings, FpasTypeId type)
{
    static const uint8_t shapes[] = {
        HOST_PROCESS, HOST_FILE_READER, HOST_TEMPORARY, HOST_DIRECTORY_CURSOR,
        HOST_FILE_LOCK, HOST_DIRECTORY_WATCH, HOST_PIPE, HOST_TERMINAL,
        HOST_SIGNAL_SUBSCRIPTION, HOST_TCP_LISTENER, HOST_TCP_STREAM,
        HOST_UDP_SOCKET, HOST_TLS_STREAM
    };
    for (size_t index = 0; index < sizeof shapes / sizeof shapes[0]; ++index)
        if (bindings->nominal[shapes[index] - HOST_IO_ERROR] == type)
            return true;
    return false;
}

static FpasDiagnostic invalid(const char *message)
{
    return (FpasDiagnostic){FPAS_INVALID_PROGRAM, FPAS_NO_INDEX, FPAS_NO_INSTRUCTION, message, NULL};
}

/* Booleans and addresses cross the C boundary only from runtime routines, which the verifier checks. */
static bool c_scalar(const FpasProgram *program, FpasTypeId type)
{
    return type == FPAS_TYPE_BOOLEAN || type == FPAS_TYPE_ADDRESS ||
           (type >= FPAS_TYPE_INT8 && type <= FPAS_TYPE_INT64) ||
           (type >= FPAS_TYPE_UINT8 && type <= FPAS_TYPE_UINT64) ||
           type == FPAS_TYPE_FLOAT32 || type == FPAS_TYPE_FLOAT64 ||
           fpas_c_pointer_type(fpas_type_descriptor(program->types, program->type_count, type)) ||
           fpas_c_option_pointer_type(program->types, program->type_count, type);
}

static bool c_signature(const FpasProgram *program, const FpasSignature *signature)
{
    if (signature->result_type != FPAS_TYPE_VOID && !c_scalar(program, signature->result_type)) {
        return false;
    }
    for (uint32_t index = 0; index < signature->parameter_count; ++index) {
        FpasTypeId type = signature->parameter_types[index];
        if (fpas_parameter_mode(signature, index) != FPAS_MODE_VALUE ||
            (type != FPAS_TYPE_STRING && !c_scalar(program, type))) {
            return false;
        }
    }
    return true;
}

static bool c_name(const FpasProgram *program, uint32_t index)
{
    if (index >= program->string_count) {
        return false;
    }
    FpasString name = program->strings[index];
    return name.bytes != NULL && name.length != 0 && memchr(name.bytes, '\0', name.length) == NULL;
}

FpasDiagnostic fpas_verify_host_catalog(const FpasProgram *program)
{
    Bindings bindings = {.program = program};
    for (size_t index = 0; index < program->import_count; ++index) {
        FpasHostOperation operation = fpas_host_import_operation(program, index);
        if (operation == FPAS_HOST_UNKNOWN) {
            return invalid("Unknown host import name or API version");
        }
        uint32_t signature = program->imports[index].signature;
        if (signature >= program->type_count || !fpas_callable_type(&program->types[signature]) ||
            !matches_signature(&bindings, &program->types[signature].as.callable, &catalog[operation])) {
            return invalid("Host import signature does not match the catalog");
        }
    }
    for (size_t index = 0; index < program->c_library_count; ++index) {
        const FpasCLibrary *library = &program->c_libraries[index];
        if (!c_name(program, library->name) || library->file_count == 0 || library->files == NULL) {
            return invalid("Invalid C library descriptor");
        }
        for (uint32_t file = 0; file < library->file_count; ++file) {
            uint32_t os = library->files[file].os;
            if (os < FPAS_OS_WINDOWS || os > FPAS_OS_MACOS || !c_name(program, library->files[file].file)) {
                return invalid("Invalid C library file");
            }
        }
    }
    for (size_t index = 0; index < program->c_import_count; ++index) {
        FpasCImport import = program->c_imports[index];
        if (import.library >= program->c_library_count || !c_name(program, import.symbol) ||
            import.signature >= program->type_count || !fpas_callable_type(&program->types[import.signature]) ||
            !c_signature(program, &program->types[import.signature].as.callable)) {
            return invalid("Invalid C import symbol or signature");
        }
    }
    for (size_t index = 0; index < program->type_count; ++index) {
        FpasTypeId type = (FpasTypeId)(index + FPAS_FIRST_DESCRIPTOR);
        if (fpas_host_resource(&program->types[index]) && !known_host_resource(&bindings, type))
            return invalid("Host resource descriptor does not match a catalog resource type");
    }
    return (FpasDiagnostic){.function = FPAS_NO_INDEX, .instruction = FPAS_NO_INSTRUCTION};
}
