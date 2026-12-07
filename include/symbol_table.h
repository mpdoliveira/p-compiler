#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <stdio.h>

typedef enum
{
    DATA_ERROR = -1,
    DATA_INT = 0,
    DATA_FLOAT = 1,
    DATA_CHAR = 2,
    DATA_VOID = 3
} DataTypes;

typedef struct FunctionRegister
{
    char *name;
    int num_args;
    char **args;
} FunctionRegister;

typedef struct SymbolEntry
{
    char *name;
    DataTypes datatype;
    int is_param;
    int pos_param;
    int is_func_call;
    int decl_line;
    int decl_pos;
    FunctionRegister **call_refs;
    int num_calls;
    int cap_calls;
} SymbolEntry;

typedef struct Redeclaration
{
    char *name;
    int line;
} Redeclaration;

typedef struct SymbolTable
{
    char *scope_name;
    DataTypes ret_type;
    int decl_line;
    SymbolEntry *entries;
    int count;
    int capacity;
    Redeclaration *redeclarations;
    int num_redeclarations;
    int cap_redeclarations;
} SymbolTable;

typedef struct SymbolTableList
{
    SymbolTable **tables;
    int count;
    int capacity;
} SymbolTableList;

// Funções de gerenciamento da lista de tabelas
SymbolTableList create_symbol_table_list(void);
void add_symbol_table(SymbolTableList *list, SymbolTable *table);
SymbolTable *find_symbol_table(SymbolTableList *list, const char *scope_name);
void print_all_symbol_tables(SymbolTableList *list, FILE *out);
void free_symbol_table_list(SymbolTableList *list);

// Funções de gerenciamento de uma tabela de escopo
SymbolTable *create_symbol_table(const char *scope_name, DataTypes ret_type);
SymbolEntry *insert_symbol(SymbolTable *table, const char *name, DataTypes datatype, int is_param, int pos_param);
SymbolEntry *insert_call_symbol(SymbolTable *table, const char *name, DataTypes datatype);
SymbolEntry *lookup_symbol(SymbolTable *table, const char *name);
SymbolEntry *lookup_variable(SymbolTable *table, const char *name);
SymbolEntry *lookup_call_symbol(SymbolTable *table, const char *name);
void record_redeclaration(SymbolTable *table, const char *name, int line);

// Funções para registro de chamadas de função
FunctionRegister *create_function_register(const char *name, int num_args, char **args);
void add_call_register(SymbolEntry *entry, FunctionRegister *reg);

// Utilitários
const char *datatype_to_string(DataTypes type);

#endif
