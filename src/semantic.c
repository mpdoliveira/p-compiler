#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "semantic.h"

typedef struct SemanticContext
{
    SymbolTableList *all_tables;
    SymbolTable *current_table;
    FILE *error_file;
    int error_count;
} SemanticContext;

static DataTypes check_expr(SemanticContext *ctx, Astnode *node);
static void check_stmt(SemanticContext *ctx, Astnode *node);

static void report_semantic_error(SemanticContext *ctx, int line, const char *fmt, ...)
{
    const char *scope = (ctx->current_table && ctx->current_table->scope_name)
                            ? ctx->current_table->scope_name
                            : "global";

    if (ctx->error_file)
    {
        if (line > 0)
        {
            fprintf(ctx->error_file, "[linha %d] Erro semantico em '%s': ", line, scope);
        }
        else
        {
            fprintf(ctx->error_file, "Erro semantico em '%s': ", scope);
        }

        va_list args;
        va_start(args, fmt);
        vfprintf(ctx->error_file, fmt, args);
        va_end(args);
        fprintf(ctx->error_file, "\n");
    }

    ctx->error_count++;
}

static int are_types_compatible(DataTypes expected, DataTypes actual)
{
    if (expected == DATA_ERROR || actual == DATA_ERROR)
    {
        return 0;
    }
    return expected == actual;
}

static int is_numeric_type(DataTypes type)
{
    return type == DATA_INT || type == DATA_FLOAT;
}

static int count_function_params(SymbolTable *table)
{
    int count = 0;
    for (int i = 0; i < table->count; i++)
    {
        if (table->entries[i].is_param)
        {
            count++;
        }
    }
    return count;
}

static SymbolEntry *find_param_by_index(SymbolTable *table, int index)
{
    for (int i = 0; i < table->count; i++)
    {
        if (table->entries[i].is_param && table->entries[i].pos_param == index)
        {
            return &table->entries[i];
        }
    }
    return NULL;
}

static void check_redeclarations(SemanticContext *ctx, SymbolTable *table)
{
    if (!table)
        return;

    for (int i = 0; i < table->num_redeclarations; i++)
    {
        report_semantic_error(ctx, table->redeclarations[i].line,
                              "variavel ou parametro '%s' redeclarado",
                              table->redeclarations[i].name);
    }
}

static DataTypes check_id_expr(SemanticContext *ctx, Astnode *node)
{
    if (!node || !node->lexeme || !ctx->current_table)
        return DATA_ERROR;

    SymbolEntry *entry = lookup_variable(ctx->current_table, node->lexeme);
    if (!entry)
    {
        report_semantic_error(ctx, node->line,
                              "variavel '%s' nao declarada",
                              node->lexeme);
        node->data_type = DATA_ERROR;
        return DATA_ERROR;
    }

    if (entry->decl_pos >= 0 && node->token_pos >= 0 && node->token_pos < entry->decl_pos)
    {
        report_semantic_error(ctx, node->line,
                              "variavel '%s' utilizada antes de ser declarada (declarada na linha %d)",
                              node->lexeme, entry->decl_line);
        node->data_type = DATA_ERROR;
        return DATA_ERROR;
    }

    node->data_type = entry->datatype;
    return entry->datatype;
}

static DataTypes check_arit_op(SemanticContext *ctx, Astnode *node)
{
    if (node->num_children < 2)
        return DATA_ERROR;

    DataTypes left = check_expr(ctx, node->children[0]);
    DataTypes right = check_expr(ctx, node->children[1]);

    if (left == DATA_ERROR || right == DATA_ERROR)
    {
        node->data_type = DATA_ERROR;
        return DATA_ERROR;
    }

    if (!are_types_compatible(left, right))
    {
        report_semantic_error(ctx, node->line,
                              "incompatibilidade de tipos na expressao '%s' (%s e %s)",
                              node->op ? node->op : "?",
                              datatype_to_string(left),
                              datatype_to_string(right));
        node->data_type = DATA_ERROR;
        return DATA_ERROR;
    }

    if (!is_numeric_type(left))
    {
        report_semantic_error(ctx, node->line,
                              "operador aritmetico '%s' nao suporta tipo %s",
                              node->op ? node->op : "?",
                              datatype_to_string(left));
        node->data_type = DATA_ERROR;
        return DATA_ERROR;
    }

    node->data_type = left;
    return left;
}

static DataTypes check_rel_op(SemanticContext *ctx, Astnode *node)
{
    if (node->num_children < 2)
        return DATA_ERROR;

    DataTypes left = check_expr(ctx, node->children[0]);
    DataTypes right = check_expr(ctx, node->children[1]);

    if (left == DATA_ERROR || right == DATA_ERROR)
    {
        node->data_type = DATA_ERROR;
        return DATA_ERROR;
    }

    if (!are_types_compatible(left, right) || left == DATA_VOID)
    {
        report_semantic_error(ctx, node->line,
                              "incompatibilidade de tipos na expressao relacional '%s' (%s e %s)",
                              node->op ? node->op : "?",
                              datatype_to_string(left),
                              datatype_to_string(right));
        node->data_type = DATA_ERROR;
        return DATA_ERROR;
    }

    node->data_type = DATA_INT;
    return DATA_INT;
}

static DataTypes check_call_expr(SemanticContext *ctx, Astnode *node)
{
    for (int i = 0; i < node->num_children; i++)
    {
        check_expr(ctx, node->children[i]);
    }

    SymbolEntry *call_entry = ctx->current_table
                                  ? lookup_call_symbol(ctx->current_table, node->lexeme)
                                  : NULL;

    SymbolTable *target = find_symbol_table(ctx->all_tables, node->lexeme);
    if (!target)
    {
        if (call_entry)
        {
            call_entry->datatype = DATA_ERROR;
        }
        report_semantic_error(ctx, node->line,
                              "funcao '%s' nao declarada",
                              node->lexeme ? node->lexeme : "");
        node->data_type = DATA_ERROR;
        return DATA_ERROR;
    }

    if (call_entry)
    {
        call_entry->datatype = target->ret_type;
    }

    int expected_params = count_function_params(target);
    if (node->num_children != expected_params)
    {
        report_semantic_error(ctx, node->line,
                              "chamada para '%s' esperava %d argumento(s), mas recebeu %d",
                              node->lexeme, expected_params, node->num_children);
    }

    int limit = node->num_children < expected_params ? node->num_children : expected_params;
    for (int i = 0; i < limit; i++)
    {
        SymbolEntry *param = find_param_by_index(target, i);
        DataTypes arg_type = node->children[i] ? node->children[i]->data_type : DATA_ERROR;
        if (param && arg_type != DATA_ERROR && !are_types_compatible(param->datatype, arg_type))
        {
            report_semantic_error(ctx, node->line,
                                  "argumento %d da chamada '%s' incompativel: esperado %s, obtido %s",
                                  i + 1, node->lexeme,
                                  datatype_to_string(param->datatype),
                                  datatype_to_string(arg_type));
        }
    }

    node->data_type = target->ret_type;
    return target->ret_type;
}

static DataTypes check_expr(SemanticContext *ctx, Astnode *node)
{
    if (!node)
        return DATA_ERROR;

    switch (node->node_type)
    {
    case NODE_INT_CONST:
    case NODE_FLOAT_CONST:
    case NODE_CHAR_CONST:
        return node->data_type;
    case NODE_ID:
        return check_id_expr(ctx, node);
    case NODE_ARIT_OP:
        return check_arit_op(ctx, node);
    case NODE_REL_OP:
        return check_rel_op(ctx, node);
    case NODE_CALL:
        return check_call_expr(ctx, node);
    default:
        return DATA_ERROR;
    }
}

static void check_assign_stmt(SemanticContext *ctx, Astnode *node)
{
    if (node->num_children < 2)
        return;

    DataTypes lhs_type = check_id_expr(ctx, node->children[0]);
    DataTypes rhs_type = check_expr(ctx, node->children[1]);

    if (lhs_type == DATA_ERROR || rhs_type == DATA_ERROR)
    {
        node->data_type = DATA_ERROR;
        return;
    }

    if (!are_types_compatible(lhs_type, rhs_type))
    {
        const char *var_name = node->children[0]->lexeme ? node->children[0]->lexeme : "";
        report_semantic_error(ctx, node->line,
                              "incompatibilidade de tipos na atribuicao para '%s' (%s = %s)",
                              var_name,
                              datatype_to_string(lhs_type),
                              datatype_to_string(rhs_type));
        node->data_type = DATA_ERROR;
        return;
    }

    node->data_type = lhs_type;
}

static void check_if_stmt(SemanticContext *ctx, Astnode *node)
{
    if (node->num_children < 2)
        return;

    DataTypes cond_type = check_expr(ctx, node->children[0]);
    if (cond_type != DATA_ERROR && cond_type != DATA_INT)
    {
        report_semantic_error(ctx, node->line,
                              "condicao do comando 'if' deve ser booleana/int, obtido %s",
                              datatype_to_string(cond_type));
    }

    check_stmt(ctx, node->children[1]);
    if (node->num_children >= 3)
    {
        check_stmt(ctx, node->children[2]);
    }
}

static void check_while_stmt(SemanticContext *ctx, Astnode *node)
{
    if (node->num_children < 2)
        return;

    DataTypes cond_type = check_expr(ctx, node->children[0]);
    if (cond_type != DATA_ERROR && cond_type != DATA_INT)
    {
        report_semantic_error(ctx, node->line,
                              "condicao do comando 'while' deve ser booleana/int, obtido %s",
                              datatype_to_string(cond_type));
    }

    check_stmt(ctx, node->children[1]);
}

static void check_return_stmt(SemanticContext *ctx, Astnode *node)
{
    if (node->num_children < 1 || !ctx->current_table)
        return;

    DataTypes expr_type = check_expr(ctx, node->children[0]);
    DataTypes expected = ctx->current_table->ret_type;

    if (expected == DATA_VOID)
    {
        report_semantic_error(ctx, node->line,
                              "funcao void nao pode retornar valor");
        node->data_type = DATA_ERROR;
        return;
    }

    if (expr_type != DATA_ERROR && !are_types_compatible(expected, expr_type))
    {
        report_semantic_error(ctx, node->line,
                              "tipo de retorno incompativel: esperado %s, obtido %s",
                              datatype_to_string(expected),
                              datatype_to_string(expr_type));
        node->data_type = DATA_ERROR;
        return;
    }

    node->data_type = expr_type;
}

static void check_print_stmt(SemanticContext *ctx, Astnode *node)
{
    for (int i = 0; i < node->num_children; i++)
    {
        DataTypes arg_type = check_expr(ctx, node->children[i]);
        if (arg_type == DATA_VOID)
        {
            report_semantic_error(ctx, node->line,
                                  "argumento %d de 'println' possui tipo void",
                                  i + 1);
        }
    }
}

static void check_block_stmt(SemanticContext *ctx, Astnode *node)
{
    for (int i = 0; i < node->num_children; i++)
    {
        check_stmt(ctx, node->children[i]);
    }
}


static void check_stmt(SemanticContext *ctx, Astnode *node)
{
    if (!node)
        return;

    switch (node->node_type)
    {
    case NODE_BLOCO:
        check_block_stmt(ctx, node);
        break;
    case NODE_ASSIGN:
        check_assign_stmt(ctx, node);
        break;
    case NODE_IF:
        check_if_stmt(ctx, node);
        break;
    case NODE_WHILE:
        check_while_stmt(ctx, node);
        break;
    case NODE_RETURN:
        check_return_stmt(ctx, node);
        break;
    case NODE_PRINT:
        check_print_stmt(ctx, node);
        break;
    case NODE_CALL:
        check_call_expr(ctx, node);
        break;
    default:
        break;
    }
}

static void check_function_ast(SemanticContext *ctx, AstEntry *entry, SymbolTable *fn_table)
{
    if (!entry || !entry->root)
        return;

    ctx->current_table = fn_table ? fn_table : find_symbol_table(ctx->all_tables, entry->func_name);
    check_redeclarations(ctx, ctx->current_table);

    if (entry->root->num_children > 0)
    {
        check_block_stmt(ctx, entry->root->children[0]);
    }
}

int semantic_analyze(AstGlobalMap *ast_map, SymbolTableList *tables, FILE *error_file)
{
    SemanticContext ctx = {
        .all_tables = tables,
        .current_table = NULL,
        .error_file = error_file,
        .error_count = 0};

    if (!ast_map || !tables)
        return 0;

    for (int i = 0; i < tables->count; i++)
    {
        for (int j = 0; j < i; j++)
        {
            if (strcmp(tables->tables[i]->scope_name, tables->tables[j]->scope_name) == 0)
            {
                ctx.current_table = tables->tables[i];
                report_semantic_error(&ctx, tables->tables[i]->decl_line,
                                      "funcao '%s' redeclarada",
                                      tables->tables[i]->scope_name);
                break;
            }
        }
    }

    for (int i = 0; i < ast_map->count; i++)
    {
        SymbolTable *fn_table = NULL;
        if (i < tables->count && strcmp(tables->tables[i]->scope_name, ast_map->items[i].func_name) == 0)
        {
            fn_table = tables->tables[i];
        }
        check_function_ast(&ctx, &ast_map->items[i], fn_table);
    }

    return ctx.error_count;
}
