#include <stdio.h>
#include <stdlib.h>

#include "file_utils.h"
#include "token.h"
#include "lexer.h"
#include "symbol_table.h"
#include "ast.h"
#include "parser.h"

int main (int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Uso: ./compilador <arquivo>\n");
        return 1;
    }
    char filepath[256];
    snprintf(filepath, sizeof(filepath), "tests/%s", argv[1]);
    char *source_file = read_file(filepath);
    if (!source_file)
    {
        printf("Erro ao abrir arquivo fonte.\n");
        return 1;
    }

    TokenList token_list = create_token_list();
    lexer_tokenize(source_file, &token_list);

    FILE *err_file = fopen("erros_sintaticos.txt", "w");
    FILE *sym_file = fopen("tabelas_simbolos.txt", "w");
    FILE *ast_file = fopen("asa_saida.txt", "w");

    SymbolTableList tables = create_symbol_table_list();
    AstGlobalMap ast_map = create_ast_global_map();

    parse_tokens(&token_list, &tables, &ast_map, err_file);

    print_all_symbol_tables(&tables, sym_file);
    print_all_asts(&ast_map, ast_file);

    fclose(err_file);
    fclose(sym_file);
    fclose(ast_file);

    free(source_file);
    free_ast_global_map(&ast_map);
    free_symbol_table_list(&tables);
    free_token_list(&token_list);

    return 0;
}