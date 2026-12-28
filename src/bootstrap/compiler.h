/* [Documentation](../../docs/pascal/program-structure/build/bootstrap-source.md#entry-and-state) */

#ifndef FPAS_BOOTSTRAP_COMPILER_H
#define FPAS_BOOTSTRAP_COMPILER_H

#include "syntax.h"

#include <setjmp.h>

/* Sentinel for an absent index, name, type, or register. */
#define NONE FPAS_NONE
/* Append value to the vector lvalue using compiler c. Pass an lvalue without side effects. */
#define PUSH(c, vector, value) do { \
    if ((vector).count == (vector).capacity) \
        (vector).data = grow((c), (vector).data, &(vector).capacity, sizeof(*(vector).data)); \
    (vector).data[(vector).count++] = (value); \
} while (0)

/* Fixed import indices for file reads, file writes, and path resolution. */
enum { IMPORT_READ, IMPORT_WRITE, IMPORT_RESOLVE_PATH, IMPORT_LIST_DIRECTORY };
/* Mutable state and storage for one compilation. */
typedef struct Compiler Compiler;
/* Registered routines in index order for checking or emission. */
typedef VECTOR(Function *) FunctionTable;
/* Source type declaration, retained separately from concrete IR layouts. */
typedef struct TypeDeclaration TypeDeclaration;
/* Annotation applications attached to one declaration. */
typedef struct AnnotationList AnnotationList;
/* Validated reflection metadata for one retained application. */
typedef struct {
    Position pos;
    Expr *name;
    VECTOR(Argument) arguments;
    TypeDeclaration *retained;
    Function *wrapper;
    size_t argument_start, argument_end;
} AnnotationMark;

struct AnnotationList {
    Position pos;
    VECTOR(AnnotationMark) items;
    Id site; /* One-based runtime site ID, or zero for source-only metadata. */
};

/* Deferred helper, keyed by reflection operation and annotation or callable type. */
typedef struct {
    Id operation, type;
    Function *fn;
} ReflectionHelper;
/* Source type parameters have unique symbolic IDs and a lexical parent. */
typedef struct TypeParameters {
    const struct TypeParameters *parent;
    VECTOR(Id) items;
} TypeParameters;
/* Substitution of formal type IDs by the corresponding inferred arguments. */
typedef struct TypeBindings {
    const struct TypeBindings *parent;
    TypeParameters parameters;
    Id *arguments;
} TypeBindings;

/* Capabilities that a formal type parameter promises to generic code. */
typedef enum {
    CONSTRAINT_ANY, CONSTRAINT_PRINTABLE, CONSTRAINT_EQUATABLE,
    CONSTRAINT_COMPARABLE, CONSTRAINT_NUMERIC, CONSTRAINT_ERROR, CONSTRAINT_INTEGRAL
} Constraint;

struct Unit {
    /* Borrowed path and owned source bytes. Length excludes any reader-supplied terminating
     * byte.
     */
    const char *path;
    uint8_t *source;
    size_t length;
    /* Owned token buffer through parsing, including the final EOF marker. */
    VECTOR(Token) tokens;
    bool interpolates;
    VECTOR(struct Import) imports;
    /* Half-open ranges in the compiler tables. Imports finish before declarations start. */
    struct { Id first, end; } declarations, routines, globals;
    /* Expected unit name, or NONE for a program. Loading marks an active traversal for cycle
     * detection.
     */
    Id import_name;
    bool loading;
};

/* A named member, parameter, or captured binding. Parameters distinguish exclusive var
 * borrows from synchronous resource borrows. A capture retains its lexical binding ID.
 */
typedef struct {
    Id name, type;
    Expr *initial;
    bool borrow, visible, unavailable, resource, graph_input;
    Id binding;
    const FpasConstant *constant;
    AnnotationList *annotations;
} Field;

/* An enum variant and its ordered payload fields. A fieldless variant has an empty vector. */
typedef struct {
    Id name;
    VECTOR(Field) fields;
    int64_t ordinal;
    Id message;
} Variant;

/* Compiler descriptor for a named or compound type. The descriptor kind determines the use of
 * first and second.
 */
typedef struct {
    Unit *unit;
    Id name, kind, first, second;
    VECTOR(Id) requirements;
    unsigned explicit_bounds; /* Built-in constraints before combining implied capabilities. */
    /* Runtime representation shared by types that differ only in callable labels. */
    Id canonical;
    /* Fields describe record members or callable parameters. Variants hold enum members. The
     * flags distinguish payload and error enums.
     */
    VECTOR(Field) fields;
    VECTOR(Variant) variants;
    bool payload, error, pure;
    bool checking_finite, finite; /* Active path and proven finite layouts. */
    Id next_interned; /* Next descriptor in a layout bucket or a declaration's application list. */
    uint64_t visit; /* Most recent visit in a type property check. */
    TypeDeclaration *declaration;
    Id *arguments;
    Id release;
    int64_t low, high;
} Type;

struct TypeDeclaration {
    Unit *unit;
    Position pos;
    Id name;
    Id index; /* Position in the compiler's declaration table. */
    bool visible;
    /* annotation marks a type declared with annotation. retention is 0 when unset, 1 for source,
     * and 2 for runtime. targets is 0 for every site, or a mask of allowed sites.
     */
    bool annotation, repeatable, binds;
    unsigned retention, targets;
    AnnotationList *annotations;
    TypeParameters parameters;
    Type shape; /* Source layout before resolving type applications and parameters. */
    Expr *range_low, *range_high; /* Constant bounds of a subrange declaration. */
    Function *release_routine;
    VECTOR(Function *) methods;
    /* Constraint applications that a record declares with `is`. A constraint declaration keeps
     * its implicit receiver type parameter in self.
     */
    VECTOR(Id) constraints;
    Id self;
    Id applications; /* Head of the symbolic application list, or zero. */
    VECTOR(Id) instances;
};

/* Global binding in its declaring unit. Initializer is the emitted function index for
 * expression, and mutable permits assignment.
 */
typedef struct {
    Id name;
    Unit *unit;
    Id type, initializer;
    size_t name_offset; /* Source byte of the declared name in unit. */
    bool mutable, visible, external;
    Expr *expression;
} Global;

/* A boolean contract, its optional return-value name, and that name's written type. */
typedef struct {
    Expr *condition;
    Id returned;
    Id result_type;
} Contract;

/* The emitted instructions and owned temporaries of one contract clause. */
typedef struct {
    Function *fn;
    Position pos;
    Id first_code, last_code, first_register, last_register;
} ContractUse;

struct Function {
    Unit *unit;
    /* Declaration metadata includes its name, signature type, result type, parameters, and syntax
     * body.
     */
    Id name, type, result;
    VECTOR(Field) parameters;
    Block *body;
    Position pos;
    TypeParameters generic;
    /* A specialization combines method-owner and routine type substitutions with any
     * enclosing routine bindings. Definition points to the common source body.
     */
    TypeBindings method_bindings, bindings;
    Function *definition, *parent;
    Function *next_instance; /* First specialization on a definition, or the next one on an instance. */
    TypeDeclaration *owner;
    bool visible, instance, release, pure, checking, external, parallel_node, trim_captures, deferred;
    bool variadic;
    AnnotationList *annotations;
    Id index;
    uint32_t runtime_flags;
    /* Library index and native symbol for an external routine. */
    Id c_library, c_symbol;
    VECTOR(Function *) nested;
    VECTOR(Field) captures;
    VECTOR(Contract) requires, ensures;
    Id fallthrough;
    unsigned specialization_depth;
    /* Lowered code and parallel arrays of register types and register roles. */
    VECTOR(FpasInstruction) code;
    VECTOR(FpasTypeId) registers;
    VECTOR(uint8_t) roles;
};

/* Alias binding to a loaded unit or a compiler intrinsic namespace. unit_name is the interned
 * unit path. Unit is populated only for ordinary source imports.
 */
typedef struct Import {
    Id name, unit_name;
    Unit *unit;
    enum { UNIT_USER, UNIT_FS, UNIT_PROCESS, UNIT_COLLECTIONS, UNIT_REFLECTION, UNIT_REFLECTION_NATIVE,
           UNIT_TEST_NATIVE,
           UNIT_RUNTIME, UNIT_MEMORY, UNIT_LAYOUT, UNIT_CODEGEN } kind;
} Import;

/* One native file for a C library on one operating system. */
typedef struct {
    uint32_t os;
    Id file;
} CFile;

/* Private C library declared in one program or unit. */
typedef struct {
    Unit *unit;
    Position pos;
    Id name;
    VECTOR(CFile) files;
} CLibrary;

/* Native symbol imported from a C library. signature is the full callable type ID. */
typedef struct {
    Id library;
    Id symbol;
    Id signature;
} CImport;

/* Aligned header linking an arena allocation into the compiler lifetime. */
typedef union Allocation Allocation;
struct Compiler {
    /* Diagnostic unwind target and head of the arena allocation list. Both belong to this
     * compiler.
     */
    jmp_buf error;
    Allocation *allocations;
    /* Interned names and compound types followed by the routine, global, import, C library,
     * constant, and unit tables.
     */
    VECTOR(FpasString) strings; /* Interned strings have an extra NUL for C string access. */
    Id *string_slots; /* One-based IDs in a hash table with twice the string vector capacity. */
    VECTOR(Type *) types;
    VECTOR(Type *) symbolic_types;
    Id *type_buckets; /* Heads of compound and callable layout chains, zero when empty. */
    size_t type_bucket_cap;
    Id primitive_names[FPAS_FIRST_DESCRIPTOR]; /* Pre-interned built-in type spellings, NONE if absent. */
    uint32_t *name_marks; /* Reusable generation-stamped table indexed by interned string ID. */
    size_t name_mark_cap;
    uint32_t name_mark_gen;
    uint64_t type_walk; /* Each traversal visits shared child layouts once. */
    VECTOR(TypeDeclaration *) declarations;
    VECTOR(Function *) routines;
    VECTOR(Function *) routine_symbols;
    FunctionTable checked_routines, functions;
    VECTOR(Global *) globals;
    VECTOR(FpasImport) imports;
    VECTOR(FpasGraph) graphs;
    VECTOR(ContractUse) contracts;
    VECTOR(ContractUse) generators; /* Instruction ranges containing parallel item invocations. */
    VECTOR(AnnotationList *) annotation_sites;
    VECTOR(ReflectionHelper) reflection_helpers;
    VECTOR(CLibrary) libraries;
    VECTOR(CImport) c_imports;
    VECTOR(FpasConstant) constants;
    Id *constant_slots; /* One-based constant IDs, indexed by type and both halves of the value. */
    VECTOR(Unit *) units;
    /* Entry function index and layouts initialized by the bootstrap prelude. */
    Id entry, bytes, strings_type, read_result, write_result, path_result, list_result;
    Id binding_count;
    /* Root source directory and optional SDK source root, valid throughout this compilation. */
    const char *directory;
    const char *standard_root;
};

/* Primitive type IDs and compound descriptor kinds used by the bootstrap subset. */
enum {
    TY_VOID = FPAS_TYPE_VOID, TY_BOOL = FPAS_TYPE_BOOLEAN, TY_INT = FPAS_TYPE_INT64, TY_ADDRESS = FPAS_TYPE_ADDRESS,
    TY_CHAR = FPAS_TYPE_CHAR,
    TY_BYTE = FPAS_TYPE_UINT8, TY_UINT = FPAS_TYPE_UINT64, TY_STRING = FPAS_TYPE_STRING,
    TY_ARRAY = FPAS_TYPE_KIND_ARRAY, TY_DICT = FPAS_TYPE_KIND_DICTIONARY,
    TY_RECORD = FPAS_TYPE_KIND_RECORD, TY_ENUM = FPAS_TYPE_KIND_ENUM,
    TY_OPTION = FPAS_TYPE_KIND_OPTION, TY_RESULT = FPAS_TYPE_KIND_RESULT,
    TY_CALL = FPAS_TYPE_KIND_CALLABLE, TY_DISTINCT = FPAS_TYPE_KIND_DISTINCT,
    TY_SUBRANGE = FPAS_TYPE_KIND_SUBRANGE, TY_OPAQUE = FPAS_TYPE_KIND_OPAQUE,
    TY_CPOINTER = FPAS_TYPE_KIND_C_POINTER, TY_ALIAS = 100, TY_PARAMETER, TY_APPLICATION, TY_CONSTRAINT
};

/* Return zeroed arena memory for count elements of width bytes in compiler c. Report failure
 * on overflow or exhaustion.
 */
void *allocate(Compiler *c, size_t count, size_t width);
/* Allocate a larger arena vector for c and copy the old capacity of initialized storage.
 * Update capacity using the same element width.
 */
void *grow(Compiler *c, const void *old, uint32_t *capacity, size_t width);
/* Acquire a reusable generation-stamped mark array indexed by interned string ID. */
uint32_t *acquire_name_marks(Compiler *c, uint32_t *generation);
/* Release every source buffer and arena block and free compiler c. */
void release_compiler(Compiler *c);
/* Write the one-based line and UTF-8 byte column for pos in a loaded unit. */
void source_coordinates(Position pos, size_t *line, size_t *column);
/* Print a diagnostic at source position pos using format arguments, then unwind to the active
 * error handler in c.
 */
_Noreturn void fail(Compiler *c, Position pos, const char *format, ...);
/* Return the interned ID for length bytes at data, copying new text into compiler c. */
Id intern(Compiler *c, const char *data, size_t length);
/* Return the interned ID of NUL-terminated name in compiler c. */
Id name_id(Compiler *c, const char *name);
/* Return the NUL-terminated bytes for a valid string id held by compiler c. */
const char *spelling(Compiler *c, Id id);
/* Append arena-owned type to compiler c and return its compiler IR descriptor ID. */
Id add_type(Compiler *c, Type *type);
/* Store an intermediate layout that must never be written to compiler IR. */
Id add_symbolic_type(Compiler *c, Type *type);
bool symbolic_type(Id id);
/* Return the compiler-owned descriptor for id in c, or NULL for primitive or unknown IDs. */
Type *type_at(const Compiler *c, Id id);
Id canonical_type(const Compiler *c, Id id);
/* Reuse or create the descriptor of kind with child types first and second, then return its ID
 * in c.
 */
Id compound(Compiler *c, Id kind, Id first, Id second);
/* Intern fn parameter and result types and passing modes in c. Return the resulting callable
 * type ID.
 */
Id signature(Compiler *c, const Function *fn);
/* Record the signature of fn and return its index in c's checking or emission table. */
Id function_add(Compiler *c, Function *fn);
/* Intern a constant with type and encoded bits in c and return its table index. */
Id constant(Compiler *c, Id type, FpasBits bits);

/* Return the primitive type named by the interned name in c, including void, or NONE. */
Id primitive_type(Compiler *c, Id name);
/* Look up a source type by its declaring unit and interned name. */
TypeDeclaration *find_type_declaration(Compiler *c, Unit *unit, Id name);
/* Find the method named name on owner with the requested receiver mode, or return NULL. */
Function *find_method(TypeDeclaration *owner, Id name, bool instance);
/* Create a distinct symbolic parameter ID for the named constraint. */
Id type_parameter(Compiler *c, Id name, Constraint constraint);
/* Find a formal by name in the scope or its lexical ancestors. Return NONE on a miss. */
Id lookup_type_parameter(Compiler *c, const TypeParameters *scope, Id name);
/* Intern a source type application whose argument array belongs to the compilation arena. */
Id applied_type(Compiler *c, TypeDeclaration *declaration, Id *arguments);
/* Apply lexical type bindings and instantiate the referenced layout, validating constraints. */
Id resolve_type(Compiler *c, Id type, const TypeBindings *bindings, Position pos);
/* Check the resolved target of a C pointer at pos in c, including substituted callback types. */
void check_c_pointer_target(Compiler *c, Id target, Position pos);
/* Test concrete capabilities or implication from a symbolic type parameter. */
bool satisfies_constraint(Compiler *c, Id type, Constraint constraint);
/* Return the constraint application that type declares for the constraint of required, with
 * the arguments of type substituted, or NONE when type does not declare that constraint.
 */
Id declared_constraint(Compiler *c, Id type, TypeDeclaration *constraint);
/* Test that type declares the user constraint application required after applying bindings. */
bool satisfies_user_constraint(Compiler *c, Id type, Id required, const TypeBindings *bindings);
/* Check each `is` clause of every record against the members of its constraints. */
void check_constraint_clauses(Compiler *c);
/* Return whether the type contains a native resource that needs cleanup. */
bool owned_type(Compiler *c, Id type);
/* Report whether a fully resolved type can hold a finite value. */
bool finite_type(Compiler *c, Id type);
/* Return the primitive storage of a distinct or subrange type, or the original ID. */
Id storage_type(Compiler *c, Id type);
/* Return the entry named name in unit, or NULL. The pointer belongs to the unit. */
const Import *find_import(const Unit *unit, Id name);

/* Install compiler c builtin layouts and the first host imports. */
void initialize_prelude(Compiler *c);
/* Load the UTF-8 program at path and its imports, then register the entry function in c. */
void parse_program(Compiler *c, const char *path);
/* Check the resolved expression type of a call or discard statement in compiler c. */
void check_statement_result(Compiler *c, const Statement *stmt, Id type);
/* Populate compiler c with lowered global initializers and function bodies. */
void compile_functions(Compiler *c);
/* Return the verified tables assembled in c. The tables borrow the compiler arena. */
FpasProgram native_program(Compiler *c);

#endif
