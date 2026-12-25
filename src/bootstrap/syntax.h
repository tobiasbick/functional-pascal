/* [Documentation](../../docs/pascal/program-structure/build/bootstrap-source.md#entry-and-state) */

#ifndef FPAS_BOOTSTRAP_SYNTAX_H
#define FPAS_BOOTSTRAP_SYNTAX_H

#include "program.h"

/* Arena-backed vector of elements of type T with an active count and an allocated capacity. */
#define VECTOR(T) struct { T *data; uint32_t count, capacity; }

/* Index into a compiler table or an identifier encoded in the image. */
typedef uint32_t Id;
/* A loaded program or imported unit. */
typedef struct Unit Unit;
/* Compiler-owned expression syntax node. */
typedef struct Expr Expr;
/* Ordered sequence of statements. */
typedef struct Block Block;
/* Parsed routine and its emitted compiler IR data. */
typedef struct Function Function;

/* Token kinds outside ordinary single-character punctuation. */
typedef enum {
    TOK_EOF = 0, TOK_NAME = 256, TOK_INT, TOK_REAL, TOK_TEXT, TOK_ASSIGN, TOK_NE, TOK_LE, TOK_GE, TOK_RANGE,
    TOK_ELLIPSIS
} TokenKind;

/* A source token with kind, optional interned name or text, and starting byte offset.
 * An overflowing integer magnitude is capped at UINT64_MAX and sets integer_overflow.
 */
typedef struct {
    unsigned kind;
    Id name;
    uint64_t integer;
    size_t offset;
    bool integer_overflow;
    bool single_quoted; /* One quoted element without character codes. */
} Token;

/* Byte offset within a compiler-owned unit. A null unit marks a diagnostic without source
 * context.
 */
typedef struct {
    Unit *unit;
    size_t offset;
} Position;

/* Syntax node discriminants for expressions and pattern-only forms. */
enum {
    EX_NAME, EX_INT, EX_TEXT, EX_BOOL, EX_FIELD, EX_INDEX, EX_CALL, EX_ARRAY, EX_DICT,
    EX_UNARY, EX_BINARY, EX_IF, EX_WITH, EX_CASE, EX_REAL, EX_LAMBDA, EX_TRY, EX_CAST,
    PAT_WILD, PAT_BIND, PAT_RANGE
};

/* Operator tags disjoint from punctuation tokens. */
enum {
    BIN_AND = 512, BIN_OR, BIN_XOR, BIN_IN, BIN_IS, BIN_DIV, BIN_MOD, BIN_SHL, BIN_SHR, UN_NOT
};

/* Call or constructor argument. Name is NONE for positional syntax. Borrow marks an explicit
 * var argument.
 */
typedef struct {
    Id name;
    bool borrow;
    Expr *value;
} Argument;

/* Alternatives and optional guard for one case arm, with a value or statement body. */
typedef struct {
    VECTOR(Expr *) patterns;
    Expr *guard, *value;
    Block *body;
} Arm;

/* Case subject, ordered arms, and optional fallback expression or statement block. */
typedef struct {
    VECTOR(Arm) arms;
    Expr *subject, *otherwise;
    Block *default_body;
    Position else_pos;
} Selection;

struct Expr {
    /* Syntax kind and source position followed by the optional operator, name, or literal
     * payload selected by the kind. EX_CAST stores its target type in name.
     */
    unsigned kind;
    union {
        unsigned op;
        Id binding_type;
    };
    Position pos;
    Id name;
    uint64_t integer;
    /* Child nodes, argument lists, and case data used by compound syntax kinds.
     * An index uses right for its lower bound and third for an optional inclusive upper bound.
     */
    Expr *left, *right, *third;
    VECTOR(Argument) arguments;
    Selection *selection;
    Function *routine;
};

/* Syntax discriminants for parsed statements. */
enum {
    ST_VAR, ST_CONST, ST_ASSIGN, ST_CALL, ST_DISCARD, ST_RETURN, ST_IF, ST_WHILE, ST_REPEAT,
    ST_FOR, ST_EACH, ST_CASE, ST_BREAK, ST_CONTINUE, ST_NULL, ST_USING, ST_BLOCK, ST_PARALLEL
};

/* Statement syntax and source position. Kind selects the binding data, loop direction,
 * operands, and nested bodies.
 */
typedef struct {
    unsigned kind;
    Position pos;
    Id name, type;
    bool descending;
    uint32_t cpu_percent;
    Expr *first, *second;
    Block *body, *other;
    Selection *selection;
} Statement;

/* Lexically scoped statement sequence in source order. */
struct Block {
    VECTOR(Statement) statements;
};

#endif
