#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdio.h>
#include "ast.h"
#include "symbol_table.h"

int semantic_analyze(AstGlobalMap *ast_map, SymbolTableList *tables, FILE *error_file);

#endif
