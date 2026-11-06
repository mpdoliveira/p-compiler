#include <stdio.h>
#include <stdlib.h>

#include "token.h"

typedef struct Parser
{
    const TokenList list;
    int position;
} Parser;

static TokenType peek_token(Parser *parser)
{
    if (parser->position + 1 < parser->list.count)
    {
        return parser->list.items[parser->position + 1].type;
    }

    return END;
}

static void advance_token(Parser *parser)
{
    parser->position++;
}

static TokenType curr_token(Parser *parser)
{
    return parser->list.items[parser->position].type;
}

static void write_erorr(int line, const char *error_message)
{
    printf("%d : %s\n", line, error_message);
}

static int consume(Parser *parser, const TokenType type, const char *erro_message)
{
    // Unexpexted token type
    if (curr_token(parser) != type)
    {
        write_erorr(parser->list.items[parser->position].line, erro_message);
        return 0;
    }

    // Expected token type
    advance_token(parser);
    return 1;
}

static int type(parser)
{
    if (peek_token(parser) == INT)
    {
        advance_token(parser);
        return;
    }

    if (peek_token(parser) == FLOAT)
    {
        advance_token(parser);
        return;
    }

    if (peek_token(parser) == CHAR)
    {
        advance_token(parser);
        return;
    }

    write_erorr(parser, "type must be Int, Float or Char");
}

static int function_return_type(Parser *parser)
{
}

static int atribution_or_call(Parser *parser)
{
}

static int command(Parser *parser)
{
    if (consume(parser, ID, __func__))
    {
        atribution_or_call(parser);
    }

    else if (consume(parser, WHILE, __func__))
    {
    }

    else if (consume(parser, PRINTLN, __func__))
    {
        consume(parser, LBRACKET, __func__);
        consume(parser, FMT_STRING, __func__);
        consume(parser, COMMA, __func__);

        list_arguments(parser);
    }

    else if (peek_token(parser) == RETURN)
    {
        advance_token(parser);
    }
}

static int variable_list(Parser *parser)
{
    consume(parser, ID, __func__);

    // VarList2
    if (peek_token(parser) == COMMA)
    {
        advance_token(parser);
        variable_list(parser);
    }
}

static int declaration(Parser *parser)
{
    consume(parser, LET, "");

    variable_list(parser);

    consume(parser, COLON, "");

    type(parser);

    consume(parser, SEMICOLON, "");
}

static int sequence(Parser *parser)
{
    // ε
    if (peek_token(parser) == RBRACE)
    {
        return;
    }

    // | Declaration Sequence
    if (peek_token(parser) == LET)
    {
        declaration(parser);
        sequence(parser);
    }

    // | Command Sequence
    else if (peek_token(parser) == ID)
    {
        command(parser);
        sequence(parser);
    }
}

static int block(Parser *parser)
{
    consume(parser, LBRACE, "");

    sequence(parser);

    consume(parser, RBRACE, "");
}

static int parameter_list(Parser *parser)
{
    consume(parser, ID, "");

    consume(parser, COLON, "");

    type(parser);

    if (curr_token(parser) == COMMA)
    {
        parameter_list(parser);
    }
}

static int function_name(Parser *parser)
{
    consume(parser, ID, "");

    consume(parser, MAIN, "");
}

static int function(Parser *parser)
{
    consume(parser, FUNCTION, "functions must commence with fn\n");

    function_name(parser);

    consume(parser, LBRACKET, "");

    if (curr_token(parser) != RBRACKET)
    {
        parameter_list(parser);
        consume(parser, RBRACKET, "");
    }
    advance_token;

    function_return_type(parser);

    block(parser);
}

static int program(Parser *parser)
{
    function(parser);
}