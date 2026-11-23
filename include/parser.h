#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include "token.h"
#include "symbol_table.h"
#include "ast.h"

int parse_tokens(const TokenList *list, SymbolTableList *tables, AstGlobalMap *ast_map, FILE *error_file);

#endif