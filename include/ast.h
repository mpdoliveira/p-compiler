#ifndef AST_H
#define AST_H

#include <stdio.h>
#include "symbol_table.h"

typedef enum
{
    NODE_FUNCTION,
    NODE_REL_OP,
    NODE_ARIT_OP,
    NODE_ASSIGN,
    NODE_IF,
    NODE_WHILE,
    NODE_PRINT,
    NODE_RETURN,
    NODE_CALL,
    NODE_BLOCO,
    NODE_ID,
    NODE_INT_CONST,
    NODE_FLOAT_CONST,
    NODE_CHAR_CONST
} NodeType;

typedef struct Astnode
{
    NodeType node_type;
    struct Astnode **children;
    int num_children;
    int cap_children;
    DataTypes data_type;
    char *op;
    char *lexeme;
    int line;
    int token_pos;
} Astnode;

typedef struct AstEntry
{
    char *func_name;
    Astnode *root;
} AstEntry;

typedef struct AstGlobalMap
{
    AstEntry *items;
    int count;
    int capacity;
} AstGlobalMap;

Astnode *create_ast_node(NodeType type, const char *lexeme, const char *op, DataTypes data_type);
void ast_set_line(Astnode *node, int line);
void ast_set_location(Astnode *node, int line, int token_pos);
void ast_add_child(Astnode *parent, Astnode *child);
void print_ast(Astnode *node, int depth, FILE *out);
void free_ast(Astnode *node);

AstGlobalMap create_ast_global_map(void);
void ast_global_insert(AstGlobalMap *map, const char *func_name, Astnode *root);
void print_all_asts(AstGlobalMap *map, FILE *out);
void free_ast_global_map(AstGlobalMap *map);

#endif
