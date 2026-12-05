#include <stdarg.h>
#include <stdio.h>
#include "semantic.h"

typedef struct SemanticContext
{
    SymbolTableList *all_tables;
    SymbolTable *current_table;
    FILE *error_file;
    int error_count;
} SemanticContext;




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

static void check_function_ast(SemanticContext *ctx, AstEntry *entry)
{
    if (!entry || !entry->root)
        return;

    ctx->current_table = find_symbol_table(ctx->all_tables, entry->func_name);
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

    for (int i = 0; i < ast_map->count; i++)
    {
        check_function_ast(&ctx, &ast_map->items[i]);
    }

    return ctx.error_count;
}
