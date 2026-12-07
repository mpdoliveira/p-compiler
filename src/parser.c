#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

typedef struct Parser
{
    const TokenList list;
    int position;
    FILE *error_file;
    SymbolTableList *all_tables;
    SymbolTable *current_table;
    AstGlobalMap *ast_global;
} Parser;

static void program(Parser *parser);
static void function_seq(Parser *parser);
static void function(Parser *parser);
static char *function_name(Parser *parser);
static void parameter_list(Parser *parser, int param_index);
static DataTypes function_return_type(Parser *parser);
static Astnode *block(Parser *parser);
static void sequence(Parser *parser, Astnode *nobloco);
static void declaration(Parser *parser);
static void variable_list(Parser *parser, char ***names, int *count, int *cap);
static DataTypes type(Parser *parser);
static Astnode *command(Parser *parser);
static Astnode *atribution_or_call(Parser *parser, Astnode *idnode);
static Astnode *command_if(Parser *parser);
static Astnode *command_if_not(Parser *parser, Astnode *noif);
static Astnode *expression(Parser *parser);
static Astnode *expression_opt(Parser *parser, Astnode *left);
static char *op_equal(Parser *parser);
static Astnode *rel(Parser *parser);
static Astnode *rel_opt(Parser *parser, Astnode *left);
static char *op_rel(Parser *parser);
static Astnode *addition(Parser *parser);
static Astnode *addition_opt(Parser *parser, Astnode *left);
static char *op_addition(Parser *parser);
static Astnode *term(Parser *parser);
static Astnode *term_opt(Parser *parser, Astnode *left);
static char *op_mult(Parser *parser);
static Astnode *factor(Parser *parser);
static Astnode *function_call(Parser *parser, const char *func_name);
static void list_args(Parser *parser, Astnode *call_node, char ***arg_lexemes, int *arg_count, int *arg_cap);
static void list_args2(Parser *parser, Astnode *call_node, char ***arg_lexemes, int *arg_count, int *arg_cap);
static Astnode *arg(Parser *parser, char **out_lexeme);


static void advance_token(Parser *parser)
{
    parser->position++;
}

static TokenType curr_token(Parser *parser)
{
    if (parser->position < parser->list.count)
    {
        return parser->list.items[parser->position].type;
    }
    return END;
}

static char *curr_lexeme(Parser *parser)
{
    if (parser->position < parser->list.count)
    {
        return parser->list.items[parser->position].lexeme;
    }
    return "";
}

static int curr_line(Parser *parser)
{
    if (parser->position < parser->list.count)
    {
        return parser->list.items[parser->position].line;
    }
    if (parser->list.count > 0)
    {
        return parser->list.items[parser->list.count - 1].line;
    }
    return 1;
}

static void write_error(Parser *parser, const char *error_message)
{
    fprintf(parser->error_file, "%d : %s\n", curr_line(parser), error_message);
}

static int consume(Parser *parser, const TokenType expected, const char *error_message)
{
    if (curr_token(parser) != expected)
    {
        write_error(parser, error_message);
        return 0;
    }
    advance_token(parser);
    return 1;
}

static DataTypes type(Parser *parser)
{
    TokenType tok = curr_token(parser);
    if (tok == INT)
    {
        advance_token(parser);
        return DATA_INT;
    }
    if (tok == FLOAT)
    {
        advance_token(parser);
        return DATA_FLOAT;
    }
    if (tok == CHAR)
    {
        advance_token(parser);
        return DATA_CHAR;
    }

    write_error(parser, "type must be Int, Float or Char");
    return DATA_ERROR;
}

static DataTypes function_return_type(Parser *parser)
{
    if (curr_token(parser) == ARROW)
    {
        advance_token(parser);
        return type(parser);
    }
    return DATA_VOID;
}

static void variable_list(Parser *parser, char ***names, int *count, int *cap)
{
    if (curr_token(parser) != ID)
    {
        write_error(parser, "expected variable identifier");
        return;
    }

    if (*count >= *cap)
    {
        *cap *= 2;
        *names = realloc(*names, sizeof(char *) * (*cap));
    }
    (*names)[(*count)++] = curr_lexeme(parser);
    advance_token(parser);
    
    if (curr_token(parser) == COMMA)
    {
        advance_token(parser);
        variable_list(parser, names, count, cap);
    }
}

static void declare_symbol_checked(Parser *parser, const char *name, DataTypes datatype, int is_param, int pos_param, int line, int decl_pos)
{
    if (lookup_variable(parser->current_table, name) != NULL)
    {
        record_redeclaration(parser->current_table, name, line);
    }
    else
    {
        SymbolEntry *entry = insert_symbol(parser->current_table, name, datatype, is_param, pos_param);
        entry->decl_line = line;
        entry->decl_pos = decl_pos;
    }
}

static void declaration(Parser *parser)
{
    int decl_line = curr_line(parser);
    int decl_pos = parser->position;
    consume(parser, LET, "expected 'let'");

    int cap = 4, count = 0;
    char **names = malloc(sizeof(char *) * cap);
    variable_list(parser, &names, &count, &cap);

    consume(parser, COLON, "expected ':'");
    DataTypes var_type = type(parser);
    consume(parser, SEMICOLON, "expected ';'");

    for (int i = 0; i < count; i++)
    {
        declare_symbol_checked(parser, names[i], var_type, 0, -1, decl_line, decl_pos);
    }
    free(names);
}

static void parameter_list(Parser *parser, int param_index)
{
    int param_line = curr_line(parser);
    int param_pos = parser->position;
    char *param_name = curr_lexeme(parser);
    consume(parser, ID, "expected parameter name");
    consume(parser, COLON, "expected ':'");
    DataTypes param_type = type(parser);

    declare_symbol_checked(parser, param_name, param_type, 1, param_index, param_line, param_pos);

    if (curr_token(parser) == COMMA)
    {
        advance_token(parser);
        parameter_list(parser, param_index + 1);
    }
}

static char *function_name(Parser *parser)
{
    if (curr_token(parser) == ID || curr_token(parser) == MAIN)
    {
        char *name = curr_lexeme(parser);
        advance_token(parser);
        return name;
    }

    write_error(parser, "expected function name or 'main'");
    return "unknown_fn";
}

static void function(Parser *parser)
{
    int fn_line = curr_line(parser);
    consume(parser, FUNCTION, "functions must commence with fn");

    char *nome = function_name(parser);

    Astnode *nofn = create_ast_node(NODE_FUNCTION, nome, NULL, DATA_VOID);
    ast_set_line(nofn, fn_line);

    SymbolTable *fn_table = create_symbol_table(nome, DATA_VOID);
    fn_table->decl_line = fn_line;
    add_symbol_table(parser->all_tables, fn_table);
    parser->current_table = fn_table;

    consume(parser, LBRACKET, "expected '('");
    if (curr_token(parser) != RBRACKET)
    {
        parameter_list(parser, 0);
    }
    consume(parser, RBRACKET, "expected ')'");

    DataTypes ret = function_return_type(parser);
    fn_table->ret_type = ret;
    nofn->data_type = ret;

    Astnode *nobloco = block(parser);
    ast_add_child(nofn, nobloco);
    ast_global_insert(parser->ast_global, nome, nofn);
}

static void function_seq(Parser *parser)
{
    if (curr_token(parser) == FUNCTION)
    {
        function(parser);
        function_seq(parser);
    }
}

static void program(Parser *parser)
{
    function(parser);
    function_seq(parser);

    while (curr_token(parser) != END)
    {
        write_error(parser, "unexpected token outside function");
        while (curr_token(parser) != END && curr_token(parser) != FUNCTION)
        {
            advance_token(parser);
        }
        if (curr_token(parser) == FUNCTION)
        {
            function_seq(parser);
        }
    }
}

static Astnode *block(Parser *parser)
{
    consume(parser, LBRACE, "expected '{'");
    Astnode *nobloco = create_ast_node(NODE_BLOCO, "Bloco", NULL, DATA_VOID);
    sequence(parser, nobloco);
    consume(parser, RBRACE, "expected '}'");
    return nobloco;
}

static void sequence(Parser *parser, Astnode *nobloco)
{
    TokenType tok = curr_token(parser);

    if (tok == RBRACE || tok == END || tok == FUNCTION)
    {
        return;
    }

    if (tok == LET)
    {
        declaration(parser);
        sequence(parser, nobloco);
    }
    else if (tok == ID || tok == IF || tok == LBRACE || tok == WHILE || tok == PRINTLN || tok == RETURN)
    {
        Astnode *no = command(parser);
        ast_add_child(nobloco, no);
        sequence(parser, nobloco);
    }
    else
    {
        write_error(parser, "unexpected token in sequence");
        advance_token(parser);
        sequence(parser, nobloco);
    }
}

static void register_call_in_symbol_table(Parser *parser, const char *called_name, int num_args, char **args)
{
    SymbolTable *target_fn = find_symbol_table(parser->all_tables, called_name);
    DataTypes call_ret_type = target_fn ? target_fn->ret_type : DATA_VOID;

    SymbolEntry *entry = insert_call_symbol(parser->current_table, called_name, call_ret_type);
    FunctionRegister *reg = create_function_register(called_name, num_args, args);
    add_call_register(entry, reg);
}

static Astnode *atribution_or_call(Parser *parser, Astnode *idnode)
{
    if (curr_token(parser) == ASSIGN)
    {
        int line = curr_line(parser);
        advance_token(parser);
        Astnode *noexpr = expression(parser);
        consume(parser, SEMICOLON, "expected ';'");

        Astnode *noassign = create_ast_node(NODE_ASSIGN, NULL, "=", DATA_ERROR);
        ast_set_line(noassign, line);
        ast_add_child(noassign, idnode);
        ast_add_child(noassign, noexpr);
        return noassign;
    }
    else if (curr_token(parser) == LBRACKET)
    {
        char *func_name = idnode->lexeme;
        Astnode *call_node = function_call(parser, func_name);
        consume(parser, SEMICOLON, "expected ';'");
        free_ast(idnode); // O nome já está no CallNode
        return call_node;
    }

    write_error(parser, "expected '=' or '(' after identifier");
    return idnode;
}

static Astnode *command(Parser *parser)
{
    TokenType tok = curr_token(parser);

    if (tok == ID)
    {
        int line = curr_line(parser);
        int pos = parser->position;
        Astnode *idnode = create_ast_node(NODE_ID, curr_lexeme(parser), NULL, DATA_ERROR);
        ast_set_location(idnode, line, pos);
        advance_token(parser);
        return atribution_or_call(parser, idnode);
    }
    else if (tok == IF || tok == LBRACE)
    {
        return command_if(parser);
    }
    else if (tok == WHILE)
    {
        int line = curr_line(parser);
        advance_token(parser);
        Astnode *noexpr = expression(parser);
        Astnode *nobloco = block(parser);

        Astnode *nowhile = create_ast_node(NODE_WHILE, NULL, NULL, DATA_VOID);
        ast_set_line(nowhile, line);
        ast_add_child(nowhile, noexpr);
        ast_add_child(nowhile, nobloco);
        return nowhile;
    }
    else if (tok == PRINTLN)
    {
        int line = curr_line(parser);
        advance_token(parser);
        consume(parser, LBRACKET, "expected '(' after println");

        char *fmt = curr_lexeme(parser);
        consume(parser, FMT_STRING, "expected format string");
        consume(parser, COMMA, "expected ','");

        Astnode *print_node = create_ast_node(NODE_PRINT, fmt, NULL, DATA_VOID);
        ast_set_line(print_node, line);

        insert_call_symbol(parser->current_table, "println", DATA_VOID);

        int cap = 4, count = 0;
        char **arg_lexemes = malloc(sizeof(char *) * cap);
        list_args(parser, print_node, &arg_lexemes, &count, &cap);
        free(arg_lexemes);

        consume(parser, RBRACKET, "expected ')'");
        consume(parser, SEMICOLON, "expected ';'");
        return print_node;
    }
    else if (tok == RETURN)
    {
        int line = curr_line(parser);
        advance_token(parser);
        Astnode *noexpr = expression(parser);
        consume(parser, SEMICOLON, "expected ';'");

        Astnode *noreturn = create_ast_node(NODE_RETURN, NULL, NULL, DATA_ERROR);
        ast_set_line(noreturn, line);
        ast_add_child(noreturn, noexpr);
        return noreturn;
    }

    write_error(parser, "invalid command");
    advance_token(parser);
    return NULL;
}

static Astnode *command_if(Parser *parser)
{
    if (curr_token(parser) == IF)
    {
        int line = curr_line(parser);
        advance_token(parser);
        Astnode *noexpr = expression(parser);
        Astnode *nobloco = block(parser);

        Astnode *noif = create_ast_node(NODE_IF, NULL, NULL, DATA_VOID);
        ast_set_line(noif, line);
        ast_add_child(noif, noexpr);
        ast_add_child(noif, nobloco);
        return command_if_not(parser, noif);
    }
    else
    {
        return block(parser);
    }
}

static Astnode *command_if_not(Parser *parser, Astnode *noif)
{
    if (curr_token(parser) == ELSE)
    {
        advance_token(parser);
        // Seção 9.10: Adiciona o 3º filho (ramo falso) ao IfNode
        Astnode *noelse = command_if(parser);
        ast_add_child(noif, noelse);
    }
    return noif;
}

static Astnode *expression(Parser *parser)
{
    Astnode *left = rel(parser);
    return expression_opt(parser, left);
}

static Astnode *expression_opt(Parser *parser, Astnode *left)
{
    if (curr_token(parser) == EQ || curr_token(parser) == NE)
    {
        int line = curr_line(parser);
        char *op = op_equal(parser);
        Astnode *right = rel(parser);
        Astnode *node = create_ast_node(NODE_REL_OP, NULL, op, DATA_INT);
        ast_set_line(node, line);
        ast_add_child(node, left);
        ast_add_child(node, right);
        return expression_opt(parser, node);
    }
    return left;
}

static char *op_equal(Parser *parser)
{
    if (curr_token(parser) == EQ || curr_token(parser) == NE)
    {
        char *op = curr_lexeme(parser);
        advance_token(parser);
        return op;
    }
    write_error(parser, "operator must be '==' or '!='");
    return "==";
}

static Astnode *rel(Parser *parser)
{
    Astnode *left = addition(parser);
    return rel_opt(parser, left);
}

static Astnode *rel_opt(Parser *parser, Astnode *left)
{
    TokenType tok = curr_token(parser);
    if (tok == LT || tok == LE || tok == GT || tok == GE)
    {
        int line = curr_line(parser);
        char *op = op_rel(parser);
        Astnode *right = addition(parser);
        Astnode *node = create_ast_node(NODE_REL_OP, NULL, op, DATA_INT);
        ast_set_line(node, line);
        ast_add_child(node, left);
        ast_add_child(node, right);
        return rel_opt(parser, node);
    }
    return left;
}

static char *op_rel(Parser *parser)
{
    TokenType tok = curr_token(parser);
    if (tok == LT || tok == LE || tok == GT || tok == GE)
    {
        char *op = curr_lexeme(parser);
        advance_token(parser);
        return op;
    }
    write_error(parser, "operator must be relational");
    return "<";
}

static Astnode *addition(Parser *parser)
{
    Astnode *left = term(parser);
    return addition_opt(parser, left);
}

static Astnode *addition_opt(Parser *parser, Astnode *left)
{
    if (curr_token(parser) == PLUS || curr_token(parser) == MINUS)
    {
        int line = curr_line(parser);
        char *op = op_addition(parser);
        Astnode *right = term(parser);
        Astnode *node = create_ast_node(NODE_ARIT_OP, NULL, op, DATA_ERROR);
        ast_set_line(node, line);
        ast_add_child(node, left);
        ast_add_child(node, right);
        return addition_opt(parser, node);
    }
    return left;
}

static char *op_addition(Parser *parser)
{
    if (curr_token(parser) == PLUS || curr_token(parser) == MINUS)
    {
        char *op = curr_lexeme(parser);
        advance_token(parser);
        return op;
    }
    write_error(parser, "operator must be '+' or '-'");
    return "+";
}

static Astnode *term(Parser *parser)
{
    Astnode *left = factor(parser);
    return term_opt(parser, left);
}

static Astnode *term_opt(Parser *parser, Astnode *left)
{
    if (curr_token(parser) == MULT || curr_token(parser) == DIV)
    {
        int line = curr_line(parser);
        char *op = op_mult(parser);
        Astnode *right = factor(parser);
        Astnode *node = create_ast_node(NODE_ARIT_OP, NULL, op, DATA_ERROR);
        ast_set_line(node, line);
        ast_add_child(node, left);
        ast_add_child(node, right);
        return term_opt(parser, node);
    }
    return left;
}

static char *op_mult(Parser *parser)
{
    if (curr_token(parser) == MULT || curr_token(parser) == DIV)
    {
        char *op = curr_lexeme(parser);
        advance_token(parser);
        return op;
    }
    write_error(parser, "operator must be '*' or '/'");
    return "*";
}

static Astnode *factor(Parser *parser)
{
    TokenType tok = curr_token(parser);

    if (tok == ID)
    {
        int line = curr_line(parser);
        int pos = parser->position;
        char *lex = curr_lexeme(parser);
        advance_token(parser);
        if (curr_token(parser) == LBRACKET)
        {
            return function_call(parser, lex);
        }
        Astnode *id_node = create_ast_node(NODE_ID, lex, NULL, DATA_ERROR);
        ast_set_location(id_node, line, pos);
        return id_node;
    }
    else if (tok == INT_CONST)
    {
        Astnode *node = create_ast_node(NODE_INT_CONST, curr_lexeme(parser), NULL, DATA_INT);
        ast_set_location(node, curr_line(parser), parser->position);
        advance_token(parser);
        return node;
    }
    else if (tok == FLOAT_CONST)
    {
        Astnode *node = create_ast_node(NODE_FLOAT_CONST, curr_lexeme(parser), NULL, DATA_FLOAT);
        ast_set_location(node, curr_line(parser), parser->position);
        advance_token(parser);
        return node;
    }
    else if (tok == CHAR_LITERAL)
    {
        Astnode *node = create_ast_node(NODE_CHAR_CONST, curr_lexeme(parser), NULL, DATA_CHAR);
        ast_set_location(node, curr_line(parser), parser->position);
        advance_token(parser);
        return node;
    }
    else if (tok == LBRACKET)
    {
        advance_token(parser);
        Astnode *node = expression(parser);
        consume(parser, RBRACKET, "expected ')' after expression");
        return node;
    }

    write_error(parser, "expected value, id or '('");
    advance_token(parser);
    return NULL;
}

static Astnode *function_call(Parser *parser, const char *func_name)
{
    int line = curr_line(parser);
    consume(parser, LBRACKET, "expected '('");

    Astnode *call_node = create_ast_node(NODE_CALL, func_name, NULL, DATA_ERROR);
    ast_set_line(call_node, line);

    int cap = 4, count = 0;
    char **arg_lexemes = malloc(sizeof(char *) * cap);

    list_args(parser, call_node, &arg_lexemes, &count, &cap);
    consume(parser, RBRACKET, "expected ')' after arguments");

    register_call_in_symbol_table(parser, func_name, count, arg_lexemes);
    free(arg_lexemes);

    return call_node;
}

static void list_args(Parser *parser, Astnode *parent_node, char ***arg_lexemes, int *arg_count, int *arg_cap)
{
    TokenType tok = curr_token(parser);
    if (tok == ID || tok == INT_CONST || tok == FLOAT_CONST || tok == CHAR_LITERAL)
    {
        char *lex = NULL;
        Astnode *arg_node = arg(parser, &lex);
        ast_add_child(parent_node, arg_node);

        if (*arg_count >= *arg_cap)
        {
            *arg_cap *= 2;
            *arg_lexemes = realloc(*arg_lexemes, sizeof(char *) * (*arg_cap));
        }
        (*arg_lexemes)[(*arg_count)++] = lex;

        list_args2(parser, parent_node, arg_lexemes, arg_count, arg_cap);
    }
}

static void list_args2(Parser *parser, Astnode *parent_node, char ***arg_lexemes, int *arg_count, int *arg_cap)
{
    if (curr_token(parser) == COMMA)
    {
        advance_token(parser);
        char *lex = NULL;
        Astnode *arg_node = arg(parser, &lex);
        ast_add_child(parent_node, arg_node);

        if (*arg_count >= *arg_cap)
        {
            *arg_cap *= 2;
            *arg_lexemes = realloc(*arg_lexemes, sizeof(char *) * (*arg_cap));
        }
        (*arg_lexemes)[(*arg_count)++] = lex;

        list_args2(parser, parent_node, arg_lexemes, arg_count, arg_cap);
    }
}

static Astnode *arg(Parser *parser, char **out_lexeme)
{
    TokenType tok = curr_token(parser);

    if (tok == ID)
    {
        int line = curr_line(parser);
        int pos = parser->position;
        char *lex = curr_lexeme(parser);
        *out_lexeme = lex;
        advance_token(parser);
        if (curr_token(parser) == LBRACKET)
        {
            return function_call(parser, lex);
        }
        Astnode *id_node = create_ast_node(NODE_ID, lex, NULL, DATA_ERROR);
        ast_set_location(id_node, line, pos);
        return id_node;
    }
    else if (tok == INT_CONST)
    {
        *out_lexeme = curr_lexeme(parser);
        Astnode *node = create_ast_node(NODE_INT_CONST, *out_lexeme, NULL, DATA_INT);
        ast_set_location(node, curr_line(parser), parser->position);
        advance_token(parser);
        return node;
    }
    else if (tok == FLOAT_CONST)
    {
        *out_lexeme = curr_lexeme(parser);
        Astnode *node = create_ast_node(NODE_FLOAT_CONST, *out_lexeme, NULL, DATA_FLOAT);
        ast_set_location(node, curr_line(parser), parser->position);
        advance_token(parser);
        return node;
    }
    else if (tok == CHAR_LITERAL)
    {
        *out_lexeme = curr_lexeme(parser);
        Astnode *node = create_ast_node(NODE_CHAR_CONST, *out_lexeme, NULL, DATA_CHAR);
        ast_set_location(node, curr_line(parser), parser->position);
        advance_token(parser);
        return node;
    }

    write_error(parser, "argument must be identifier, number or char");
    *out_lexeme = "";
    advance_token(parser);
    return NULL;
}

int parse_tokens(const TokenList *list, SymbolTableList *tables, AstGlobalMap *ast_map, FILE *error_file)
{
    Parser parser = {
        .list = *list,
        .position = 0,
        .error_file = error_file,
        .all_tables = tables,
        .current_table = NULL,
        .ast_global = ast_map};

    program(&parser);
    return 0;
}
