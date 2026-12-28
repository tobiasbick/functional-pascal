/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#ifndef FPAS_BOOTSTRAP_EMIT_H
#define FPAS_BOOTSTRAP_EMIT_H

#include "compiler.h"

/* Append an opcode by mnemonic op to g using the four encoded operands a through d. */
#define EMIT(g, op, a, b, c, d) instruction((g), FPAS_OP_##op, (a), (b), (c), (d))

/* Register index reg paired with its type layout. */
typedef struct { Id type, reg; } Value;
/* Arena-owned instruction indices for pending control flow fixups. */
typedef VECTOR(uint32_t) Jumps;

/* Local binding with interned name, storage register and type, and its assignment and borrow
 * rules.
 */
typedef struct {
    Id name;
    Value slot;
    bool mutable, borrow, unavailable, used, graph_input;
    Id binding;
    const FpasConstant *constant;
} Local;

/* Active loop context with a borrowed outer scope pointer and pending exit and continuation
 * jumps.
 */
typedef struct Loop {
    struct Loop *parent;
    Jumps breaks, continues;
    Id cleanups;
} Loop;

/* An active borrow register. Only exclusive arguments have a writable path. */
typedef struct {
    Id reg;
    const struct Place *place;
} Borrow;

/* Emitter state for function fn in unit, with arena owner c, scoped locals, current loop, and
 * expression recursion depth.
 */
typedef struct {
    Compiler *c;
    Unit *unit;
    Function *fn;
    VECTOR(Local) locals;
    /* Reusable storage for body locals hidden while checking a postcondition. */
    VECTOR(Local) hidden;
    Loop *loop;
    unsigned depth;
    Id cleanups;
    Id parameters_end;
    bool contract;
    VECTOR(Borrow) borrows;
    Expr *borrow_argument;
    const TypeBindings *inference_context;
    const TypeBindings *type_bindings;
} Generator;

/* Resolved symbol class. REF_NONE means lookup produced no result. */
typedef enum {
    REF_NONE, REF_LOCAL, REF_GLOBAL, REF_TYPE, REF_VARIANT, REF_BUILTIN,
    REF_TYPE_TEMPLATE, REF_VARIANT_TEMPLATE, REF_ROUTINE
} RefKind;

/* Intrinsic call identity used by the bootstrap emitter. */
typedef enum {
    BI_ARGUMENTS, BI_PLATFORM, BI_READ_BYTES, BI_WRITE_BYTES, BI_RESOLVE_PATH,
    BI_LIST_DIRECTORY,
    BI_CHR, BI_PANIC, BI_LENGTH, BI_UTF8, BI_UNWRAP, BI_IS_OK, BI_SOME, BI_NONE, BI_OK, BI_ERROR,
    BI_ARRAY_FILL, BI_ARRAY_GENERATE, BI_ARRAY_GENERATE_PARALLEL, BI_ARRAY_SLICE, BI_DICT_LOOKUP, BI_DICT_REMOVE,
    BI_STRING_HASH, BI_STRING_FROM_UTF8, BI_STRING_TRY_FROM_UTF8,
    BI_REFLECT_ONE, BI_REFLECT_MANY, BI_REFLECT_CALLABLE, BI_REFLECT_CATALOG
} Builtin;

/* Resolved symbol with kind-dependent ID and a variant tag when applicable. */
typedef struct { RefKind kind; Id id, tag; } Reference;

/* Call resolution defers specialization until the expected type and arguments are known. */
typedef struct {
    Reference reference;
    Expr *receiver;
    Id layout;
    Function *routine;
} Call;

/* Evaluated bit selection. Low and mask use the primitive integer storage type. */
typedef struct {
    Value low, mask;
    Id result;
    unsigned width, constant_width;
} BitSelection;

/* Compiler-owned writable path node. All nodes share root. A child holds parent and a field
 * index, selector register, or bit selection with its original integer value.
 */
typedef struct Place {
    Reference root;
    struct Place *parent;
    Id type, selector, depth;
    bool indexed;
    BitSelection *bits;
    Value original;
    Position pos;
} Place;

/* Allocate a register of type and role in g and return its index. */
Id reg(Generator *g, Id type, uint8_t role);
/* Allocate and return a value register of type in g. */
Value slot(Generator *g, Id type);
/* Return the next instruction offset of current function g. */
uint32_t pc(const Generator *g);
const TypeBindings *generator_bindings(const Generator *g);
/* Append opcode op and operands a through d to g, and return the instruction offset. */
uint32_t instruction(Generator *g, uint16_t op, Id a, Id b, Id c, Id d);
/* Replace operand argument (a through c) at existing instruction at with target in g. */
void patch(Generator *g, uint32_t at, unsigned argument, uint32_t target);
/* Patch operand argument for every instruction in jumps to the current offset in g. */
void patch_list(Generator *g, const Jumps *jumps, unsigned argument);
/* Emit a jump in g to target. */
void jump_to(Generator *g, uint32_t target);
/* Emit a branch in g from condition to yes or no. */
void branch_to(Generator *g, Value condition, uint32_t yes, uint32_t no);
/* Load compiler constant bits of type into a new register in g and return that value. */
Value load_constant(Generator *g, Id type, uint64_t bits);
Value load_bits(Generator *g, Id type, FpasBits bits);
/* Resolve a runtime layout constant or null address. Return NONE for other expressions. */
Id runtime_constant(Generator *g, const Expr *expr, uint64_t *value);
/* Resolve the result type of a raw memory call, or NONE for other calls. */
Id runtime_call_type(Generator *g, Expr *call);
/* Lower a raw memory call. Return a NONE-typed value for other calls. */
Value compile_runtime_call(Generator *g, Expr *call);
Value numeric_literal(Generator *g, Expr *expr, Id expected, bool negative);
Value evaluate_cast(Generator *g, Expr *expr, Id target);
/* Parse a literal for primitive numeric storage without emitting instructions. */
bool numeric_literal_bits(Compiler *c, Expr *expr, Id storage, bool negative, FpasBits *bits);
/* Fold a known scalar expression of type without emitting code. */
bool scalar_constant(Generator *g, Expr *expr, Id type, FpasBits *bits);
/* Fold an integer constant, allowing a subrange to supply an int64 value. */
bool integer_constant(Generator *g, Expr *expr, Id type, FpasBits *bits);
/* Return int64 for a subrange, or the unchanged layout for other types. */
Id widen_subrange_type(Generator *g, Id type);
/* Return the primitive integer type underlying type, or NONE for a non-integer. */
Id bit_storage(Compiler *c, Id type);
/* Return the type of a bit or slice on an integer layout. */
Id bit_selection_type(Compiler *c, Id base, bool range);
/* Evaluate and validate the bounds of a bit access on base. */
BitSelection compile_bit_selection(Generator *g, Expr *expr, Id base);
/* Read a bit or slice from base using the evaluated selection. */
Value read_bits(Generator *g, Value base, const BitSelection *selection);
/* Replace the selected bits and convert the updated value to the base layout. */
Value replace_bits(Generator *g, Value base, const BitSelection *selection, Value value, Expr *source);
/* Remember the compile-time value of the last immutable local, when available. */
void remember_pattern_constant(Generator *g, Expr *expression);
Value propagate(Generator *g, Expr *expr);
/* Copy value to a fresh register in g and return it. */
Value copy_value(Generator *g, Value value);
void store_window(Generator *g, Id destination, Value value, Position pos);
bool temporary_owner(Generator *g, Value value);
Value extract_field(Generator *g, Value parent, Id field, Id type, Position pos);
/* Validate value against expected type or accept any type for NONE. Use expr for diagnostics
 * in g.
 */
Value typed(Generator *g, Expr *expr, Value value, Id expected);
/* Return the descriptor kind for type in g, or zero for primitive or unknown types. */
Id descriptor_kind(Generator *g, Id type);
/* Look up field name within record type in g. Return its layout or NONE, including private fields. */
Id field_type(Generator *g, Id type, Id field);
/* Return whether g compiles code in the unit that declares record. */
bool in_record_unit(const Generator *g, const TypeDeclaration *record);
/* Return the index of field in record type in g or report a diagnostic at pos. */
Id field_index(Generator *g, Id type, Id field, Position pos);
/* Return the element type of type in g. Write the index type through key, and report invalid
 * collections at pos.
 */
Id indexed_type(Generator *g, Id type, Id *key, Position pos);
/* Register name backed by slot in g with its mutable and borrow flags. */
void add_local(Generator *g, Id name, Value slot, bool mutable, bool borrow);
/* Reject a binding at pos if name already resolves in the current scope of g. */
void check_binding_name(Generator *g, Id name, Position pos);
/* Resolve a name or member expression expr in g and return its symbol reference. */
Reference reference(Generator *g, Expr *expr);
/* Return the type of ref in g, or NONE for nonvalue references. */
Id reference_type(Generator *g, Reference ref);
/* Emit a read or callable construction for resolved ref in g and return its register. */
Value read_binding(Generator *g, Reference ref, Position pos);
/* Compact the reserved input registers of g without changing instruction offsets. */
void compact_inputs(Generator *g, Id locals, Id registers);
/* Mark source names a closure and its named nested routines can reference. */
/* Mark names referenced by definition and any inherited capture window using compiler scratch storage. */
uint32_t *nested_capture_names(Generator *g, Function *definition, uint32_t *generation);
/* Emit a dependency graph for the explicitly typed bindings in block. */
void compile_parallel(Generator *g, Block *block, uint32_t cpu_percent);
Function *lexical_parent(Generator *g, Function *definition);
Function *specialize(Generator *g, Function *definition, Expr *call, Expr *receiver,
                     Id owner_type, Id expected, bool callable, bool probe);
Function *specialize_lambda(Generator *g, Function *definition);
Function *register_routine(Generator *g, Function *definition, Function *parent,
                           const TypeBindings *bindings, bool checking);
/* Return the instance of a non-generic unit definition in g's checking or emission table. */
Function *register_unit_routine(Generator *g, Function *definition);
void check_routine(Generator *g, Function *definition, Function *parent, Id owner_type);
void compile_routine(Compiler *c, Function *fn);
Value make_closure(Generator *g, Function *fn, Position pos);
Reference infer_constructor(Generator *g, Reference ref, Expr *expr, Id expected, bool probe);
Id argument_index(Compiler *c, Argument argument, Id position, Field *fields, Id count);
Id default_hint(Generator *g, Expr *expr);
Id lambda_type(Generator *g, Function *definition);
void return_value(Generator *g, Value value);
void cleanup_to(Generator *g, Id count);
void end_borrows_to(Generator *g, Id count);
Id intrinsic_call_type(Generator *g, Expr *expr, Id bi, Id expected, bool probe);
/* Evaluate inclusive array bounds once and validate them before entering a loop. */
void array_bounds(Generator *g, Expr *slice, Value source, Value *first, Value *past);
Value collection_call(Generator *g, Expr *expr, Id bi, Id expected);
Value builtin_callable(Generator *g, Expr *expr, Id bi, Id expected);
/* Return the callable type for the string.FromCodePoint intrinsic. */
Id code_point_signature(Compiler *c);
/* Identify and lower reflection literals and calls using the SDK descriptor layouts. */
Id reflection_literal_type(Generator *g, Expr *expr);
Id reflection_layout(Compiler *c, const char *name, Position pos);
Value reflection_literal(Generator *g, Expr *expr, Id described);
Id reflection_member(Generator *g, Id receiver, const char *name);
Id reflection_call_type(Generator *g, Expr *expr, Id operation, bool probe);
Value reflection_call(Generator *g, Expr *expr, Id operation, Expr *receiver);
/* Emit the reflection lookups reserved while compiling regular routines. */
void finish_reflection(Compiler *c);
/* Compile writable expression expr and return its arena-owned path in g. */
Place *compile_place(Generator *g, Expr *expr);
/* Emit a store of value into the writable place in g, rebuilding affected compounds. */
void assign(Generator *g, Place *place, Value value, Expr *source);
/* Reject a read of root at pos if any of the first count borrows in g reserves it. */
void check_borrow_read(Generator *g, Reference root, Position pos, Id count);
/* Check place against borrows in g and reserve it in destination. The current call starts at first. */
void borrow_place(Generator *g, Place *place, Id destination, Id first);
/* Emit a panic with NUL-terminated message in g. */
void raise_literal(Generator *g, const char *message);

/* Return whether type is an integer type supported in bootstrap expressions. */
bool is_numeric(Id type);
/* Infer an operand type from expr's left or right child, falling back to expected. */
Id arithmetic_type(Generator *g, Expr *expr, Id expected);
/* Infer an available type for expr in g using expected when supplied. Return NONE if
 * undetermined.
 */
Id hint(Generator *g, Expr *expr, Id expected);
/* Return whether id names the standard complex value type in g. */
bool complex_value(Generator *g, Id id);
/* Emit unary or binary expr in g and return its value with type context expected. */
Value evaluate_operator(Generator *g, Expr *expr, Id expected);
/* Emit expr in g and return its value, checking expected unless it is NONE. */
Value evaluate(Generator *g, Expr *expr, Id expected);
/* Evaluate expr as a receiver of type expected in g, borrowing retained fields as needed. */
Value evaluate_receiver(Generator *g, Expr *expr, Id expected);
/* Drop a temporary receiver and end borrows added to g since the read began at count. */
void finish_read(Generator *g, Value receiver, Id count);
/* Return the result type of call expr in g using expected context, or NONE if undetermined. */
Id call_type(Generator *g, Expr *expr, Id expected);
/* Reserve an argument register window and evaluate call arguments for fields in source order. */
Id compile_arguments(Generator *g, Expr *expr, Field *fields, Id count, Type *record, bool constructing);
/* Return the result type of builtin bi with optional postfix receiver_type and expected context. */
Id builtin_type(Generator *g, Id bi, Id receiver_type, Id expected);
/* Emit builtin or host-import call bi for expr in g and return its result value. */
Value evaluate_builtin(Generator *g, Expr *expr, Id bi, Expr *receiver, Id receiver_type, Id expected);
/* Emit call or constructor expr in g and return its value with type context expected. */
Value evaluate_call(Generator *g, Expr *expr, Id expected);
/* Emit variant construction for expr and ref in g under expected type context. Return the
 * resulting value.
 */
Value construct_variant(Generator *g, Expr *expr, Reference ref, Id expected);
/* Resolve ref to a variant in g using expected type context. On success provide type, tag, and
 * count. Fields may point to arena storage or receive one builtin field in caller-provided
 * storage.
 */
bool variant_info(Generator *g, Reference ref, Id expected, Id *type, Id *tag, Field **fields, Id *count);
/* Emit a counted or collection loop for stmt in g. */
void compile_iteration(Generator *g, Statement *stmt);
/* Emit block in g and restore the old local scope. A NULL block produces no output. */
void compile_block(Generator *g, Block *block);
/* Emit select in g, with pos used for diagnostics. Values requests a result with expected type
 * context and the function returns its value register.
 */
Value compile_selection(Generator *g, Selection *select, Id expected, bool values, Position pos);
/* Read a case expression type using its arm bindings, without emitting tests or branches. */
Id selection_hint(Generator *g, Selection *select, Id expected, bool defaults);
/* Emit a nonbinding is test on subject and return its boolean result register. */
Value compile_is_pattern(Generator *g, Expr *pattern, Value subject);

#endif
