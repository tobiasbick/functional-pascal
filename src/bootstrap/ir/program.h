/* [Documentation](../../../docs/pascal/program-structure/compiler/compiler-ir.md) */

#ifndef FPAS_PROGRAM_H
#define FPAS_PROGRAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "runtime_entries.h"

/* Byte budget for verifier scratch storage. */
#define FPAS_METADATA_LIMIT ((size_t)128 * 1024 * 1024)
/* Sentinel for unavailable host-sized diagnostic coordinates. */
#define FPAS_NO_INDEX SIZE_MAX
/* Diagnostic has no instruction position. */
#define FPAS_NO_INSTRUCTION FPAS_NO_INDEX
/* Sentinel for an absent compiler IR-sized index. */
#define FPAS_NONE UINT32_MAX
/* Maximum serialized image size in bytes. */
#define FPAS_MAX_IMAGE_SIZE ((size_t)64 * 1024 * 1024)

enum {
    /* Encoded native trace entry size in bytes. */
    FPAS_WIRE_TRACE_SIZE = 16,
    /* Encoded debugger binding size in bytes. */
    FPAS_WIRE_DEBUG_SIZE = 20,
    /* First type ID in the decoded descriptor table. */
    FPAS_FIRST_DESCRIPTOR = 20
};

/* Typed operations verified before code generation. */
typedef enum {
    FPAS_OP_LOAD_CONST = 1,
    FPAS_OP_ADD = 2,
    FPAS_OP_RETURN = 3,
    FPAS_OP_COPY = 4,
    FPAS_OP_RETURN_VOID = 5,
    FPAS_OP_JUMP = 6,
    FPAS_OP_BRANCH = 7,
    FPAS_OP_CALL = 8,
    FPAS_OP_CALL_VALUE = 9,
    FPAS_OP_HOST_CALL = 10,
    FPAS_OP_CLEAR = 11,
    FPAS_OP_GENERATE_PARALLEL = 12,
    FPAS_OP_NEG = 16,
    FPAS_OP_SUB = 17,
    FPAS_OP_MUL = 18,
    FPAS_OP_DIV = 19,
    FPAS_OP_IDIV = 20,
    FPAS_OP_MOD = 21,
    FPAS_OP_CONVERT = 22,
    FPAS_OP_COMPARE = 23,
    FPAS_OP_BOOL_NOT = 24,
    FPAS_OP_MAKE_AGGREGATE = 32,
    FPAS_OP_MAKE_VARIANT = 33,
    FPAS_OP_GET_FIELD = 34,
    FPAS_OP_REPLACE_FIELD = 35,
    FPAS_OP_GET_INDEX = 36,
    FPAS_OP_REPLACE_INDEX = 37,
    FPAS_OP_GET_TAG = 38,
    FPAS_OP_LENGTH = 39,
    FPAS_OP_DICT_KEY_AT = 40,
    FPAS_OP_CONTAINS = 41,
    FPAS_OP_MAKE_CLOSURE = 42,
    FPAS_OP_GLOBAL_GET = 43,
    FPAS_OP_GLOBAL_SET = 44,
    FPAS_OP_ENUM_ORDINAL = 45,
    FPAS_OP_STRING_CHR = 46,
    FPAS_OP_CONCAT = 47,
    FPAS_OP_LOCAL_PLACE = 48,
    FPAS_OP_GLOBAL_PLACE = 49,
    FPAS_OP_FIELD_PLACE = 50,
    FPAS_OP_INDEX_PLACE = 51,
    FPAS_OP_BORROW = 52,
    FPAS_OP_LOAD_BORROW = 53,
    FPAS_OP_STORE_BORROW = 54,
    FPAS_OP_END_BORROW = 55,
    FPAS_OP_MOVE_OWNED = 56,
    FPAS_OP_CLEANUP_PUSH = 57,
    FPAS_OP_CLEANUP_POP = 58,
    FPAS_OP_DROP_OWNER = 59,
    FPAS_OP_RAISE = 60,
    FPAS_OP_TAKE_FIELD = 61,
    FPAS_OP_STRING_UTF8_BYTES = 62,
    FPAS_OP_ARGUMENTS = 63,
    FPAS_OP_RUN_GRAPH = 64,
    FPAS_OP_APPEND_OWNED = 65,
    FPAS_OP_CALL_C = 66,
    FPAS_OP_PLATFORM = 67,
    FPAS_OP_EXECUTABLE_PATH = 68,
    FPAS_OP_SET_EXIT_CODE = 69,
    FPAS_OP_BYTES_SLICE = 70,
    FPAS_OP_BIT_AND = 72,
    FPAS_OP_BIT_OR = 73,
    FPAS_OP_BIT_XOR = 74,
    FPAS_OP_BIT_NOT = 75,
    FPAS_OP_SHL = 76,
    FPAS_OP_SHR = 77,
    FPAS_OP_OBJECT_BUNDLE = 78,
    FPAS_OP_DICT_TRY_GET = 79,
    FPAS_OP_DICT_REMOVE = 80,
    FPAS_OP_ARRAY_SLICE = 81,
    FPAS_OP_ALLOC = 82,
    FPAS_OP_FREE = 83,
    FPAS_OP_LOAD_U64 = 84,
    FPAS_OP_STORE_U64 = 85,
    FPAS_OP_RAW_ABORT = 86,
    FPAS_OP_LOAD_U8 = 87,
    FPAS_OP_STORE_U8 = 88,
    FPAS_OP_LOAD_ADDRESS = 89,
    FPAS_OP_STORE_ADDRESS = 90,
    FPAS_OP_ZERO_MEMORY = 91,
    FPAS_OP_COPY_MEMORY = 92,
    FPAS_OP_RUNTIME_SERVICE = 93,
    FPAS_OP_STATIC_TEXT = 94,
    FPAS_OP_RUNTIME_CALLBACK = 95,
    FPAS_OP_SSE32 = 96,
    FPAS_OP_INVOKE_NATIVE = 97,
    FPAS_OP_RUNTIME_STACK = 98,
    FPAS_OP_RUNTIME_IMAGE = 99,
    FPAS_OP_STRING_HASH = 126,
    FPAS_OP_STRING_FROM_UTF8 = 127,
    FPAS_OP_APPEND_ITEM = 130,
    FPAS_OP_ATOMIC = 149,
    FPAS_OP_MAX = FPAS_OP_ATOMIC
} FpasOperation;

/* ATOMIC operand d uses the ordered operations from Compiler.Ssa.Opcodes. */
typedef enum {
    FPAS_ATOMIC_LOAD = 149,             /* Acquire. */
    FPAS_ATOMIC_STORE = 150,            /* Release. */
    FPAS_ATOMIC_EXCHANGE = 151,         /* Acquire-release. */
    FPAS_ATOMIC_COMPARE_EXCHANGE = 152, /* Strong, acquire-release or acquire on failure. */
    FPAS_ATOMIC_FETCH_ADD = 153,        /* Acquire-release, wrapping. */
    FPAS_ATOMIC_FENCE = 154,            /* Sequentially consistent. */
    FPAS_CPU_PAUSE = 155                /* Spin hint only. */
} FpasAtomic;

/* Primitive compiler IR type IDs, preceding the descriptor table. */
typedef enum {
    FPAS_TYPE_VOID = 0,
    FPAS_TYPE_BOOLEAN = 1,
    FPAS_TYPE_INT8 = 2,
    FPAS_TYPE_INT16 = 3,
    FPAS_TYPE_INT32 = 4,
    FPAS_TYPE_INT64 = 5,
    FPAS_TYPE_INT128 = 6,
    FPAS_TYPE_UINT8 = 7,
    FPAS_TYPE_UINT16 = 8,
    FPAS_TYPE_UINT32 = 9,
    FPAS_TYPE_UINT64 = 10,
    FPAS_TYPE_UINT128 = 11,
    FPAS_TYPE_FLOAT16 = 12,
    FPAS_TYPE_FLOAT32 = 13,
    FPAS_TYPE_FLOAT64 = 14,
    FPAS_TYPE_FLOAT128 = 15,
    FPAS_TYPE_DECIMAL = 16,
    FPAS_TYPE_STRING = 17,
    /* Untraced machine address. Not a source-language primitive name. */
    FPAS_TYPE_ADDRESS = 18,
    FPAS_TYPE_CHAR = 19
} FpasType;

/* Disassembly and verifier metadata for an IR operation. */
typedef struct {
    const char *name; /* Borrowed static operation mnemonic. */
    const char *operands[4]; /* Borrowed static operand names in wire order. */
    uint8_t count; /* Number of operands used by the operation. */
    uint8_t register_mask; /* Set bit i identifies operand i as a single register index. */
} FpasOperationInfo;

/* Borrow immutable operation metadata, or return NULL for an unknown operation. */
const FpasOperationInfo *fpas_operation_info(uint16_t opcode);
/* Index identifying a primitive or described type in one program. */
typedef uint32_t FpasTypeId;
/* Borrow static text for a primitive type. Return NULL for IDs requiring a descriptor or for
 * unknown types. */
const char *fpas_type_name(FpasTypeId type);

/* Decoded instruction, with operand meanings determined by opcode. */
typedef struct {
    uint16_t opcode; /* Verified operation code. */
    uint16_t flags; /* Reserved compiler IR instruction flags. */
    uint32_t a; /* First wire operand. */
    uint32_t b; /* Second wire operand. */
    uint32_t c; /* Third wire operand. */
    uint32_t d; /* Fourth wire operand. */
} FpasInstruction;

/* Scalar bits in two limbs. The decimal adapter packs its own layout. */
typedef struct {
    uint64_t low; /* Least significant 64 bits. */
    uint64_t high; /* Most significant 64 bits. */
} FpasBits;

/* Borrowed byte span from the compiled image or another owner. */
typedef struct {
    const char *bytes; /* UTF-8 data without a required terminator. */
    size_t length; /* Number of bytes available through bytes. */
    bool usable_name; /* Nonempty and free of embedded NUL bytes, as required for names. */
} FpasString;

/* Return whether left and right contain identical bytes. */
static inline bool fpas_string_equals(FpasString left, FpasString right)
{
    return left.length == right.length &&
           (left.length == 0 || (left.bytes != NULL && right.bytes != NULL &&
                                 memcmp(left.bytes, right.bytes, left.length) == 0));
}

/* Return whether text matches the NUL-terminated string expected. */
static inline bool fpas_string_equals_cstr(FpasString text, const char *expected)
{
    if (expected == NULL) {
        return false;
    }
    size_t length = strlen(expected);
    return text.bytes != NULL && text.length == length &&
           (length == 0 || memcmp(text.bytes, expected, length) == 0);
}

/* Typed literal loaded into a guest register. */
typedef struct {
    FpasBits value; /* Encoding for type. String constants store an index in the low limb. */
    FpasTypeId type; /* Verified guest type of the value. */
} FpasConstant;

/* Decoded callable layout with optional explicit parameter passing modes. */
typedef struct {
    FpasTypeId result_type; /* Return layout, including void for a procedure. */
    uint32_t parameter_count; /* Lengths of the borrowed parameter tables. */
    const FpasTypeId *parameter_types; /* Types of the explicit parameters in call order. */
    const uint8_t *parameter_modes; /* Passing modes in call order. NULL means all value parameters. */
} FpasSignature;

/* Storage and access role of a register, as distinct from its logical type. */
typedef enum {
    FPAS_ROLE_VALUE = 0,
    FPAS_ROLE_OWNER = 1,
    FPAS_ROLE_PLACE = 2,
    FPAS_ROLE_BORROW = 3
} FpasRegisterRole;

/* Parameter passing modes used in callable signature descriptors. */
enum { FPAS_MODE_VALUE = 0, FPAS_MODE_VAR = 1, FPAS_MODE_RESOURCE = 2, FPAS_MODE_HOST_OWNER = 3 };

enum {
    /* Kind IDs for the variable-layout type descriptor table. */
    FPAS_TYPE_KIND_ARRAY = 1,
    FPAS_TYPE_KIND_DICTIONARY = 2,
    FPAS_TYPE_KIND_RECORD = 3,
    FPAS_TYPE_KIND_ENUM = 4,
    FPAS_TYPE_KIND_OPTION = 5,
    FPAS_TYPE_KIND_RESULT = 6,
    FPAS_TYPE_KIND_DISTINCT = 7,
    FPAS_TYPE_KIND_SUBRANGE = 8,
    FPAS_TYPE_KIND_HOST_RESOURCE = 9,
    FPAS_TYPE_KIND_CALLABLE = 10,
    FPAS_TYPE_KIND_OPAQUE = 11,
    FPAS_TYPE_KIND_C_POINTER = 12
};

/* Layout of one named aggregate member. */
typedef struct {
    uint32_t name; /* String table index of the member name. */
    FpasTypeId type; /* Verified guest type of the member. */
} FpasField;

/* Tag-selected layout and presentation data for an enum variant. */
typedef struct {
    uint32_t name; /* String table index of the variant name. */
    uint32_t field_count; /* Number of payload descriptors in fields. */
    int64_t ordinal; /* Declared ordinal of a fieldless enum variant. */
    uint32_t message; /* String index of an error message, or FPAS_NONE. */
    FpasField *fields; /* Borrowed payload layouts in declaration order. */
} FpasVariant;

/* Nonprimitive layout. The IR reference defines each kind and its payload. */
typedef struct {
    uint32_t kind; /* Selects the active layout in as. */
    union {
        FpasTypeId element; /* Array element, option payload, or C pointer target. */
        uint32_t opaque_name; /* String table index of an incomplete C type name. */
        struct { FpasTypeId first, second; } pair; /* Dictionary key and value, or Ok and Error types. */
        struct {
            uint32_t name, field_count, release_index; /* Function index plus one, or zero. */
            FpasField *fields; /* Borrowed field_count members in declaration order. */
        } record;
        /* Enum name and flavor, with count borrowed variants selected by tag. */
        struct { uint32_t name, flavor, count; FpasVariant *variants; } sum;
        struct { uint32_t name; FpasTypeId base; } distinct; /* Named scalar wrapper. */
        struct { uint32_t name; int64_t low, high; } subrange; /* Inclusive signed bounds. */
        struct { uint32_t name, release_import; } resource; /* Named host handle and cleanup import. */
        FpasSignature callable; /* Callable parameter and return layouts. */
    } as;
} FpasTypeDescriptor;

/* Borrow the layout for id from count entries in types, or return NULL for a primitive or unknown
 * ID. */
const FpasTypeDescriptor *fpas_type_descriptor(const FpasTypeDescriptor *types, size_t count, FpasTypeId id);
/* Return whether the descriptor is a host resource layout. NULL describes no such layout. */
bool fpas_host_resource(const FpasTypeDescriptor *type);
/* Return whether type describes a record with a release routine. */
bool fpas_owned_record(const FpasTypeDescriptor *type);
/* Return whether type describes callable storage. */
bool fpas_callable_type(const FpasTypeDescriptor *type);
/* Return whether type describes a non-null C pointer. */
bool fpas_c_pointer_type(const FpasTypeDescriptor *type);
/* Return whether id describes an option whose payload is a C pointer. */
bool fpas_c_option_pointer_type(const FpasTypeDescriptor *types, size_t count, FpasTypeId id);
/* Return whether type describes an aggregate or variant with slot payloads. */
bool fpas_compound_type(const FpasTypeDescriptor *type);
/* Return the primitive storage of a distinct or subrange type, or id for other layouts. */
FpasTypeId fpas_storage_type(FpasTypeId id, const FpasTypeDescriptor *type);
/* Interpret bits as two's-complement int64 without relying on overflow or an implementation-defined
 * cast. */
int64_t fpas_signed_int64(uint64_t bits);
/* Check scalar bits against subrange bounds. Other layouts have no bounds at this step. */
bool fpas_value_within_bounds(const FpasTypeDescriptor *type, FpasBits bits);
/* Return whether id has object storage, using the count-entry layout table types. */
bool fpas_reference_type(const FpasTypeDescriptor *types, size_t count, FpasTypeId id);
/* Return whether type is an enum with declared ordinals and no payloads. */
bool fpas_fieldless_enum(const FpasTypeDescriptor *type);
/* Return the tag count for a sum layout, or zero for another type. */
uint32_t fpas_variant_count(const FpasTypeDescriptor *type);
/* Return the fixed field count of an aggregate layout or its verified variant tag. */
uint32_t fpas_field_count(const FpasTypeDescriptor *type, uint32_t tag);
/* Return the type of the verified payload slot index in type and tag. */
FpasTypeId fpas_slot_type(const FpasTypeDescriptor *type, uint32_t tag, size_t index);

/* Verified routine, instruction span, and frame schema. */
typedef struct {
    uint32_t name; /* String index of the routine name. */
    uint32_t signature; /* Zero-based callable descriptor index. */
    uint32_t first_instruction; /* Index of the first instruction in the shared instruction table. */
    uint32_t instruction_count; /* Length of the routine instruction span. */
    uint32_t register_count; /* Length of each register layout table. */
    const FpasTypeId *register_types; /* Borrowed type IDs for captures, arguments, and locals. */
    const uint8_t *register_roles; /* Borrowed storage roles. NULL means all ordinary value registers. */
    uint32_t capture_count; /* Number of registers preceding the arguments reserved for closure captures. */
    uint32_t flags; /* Bit 0 is FPAS_FUNCTION_RUNTIME. Bits 8-15 are the runtime entry id. */
} FpasFunction;

/* Return the declared role of a valid register in function. */
static inline FpasRegisterRole fpas_register_role(const FpasFunction *function, uint32_t reg)
{
    return function->register_roles == NULL ? FPAS_ROLE_VALUE : (FpasRegisterRole)function->register_roles[reg];
}

/* Return the declared passing mode for a valid signature parameter. */
static inline uint8_t fpas_parameter_mode(const FpasSignature *signature, uint32_t parameter)
{
    return signature->parameter_modes == NULL ? FPAS_MODE_VALUE : signature->parameter_modes[parameter];
}

/* Normalized reads, writes, and clears for one verified instruction. FPAS_NONE marks an
 * absent write or clear. */
typedef struct {
    uint8_t read_mask; /* Bit mask for individually read operands. */
    uint32_t first; /* Base register of a separately read window. */
    uint32_t count; /* Length of that window, zero if absent. */
    uint32_t write; /* Destination register, when present. */
    uint32_t clear; /* Register that becomes uninitialized, when present. */
} FpasRegisterAccess;

/* Normalize register effects of an instruction with a recognized opcode. */
FpasRegisterAccess fpas_register_access(FpasInstruction instruction);

/* Global slot metadata for initialization and access checks. */
typedef struct {
    uint32_t name; /* String table index of the global name. */
    FpasTypeId type; /* Verified type of the global slot. */
    uint32_t initializer; /* Zero-argument function returning the initial value. */
    bool mutable; /* Whether guest execution can write the published slot. */
} FpasGlobal;

/* Host import declaration matched against the versioned host catalog. */
typedef struct {
    uint32_t name; /* String table index of the host operation name. */
    uint32_t signature; /* Zero-based callable descriptor index. */
    uint32_t version; /* Required host ABI version. */
} FpasImport;

/* Operating systems named by C library files and reported by PLATFORM. */
typedef enum {
    FPAS_OS_WINDOWS = 1,
    FPAS_OS_LINUX = 2,
    FPAS_OS_MACOS = 3
} FpasOs;

/* Platform-specific candidate for a native C library. */
typedef struct {
    uint32_t os; /* Platform selected by the candidate. */
    uint32_t file; /* String table index of its file name. */
} FpasCFile;

/* A C library lists candidate files; the runtime tries those for its own OS in order. */
typedef struct {
    uint32_t name; /* String table index of the guest library name. */
    uint32_t file_count; /* Length of the borrowed candidate table. */
    const FpasCFile *files; /* Candidate paths ordered by preference. */
} FpasCLibrary;

/* Symbol and call layout for a synchronous native import. */
typedef struct {
    uint32_t library; /* Index of the C library declaration. */
    uint32_t symbol; /* String table index of the native export name. */
    uint32_t signature; /* Zero-based callable descriptor index. */
    bool worker_math; /* Checked platform math import from the SDK. */
} FpasCImport;

/* Source of one graph node argument, either a caller capture or a completed node value. */
enum { FPAS_GRAPH_CAPTURE = 0, FPAS_GRAPH_NODE_RESULT = 1 };

/* One input edge of a graph node. */
typedef struct {
    uint32_t kind; /* Distinguishes a caller capture from another node result. */
    uint32_t index; /* Index within the selected input table. */
} FpasGraphArgument;

/* Verified routine invocation in a dependency graph. */
typedef struct {
    uint32_t name; /* String table index of the node name. */
    uint32_t function; /* Function table index of the node body. */
    uint32_t argument_count; /* Length of the incoming edge table. */
    const FpasGraphArgument *arguments; /* Borrowed input edges in parameter order. */
} FpasGraphNode;

/* Dependency graph, with snapshots of caller registers supplied at runtime. */
typedef struct {
    uint32_t capture_count; /* Count of capture type IDs. */
    const FpasTypeId *capture_types; /* Borrowed types in caller capture-window order. */
    uint32_t node_count; /* Count of scheduled node descriptors. */
    const FpasGraphNode *nodes; /* Borrowed node table in declaration order. */
} FpasGraph;

/* First instruction of a source line in one function. */
typedef struct {
    uint32_t function;    /* Function index. */
    uint32_t instruction; /* Function-local instruction index. */
    uint32_t path;        /* Source path string index. */
    uint32_t line;        /* One-based source line. */
} FpasTracePoint;

/* Name and lexical visibility of a verified frame register. */
typedef struct {
    uint32_t function, slot, first, past, name;
} FpasDebugBinding;

/* Decoded program descriptor. Each table is borrowed and bounded by its corresponding count.
 * Keep the tables valid through verification and execution. Application-owned metadata and
 * verified entry are recorded separately. */
typedef struct {
    const FpasInstruction *instructions; /* Instruction pool indexed by function spans. */
    size_t instruction_count;
    const FpasConstant *constants; /* Typed literal pool. */
    size_t constant_count;
    const FpasFunction *functions; /* Callable routines and frame schemas. */
    size_t function_count;
    const FpasGlobal *globals; /* Global metadata in initialization order. */
    size_t global_count;
    const FpasImport *imports; /* Host operation signatures and versions. */
    size_t import_count;
    const FpasCLibrary *c_libraries; /* Platform-specific native libraries. */
    size_t c_library_count;
    const FpasCImport *c_imports; /* Symbols loaded from those libraries. */
    size_t c_import_count;
    const FpasGraph *graphs; /* Task graphs and input layouts. */
    size_t graph_count;
    const FpasTypeDescriptor *types; /* Nonprimitive layouts, beginning at FPAS_FIRST_DESCRIPTOR. */
    size_t type_count;
    const FpasString *strings; /* UTF-8 string table for names and constants. */
    size_t string_count;
    const FpasTracePoint *trace; /* Optional trace points sorted by function and instruction. */
    size_t trace_count;
    const FpasDebugBinding *debug_bindings; /* Sorted in function order. */
    size_t debug_binding_count;
    bool debug; /* Emit debugger hooks even if no bindings are named. */
    size_t entry; /* Function index for guest entry execution. */
} FpasProgram;

/* Return whether the verified routine index function owns a record's release implementation. */
bool fpas_release_target(const FpasProgram *program, uint32_t function);
/* Returns "windows", "linux", "macos" or "unknown". */
const char *fpas_os_name(uint32_t os);

/* Stable compiler and runtime diagnostic codes. Zero means success. */
typedef enum {
    FPAS_OK = 0,
    FPAS_ARGUMENTS = 4001,
    FPAS_COMMAND_IO = 4002,
    FPAS_IMAGE_VERSION = 4101,
    FPAS_INVALID_IMAGE = 4102,
    FPAS_INVALID_PROGRAM = 4103,
    FPAS_UNAVAILABLE_FEATURE = 4104,
    FPAS_NUMERIC_FAILURE = 5101,
    FPAS_BORROW_CONFLICT = 5102,
    FPAS_PANIC = 5103,
    FPAS_CONTRACT_FAILURE = 5104,
    FPAS_REPORTED_FAILURE = 5105,
    FPAS_ASSERTION_FAILURE = 5106,
    FPAS_REPORTED_ERROR = 5107,
    FPAS_INSTRUCTION_LIMIT = 5201,
    FPAS_MEMORY_LIMIT = 5202,
    FPAS_UNAVAILABLE_HOST = 5203,
    FPAS_INVALID_VALUE = 5206
} FpasCode;

/* Primary instruction-level diagnostic with borrowed message and limit text. */
typedef struct {
    FpasCode code; /* Machine-readable failure code or success. */
    size_t function; /* Optional function index, or FPAS_NO_INDEX. */
    size_t instruction; /* Optional function-local instruction index, or FPAS_NO_INSTRUCTION. */
    const char *message; /* Human-readable diagnostic message. */
    const char *limit; /* Limit name for a resource failure, or NULL. */
} FpasDiagnostic;

#endif
