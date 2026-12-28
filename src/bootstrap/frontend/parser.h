/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#frontend) */

#ifndef FPAS_BOOTSTRAP_PARSER_H
#define FPAS_BOOTSTRAP_PARSER_H

#include "compiler.h"

/* Deferred checks use the parameter name token and its routine, or NULL for a callable type.
 * callback is the written type of an escaping parameter, or NONE.
 */
typedef struct {
    Id token, callback;
    Function *routine;
} ParameterName;

/* A C pointer type or the target of an external data binding, with its source position. */
typedef struct {
    Id type;
    Position pos;
    bool data;
} CTypeUse;

/* Cursor into unit tokens with arena owner c, current token index at, and current nesting
 * depth.
 */
typedef struct {
    Compiler *c;
    Unit *unit;
    uint32_t at;
    unsigned depth;
    const TypeParameters *generic;
    Function *routine;
    /* Token indices for the unit namespace and its deferred parameter checks. */
    VECTOR(Id) values;
    VECTOR(ParameterName) parameters;
    VECTOR(CTypeUse) c_types;
} Parser;

/* Blank directive lines and inactive target branches in unit, keeping source positions. */
void prepare_directives(Compiler *c, Unit *unit);
/* Use c to tokenize the active source of unit into its buffer, including the final EOF token. */
void lex(Compiler *c, Unit *unit);
/* Return the current source location for parser p. */
Position position(const Parser *p);
/* Return the token kind at p without advancing. */
unsigned peek(const Parser *p);
/* Return whether p has the exact source word name at its cursor. */
bool word(const Parser *p, const char *name);
/* Advance p when the current word equals name and report whether it matched. */
bool take_word(Parser *p, const char *name);
/* Match kind at p and advance over it unless it is EOF. Return whether it matched. */
bool take(Parser *p, unsigned kind);
/* Consume name at p or report a syntax diagnostic. */
void require_word(Parser *p, const char *name);
/* Consume kind at p or report a syntax diagnostic. */
void require(Parser *p, unsigned kind);
/* Read an identifier at p and return its interned name ID. */
Id identifier(Parser *p);
Id declaration_name(Parser *p);
/* Read an identifier for an unqualified declaration, rejecting type and alias conflicts. */
Id unqualified_name(Parser *p, const char *role);
/* Check names and escaping parameters after parsing all declarations in p. */
void check_unit_names(Parser *p);
/* Parse a type at p and return its layout ID. */
Id parse_type(Parser *p);
Id parse_cast_target(Parser *p);
/* Register type parameters during the type declaration prescan. */
void scan_type_parameters(Parser *p, TypeParameters *parameters);
void where_clauses(Parser *p, TypeParameters *parameters, bool scan);
/* Pass NULL to consume an already registered parameter list. */
void parse_type_parameters(Parser *p, TypeParameters *parameters);
/* Read one user constraint application and return its symbolic type application ID. */
Id parse_constraint(Parser *p);
void parse_parameters(Parser *p, Function *fn);
/* Recognize the contextual pure modifier at p without consuming an identifier named pure. */
bool pure_prefix(Parser *p);
Function *parse_routine(Parser *p, TypeDeclaration *owner, bool visible, bool instance, bool release, uint32_t flags);
/* Read flags for the compiler's runtime routine annotations. */
uint32_t runtime_annotation_flags(Parser *p, const AnnotationList *list);
/* Return the member of a Runtime annotation, or NULL for annotations from other units. */
const char *runtime_annotation(const Parser *p, const Expr *expr);
Function *parse_lambda(Parser *p);
/* Enter a nested parse at p and report excess nesting before recursing farther. */
void enter(Parser *p);
/* Leave a parse level previously entered by p. */
void leave(Parser *p);
/* Allocate an expression node of kind at the current token position in p. */
Expr *expr_node(Parser *p, unsigned kind);
/* Parse a member suffix `.Name` onto base at p and return the arena-owned field node. */
Expr *parse_member(Parser *p, Expr *base);
/* Parse an expression at p and return its arena-owned syntax node. */
Expr *parse_expression(Parser *p);
/* Parse an expression without comparison or logical operators, as in a fixed array length. */
Expr *parse_additive(Parser *p);
/* Parse a case or `is` pattern at p and return its arena-owned syntax node. */
Expr *parse_pattern(Parser *p);
/* Read a case after its opening keyword at p. Values selects expression arms. Return the
 * arena-owned case data.
 */
Selection *parse_selection(Parser *p, bool values);
/* Read statements from p until the named closer or an arm delimiter, and return the
 * arena-owned block.
 */
Block *parse_block(Parser *p, const char *until);
/* Register declaration names and parse their details at p. Leave the cursor at the next body
 * or unit closer.
 */
void parse_declarations(Parser *p, bool program);
/* Parse a global declaration at p and mark it as exported when visible is true. */
void parse_global(Parser *p, bool visible);
/* Skip one annotation application group at p when the next token starts an application.
 * A token that is not an annotation stays at the cursor.
 */
void skip_annotations(Parser *p);
/* Parse the annotation applications at p and return them, or NULL when p is not at `@`. */
struct AnnotationList *parse_annotations(Parser *p);
/* Return the source position of the first application in list. */
Position annotation_position(const struct AnnotationList *list);
/* Parse the body of annotation type decl at p, through the closing annotation keyword. */
void parse_annotation_type(Parser *p, TypeDeclaration *decl);
/* Check expr against the annotation element type and report invalid literals through p. */
void check_annotation_literal(Parser *p, const Expr *expr, Id type);
/* Check annotation policies and applications declared in p. */
void check_annotations(Parser *p);
/* Skip one C library declaration at p, including its closing semicolon. */
void skip_library(Parser *p);
/* Parse a private C library at p. visible selects a rejected public declaration. */
void parse_library(Parser *p, bool visible);
/* Return the index of the private C library named name in unit, or NONE if c has no match. */
Id find_library(const Compiler *c, const Unit *unit, Id name);
/* Parse the external clause of fn at p and record its C library and symbol. */
void parse_external(Parser *p, Function *fn);
/* Validate the C types and external routines in p after parsing all declarations in the unit. */
void check_foreign_types(Parser *p);
/* Parse a data binding's written pointer type. Its address can only be used by FPAS. */
void parse_external_data_type(Parser *p);
/* Parse the shared external clause and return its library and symbol IDs. */
void parse_external_symbol(Parser *p, Id *library, Id *symbol);

#endif
