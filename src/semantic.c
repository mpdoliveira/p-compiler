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