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
