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

