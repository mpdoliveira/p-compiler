#include <stdio.h>
#include <stdlib.h>

#include "file_utils.h"
#include "token.h"
#include "lexer.h"
#include "symbol_table.h"
#include "ast.h"
#include "parser.h"
#include "semantic.h"

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Uso: %s <arquivo>\n", argv[0]);
        return 1;
    }

    char *source_file = read_file(argv[1]);
    if (!source_file)
    {
        char filepath[512];
        snprintf(filepath, sizeof(filepath), "tests/%s", argv[1]);
        source_file = read_file(filepath);
    }
    if (!source_file)
    {
        printf("Erro ao abrir arquivo fonte.\n");
        return 1;
    }

    TokenList token_list = create_token_list();
    lexer_tokenize(source_file, &token_list);

    FILE *lex_file = fopen("tokens_saida.txt", "w");
    FILE *err_file = fopen("erros_sintaticos.txt", "w");
    FILE *sem_file = fopen("erros_semanticos.txt", "w");
    FILE *sym_file = fopen("tabelas_simbolos.txt", "w");
    FILE *ast_file = fopen("asa_saida.txt", "w");

    if (!lex_file || !err_file || !sem_file || !sym_file || !ast_file)
    {
        printf("Erro ao criar arquivos de saida.\n");
        if (lex_file) fclose(lex_file);
        if (err_file) fclose(err_file);
        if (sem_file) fclose(sem_file);
        if (sym_file) fclose(sym_file);
        if (ast_file) fclose(ast_file);
        free(source_file);
        free_token_list(&token_list);
        return 1;
    }

    fprint_token_list(&token_list, lex_file);

    SymbolTableList tables = create_symbol_table_list();
    AstGlobalMap ast_map = create_ast_global_map();

    parse_tokens(&token_list, &tables, &ast_map, err_file);
    semantic_analyze(&ast_map, &tables, sem_file);

    print_all_symbol_tables(&tables, sym_file);
    print_all_asts(&ast_map, ast_file);

    fclose(lex_file);
    fclose(err_file);
    fclose(sem_file);
    fclose(sym_file);
    fclose(ast_file);

    free(source_file);
    free_ast_global_map(&ast_map);
    free_symbol_table_list(&tables);
    free_token_list(&token_list);

    printf("Analise concluida. Saidas geradas:\n");
    printf(" - tokens_saida.txt\n");
    printf(" - erros_sintaticos.txt\n");
    printf(" - erros_semanticos.txt\n");
    printf(" - tabelas_simbolos.txt\n");
    printf(" - asa_saida.txt\n");

    return 0;
}