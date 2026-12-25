/* [Documentation](../../../docs/pascal/program-structure/build/bootstrap-source.md#lowering) */

#include "emit.h"

#include "numeric/integer.h"
#include <string.h>

bool complex_value(Generator *g, Id id)
{
    Type *type = type_at(g->c, id);
    return type && type->kind == TY_RECORD && type->unit && type->unit->import_name != NONE &&
           strcmp(spelling(g->c, type->unit->import_name), "Std.Math.Complex") == 0 &&
           strcmp(spelling(g->c, type->name), "Value") == 0;
}

static Value complex_call(Generator *g, Position pos, const char *name, Value left, const Value *right)
{
    Unit *unit = type_at(g->c, left.type)->unit;
    for (Id i = unit->routines.first; i < unit->routines.end; ++i) {
        Function *definition = g->c->routines.data[i];
        if (!definition->visible || strcmp(spelling(g->c, definition->name), name))
            continue;
        Function *fn = register_unit_routine(g, definition);
        Value base = slot(g, left.type);
        EMIT(g, COPY, base.reg, left.reg, 0, 0);
        if (right) {
            Value arg = slot(g, left.type);
            EMIT(g, COPY, arg.reg, right->reg, 0, 0);
        }
        Value result = slot(g, left.type);
        EMIT(g, CALL, result.reg, fn->index, base.reg, right ? 2 : 1);
        return result;
    }
    fail(g->c, pos, "Missing Std.Math.Complex.%s", name);
}

static Value logical(Generator *g, Expr *expr)
{
    Value left = evaluate(g, expr->left, TY_BOOL);
    Value dest = copy_value(g, left);
    uint32_t test = pc(g);
    bool and = expr->op == BIN_AND;
    branch_to(g, left, and ? test + 1 : NONE, and ? NONE : test + 1);
    Value right = evaluate(g, expr->right, TY_BOOL);
    EMIT(g, COPY, dest.reg, right.reg, 0, 0);
    patch(g, test, and ? 2 : 1, pc(g));
    return dest;
}

static Value pattern_boolean(Generator *g, Expr *expr)
{
    Value subject = evaluate(g, expr->left, NONE);
    return compile_is_pattern(g, expr->right, subject);
}

static Value membership(Generator *g, Expr *expr)
{
    Id type = default_hint(g, expr->right);
    Type *container = type_at(g->c, type);
    if (type != TY_STRING && (!container || (container->kind != TY_ARRAY && container->kind != TY_DICT)))
        fail(g->c, expr->pos, "Membership needs a string, array or dictionary");
    Id candidate = type == TY_STRING ? TY_STRING : container->first;
    if (!satisfies_constraint(g->c, candidate, CONSTRAINT_EQUATABLE))
        fail(g->c, expr->pos, "Membership requires an Equatable element or key type");
    Value key = evaluate(g, expr->left, candidate);
    Value value = evaluate(g, expr->right, NONE);
    Value dest = slot(g, TY_BOOL);
    EMIT(g, CONTAINS, dest.reg, value.reg, key.reg, 0);
    return dest;
}

static Value binary(Generator *g, Expr *expr, Id expected)
{
    if (expr->op == BIN_IS)
        return pattern_boolean(g, expr);
    if (expr->op == BIN_IN)
        return membership(g, expr);

    bool bitwise = expr->op == BIN_AND || expr->op == BIN_OR || expr->op == BIN_XOR;
    Id operands = bitwise ? arithmetic_type(g, expr, expected) : NONE;
    if (bitwise && (operands == TY_BOOL || operands == NONE) && expr->op != BIN_XOR)
        return logical(g, expr);
    uint16_t op = FPAS_OP_COMPARE;
    Id predicate = 0;
    switch (expr->op) {
    case '=': predicate = 0; break;
    case TOK_NE: predicate = 1; break;
    case '<': predicate = 2; break;
    case TOK_LE: predicate = 3; break;
    case '>': predicate = 4; break;
    case TOK_GE: predicate = 5; break;
    case '+': op = FPAS_OP_ADD; break;
    case '-': op = FPAS_OP_SUB; break;
    case '*': op = FPAS_OP_MUL; break;
    case '/': op = FPAS_OP_DIV; break;
    case BIN_DIV: op = FPAS_OP_IDIV; break;
    case BIN_MOD: op = FPAS_OP_MOD; break;
    case BIN_AND: op = FPAS_OP_BIT_AND; break;
    case BIN_OR: op = FPAS_OP_BIT_OR; break;
    case BIN_XOR:
        op = operands == TY_BOOL || operands == NONE ? FPAS_OP_COMPARE : FPAS_OP_BIT_XOR;
        predicate = op == FPAS_OP_COMPARE ? 1 : 0;
        break;
    case BIN_SHL: op = FPAS_OP_SHL; break;
    case BIN_SHR: op = FPAS_OP_SHR; break;
    default: fail(g->c, expr->pos, "Operator not supported by the bootstrap compiler");
    }
    Id context = bitwise ? (op == FPAS_OP_COMPARE ? TY_BOOL : operands) : op == FPAS_OP_COMPARE ? NONE : expected;
    Id type = arithmetic_type(g, expr, context);
    if (op == FPAS_OP_COMPARE && expr->left->kind == EX_TEXT &&
        default_hint(g, expr->right) == TY_CHAR)
        type = TY_CHAR;
    if (op != FPAS_OP_COMPARE)
        type = widen_subrange_type(g, type);
    /* An empty literal may acquire its type from the other operand. */
    Value left = evaluate(g, expr->left, type);
    Value right = evaluate(g, expr->right, left.type);
    if (complex_value(g, left.type)) {
        switch (op) {
        case FPAS_OP_ADD: return complex_call(g, expr->pos, "Add", left, &right);
        case FPAS_OP_SUB: return complex_call(g, expr->pos, "Subtract", left, &right);
        case FPAS_OP_MUL: return complex_call(g, expr->pos, "Multiply", left, &right);
        case FPAS_OP_DIV: return complex_call(g, expr->pos, "Divide", left, &right);
        }
    }
    if (op == FPAS_OP_ADD && (left.type == TY_STRING || descriptor_kind(g, left.type) == TY_ARRAY)) {
        if (owned_type(g->c, left.type))
            fail(g->c, expr->pos, "Concatenation cannot copy owned elements from an array");
        op = FPAS_OP_CONCAT;
    } else if (op == FPAS_OP_COMPARE) {
        if (predicate <= 1 && left.type != TY_ADDRESS && !satisfies_constraint(g->c, left.type, CONSTRAINT_EQUATABLE))
            fail(g->c, expr->pos, "Equality requires operands of an Equatable type");
        if (predicate > 1 && !satisfies_constraint(g->c, left.type, CONSTRAINT_COMPARABLE))
            fail(g->c, expr->pos, "Only numbers, strings, chars and fieldless enums are ordered");
    } else {
        Id storage = storage_type(g->c, left.type);
        if (descriptor_kind(g, left.type) == TY_DISTINCT)
            fail(g->c, expr->pos, "Arithmetic requires an unwrapped numeric type");
        bool integral = satisfies_constraint(g->c, storage, CONSTRAINT_INTEGRAL);
        if ((op == FPAS_OP_DIV && (!is_numeric(storage) || integral)) ||
            ((op == FPAS_OP_IDIV || op == FPAS_OP_MOD) && !integral))
            fail(g->c, expr->pos, "Division and modulo require a concrete numeric type");
        if ((bitwise || op == FPAS_OP_SHL || op == FPAS_OP_SHR) && !integral)
            fail(g->c, expr->pos, "Bitwise operations require a concrete integer type");
        if (op == FPAS_OP_SHL || op == FPAS_OP_SHR) {
            FpasBits count, ignored;
            const FpasIntegerType *format = fpas_integer_type((uint8_t)storage);
            if (integer_constant(g, expr->right, left.type, &count) &&
                fpas_integer_bits(op, format, (FpasBits){0}, count, &ignored) != FPAS_INTEGER_OK)
                fail(g->c, expr->right->pos, "Shift count is outside the integer width");
        }
        if (!is_numeric(storage) && !satisfies_constraint(g->c, left.type, CONSTRAINT_NUMERIC))
            fail(g->c, expr->pos, "Arithmetic needs numeric operands");
    }
    Value dest = slot(g, op == FPAS_OP_COMPARE ? TY_BOOL : left.type);
    instruction(g, op, dest.reg, left.reg, right.reg, predicate);
    return dest;
}

Value evaluate_operator(Generator *g, Expr *expr, Id expected)
{
    if (expr->kind == EX_BINARY)
        return binary(g, expr, expected);
    Id expected_storage = storage_type(g->c, expected);
    if (expr->op == '-' && expr->left->kind == EX_REAL &&
        expected_storage >= FPAS_TYPE_INT8 && expected_storage <= FPAS_TYPE_UINT128)
        fail(g->c, expr->pos, "A fractional literal needs a floating-point or decimal type");
    if (expr->op == '-' && (expr->left->kind == EX_INT || expr->left->kind == EX_REAL))
        return numeric_literal(g, expr->left, expected, true);
    Value value = evaluate(g, expr->left, widen_subrange_type(g, expected));
    value = typed(g, expr->left, value, widen_subrange_type(g, value.type));
    if (descriptor_kind(g, value.type) == TY_DISTINCT)
        fail(g->c, expr->pos, "Unary operations require an unwrapped scalar type");
    Id storage = storage_type(g->c, value.type);
    if (expr->op != UN_NOT && complex_value(g, value.type))
        return complex_call(g, expr->pos, "Negate", value, NULL);
    if (expr->op == UN_NOT && value.type != TY_BOOL &&
        !satisfies_constraint(g->c, storage, CONSTRAINT_INTEGRAL))
        fail(g->c, expr->pos, "not requires a boolean or integer type");
    if (expr->op != UN_NOT && (!is_numeric(storage) ||
        (storage >= FPAS_TYPE_UINT8 && storage <= FPAS_TYPE_UINT128)))
        fail(g->c, expr->pos, "Unary minus requires a signed numeric type");
    Value dest = slot(g, value.type);
    instruction(g, expr->op != UN_NOT ? FPAS_OP_NEG : value.type == TY_BOOL ? FPAS_OP_BOOL_NOT : FPAS_OP_BIT_NOT,
                dest.reg, value.reg, 0, 0);
    return dest;
}
