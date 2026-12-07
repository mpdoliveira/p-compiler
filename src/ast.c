#include <stdlib.h>
#include <string.h>
#include "ast.h"

static char *dup_str_ast(const char *s)
{
    if (!s)
        return NULL;
    char *copy = malloc(strlen(s) + 1);
    if (copy)
        strcpy(copy, s);
    return copy;
}

static const char *node_type_name(NodeType type)
{
    switch (type)
    {
    case NODE_FUNCTION:
        return "FunctionNode";
    case NODE_REL_OP:
        return "RelOp";
    case NODE_ARIT_OP:
        return "AritOp";
    case NODE_ASSIGN:
        return "AssignNode";
    case NODE_IF:
        return "IfNode";
    case NODE_WHILE:
        return "WhileNode";
    case NODE_PRINT:
        return "PrintNode";
    case NODE_RETURN:
        return "ReturnNode";
    case NODE_CALL:
        return "CallNode";
    case NODE_BLOCO:
        return "Bloco";
    case NODE_ID:
        return "IdNode";
    case NODE_INT_CONST:
        return "IntconstNode";
    case NODE_FLOAT_CONST:
        return "FloatconstNode";
    case NODE_CHAR_CONST:
        return "CharconstNode";
    default:
        return "UnknownNode";
    }
}

Astnode *create_ast_node(NodeType type, const char *lexeme, const char *op, DataTypes data_type)
{
    Astnode *node = malloc(sizeof(Astnode));
    node->node_type = type;
    node->children = NULL;
    node->num_children = 0;
    node->cap_children = 0;
    node->data_type = data_type;
    node->op = dup_str_ast(op);
    node->lexeme = dup_str_ast(lexeme);
    node->line = 0;
    node->token_pos = -1;
    return node;
}

void ast_set_line(Astnode *node, int line)
{
    if (node)
    {
        node->line = line;
    }
}

void ast_set_location(Astnode *node, int line, int token_pos)
{
    if (node)
    {
        node->line = line;
        node->token_pos = token_pos;
    }
}

void ast_add_child(Astnode *parent, Astnode *child)
{
    if (!parent || !child)
        return;

    if (parent->children == NULL)
    {
        parent->cap_children = 4;
        parent->children = malloc(sizeof(Astnode *) * parent->cap_children);
    }
    else if (parent->num_children >= parent->cap_children)
    {
        parent->cap_children *= 2;
        parent->children = realloc(parent->children, sizeof(Astnode *) * parent->cap_children);
    }

    parent->children[parent->num_children++] = child;
}

void print_ast(Astnode *node, int depth, FILE *out)
{
    if (!node)
        return;

    for (int i = 0; i < depth; i++)
    {
        fprintf(out, "  ");
    }

    fprintf(out, "%s", node_type_name(node->node_type));
    if (node->op)
    {
        fprintf(out, " (op: %s)", node->op);
    }
    if (node->lexeme)
    {
        fprintf(out, " [%s]", node->lexeme);
    }
    if (node->data_type != DATA_ERROR && node->node_type != NODE_BLOCO &&
        node->node_type != NODE_IF && node->node_type != NODE_WHILE &&
        node->node_type != NODE_PRINT)
    {
        fprintf(out, " : %s", datatype_to_string(node->data_type));
    }
    fprintf(out, "\n");

    for (int i = 0; i < node->num_children; i++)
    {
        print_ast(node->children[i], depth + 1, out);
    }
}

void free_ast(Astnode *node)
{
    if (!node)
        return;

    for (int i = 0; i < node->num_children; i++)
    {
        free_ast(node->children[i]);
    }
    free(node->children);
    free(node->op);
    free(node->lexeme);
    free(node);
}

AstGlobalMap create_ast_global_map(void)
{
    AstGlobalMap map;
    map.capacity = 8;
    map.count = 0;
    map.items = malloc(sizeof(AstEntry) * map.capacity);
    return map;
}

void ast_global_insert(AstGlobalMap *map, const char *func_name, Astnode *root)
{
    if (map->count >= map->capacity)
    {
        map->capacity *= 2;
        map->items = realloc(map->items, sizeof(AstEntry) * map->capacity);
    }
    map->items[map->count].func_name = dup_str_ast(func_name);
    map->items[map->count].root = root;
    map->count++;
}

void print_all_asts(AstGlobalMap *map, FILE *out)
{
    for (int i = 0; i < map->count; i++)
    {
        fprintf(out, "=== ASA of function %s ===\n", map->items[i].func_name);
        print_ast(map->items[i].root, 0, out);
        fprintf(out, "\n");
    }
}

void free_ast_global_map(AstGlobalMap *map)
{
    for (int i = 0; i < map->count; i++)
    {
        free(map->items[i].func_name);
        free_ast(map->items[i].root);
    }
    free(map->items);
}
