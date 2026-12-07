#include <stdlib.h>
#include <string.h>
#include "symbol_table.h"

static char *dup_str(const char *s)
{
    if (!s)
        return NULL;
    char *copy = malloc(strlen(s) + 1);
    if (copy)
        strcpy(copy, s);
    return copy;
}

const char *datatype_to_string(DataTypes type)
{
    switch (type)
    {
    case DATA_INT:
        return "DataTypes::int";
    case DATA_FLOAT:
        return "DataTypes::float";
    case DATA_CHAR:
        return "DataTypes::char";
    case DATA_VOID:
        return "DataTypes::void";
    default:
        return "DataTypes::error";
    }
}

SymbolTableList create_symbol_table_list(void)
{
    SymbolTableList list;
    list.capacity = 8;
    list.count = 0;
    list.tables = malloc(sizeof(SymbolTable *) * list.capacity);
    return list;
}

void add_symbol_table(SymbolTableList *list, SymbolTable *table)
{
    if (list->count >= list->capacity)
    {
        list->capacity *= 2;
        list->tables = realloc(list->tables, sizeof(SymbolTable *) * list->capacity);
    }
    list->tables[list->count++] = table;
}

SymbolTable *find_symbol_table(SymbolTableList *list, const char *scope_name)
{
    for (int i = 0; i < list->count; i++)
    {
        if (strcmp(list->tables[i]->scope_name, scope_name) == 0)
        {
            return list->tables[i];
        }
    }
    return NULL;
}

SymbolTable *create_symbol_table(const char *scope_name, DataTypes ret_type)
{
    SymbolTable *table = malloc(sizeof(SymbolTable));
    table->scope_name = dup_str(scope_name);
    table->ret_type = ret_type;
    table->decl_line = 0;
    table->capacity = 10;
    table->count = 0;
    table->entries = malloc(sizeof(SymbolEntry) * table->capacity);
    table->redeclarations = NULL;
    table->num_redeclarations = 0;
    table->cap_redeclarations = 0;
    return table;
}

SymbolEntry *lookup_symbol(SymbolTable *table, const char *name)
{
    for (int i = 0; i < table->count; i++)
    {
        if (strcmp(table->entries[i].name, name) == 0)
        {
            return &table->entries[i];
        }
    }
    return NULL;
}

SymbolEntry *lookup_variable(SymbolTable *table, const char *name)
{
    for (int i = 0; i < table->count; i++)
    {
        if (!table->entries[i].is_func_call && strcmp(table->entries[i].name, name) == 0)
        {
            return &table->entries[i];
        }
    }
    return NULL;
}

SymbolEntry *lookup_call_symbol(SymbolTable *table, const char *name)
{
    for (int i = 0; i < table->count; i++)
    {
        if (table->entries[i].is_func_call && strcmp(table->entries[i].name, name) == 0)
        {
            return &table->entries[i];
        }
    }
    return NULL;
}

static SymbolEntry *append_symbol_entry(SymbolTable *table, const char *name, DataTypes datatype, int is_param, int pos_param, int is_func_call)
{
    if (table->count >= table->capacity)
    {
        table->capacity *= 2;
        table->entries = realloc(table->entries, sizeof(SymbolEntry) * table->capacity);
    }

    SymbolEntry *entry = &table->entries[table->count++];
    entry->name = dup_str(name);
    entry->datatype = datatype;
    entry->is_param = is_param;
    entry->pos_param = pos_param;
    entry->is_func_call = is_func_call;
    entry->decl_line = 0;
    entry->decl_pos = -1;
    entry->call_refs = NULL;
    entry->num_calls = 0;
    entry->cap_calls = 0;

    return entry;
}

SymbolEntry *insert_symbol(SymbolTable *table, const char *name, DataTypes datatype, int is_param, int pos_param)
{
    SymbolEntry *existing = lookup_variable(table, name);
    if (existing != NULL)
    {
        return existing;
    }

    return append_symbol_entry(table, name, datatype, is_param, pos_param, 0);
}

SymbolEntry *insert_call_symbol(SymbolTable *table, const char *name, DataTypes datatype)
{
    SymbolEntry *existing = lookup_call_symbol(table, name);
    if (existing != NULL)
    {
        return existing;
    }

    return append_symbol_entry(table, name, datatype, 0, -1, 1);
}

void record_redeclaration(SymbolTable *table, const char *name, int line)
{
    if (!table || !name)
        return;

    if (table->redeclarations == NULL)
    {
        table->cap_redeclarations = 4;
        table->redeclarations = malloc(sizeof(Redeclaration) * table->cap_redeclarations);
    }
    else if (table->num_redeclarations >= table->cap_redeclarations)
    {
        table->cap_redeclarations *= 2;
        table->redeclarations = realloc(table->redeclarations, sizeof(Redeclaration) * table->cap_redeclarations);
    }

    table->redeclarations[table->num_redeclarations].name = dup_str(name);
    table->redeclarations[table->num_redeclarations].line = line;
    table->num_redeclarations++;
}

FunctionRegister *create_function_register(const char *name, int num_args, char **args)
{
    FunctionRegister *reg = malloc(sizeof(FunctionRegister));
    reg->name = dup_str(name);
    reg->num_args = num_args;
    if (num_args > 0)
    {
        reg->args = malloc(sizeof(char *) * num_args);
        for (int i = 0; i < num_args; i++)
        {
            reg->args[i] = dup_str(args[i]);
        }
    }
    else
    {
        reg->args = NULL;
    }
    return reg;
}

void add_call_register(SymbolEntry *entry, FunctionRegister *reg)
{
    if (entry->call_refs == NULL)
    {
        entry->cap_calls = 4;
        entry->call_refs = malloc(sizeof(FunctionRegister *) * entry->cap_calls);
    }
    else if (entry->num_calls >= entry->cap_calls)
    {
        entry->cap_calls *= 2;
        entry->call_refs = realloc(entry->call_refs, sizeof(FunctionRegister *) * entry->cap_calls);
    }
    entry->call_refs[entry->num_calls++] = reg;
}

void print_all_symbol_tables(SymbolTableList *list, FILE *out)
{
    for (int i = 0; i < list->count; i++)
    {
        SymbolTable *t = list->tables[i];
        fprintf(out, "Tabela de simbolos de %s:\n", t->scope_name);
        fprintf(out, "%-12s %-12s %-18s %-10s %-10s %s\n",
                "chave", "name", "datatype", "is_param", "pos_param", "call_refs");

        for (int j = 0; j < t->count; j++)
        {
            SymbolEntry *e = &t->entries[j];
            fprintf(out, "%-12s %-12s %-18s %-10s %-10d ",
                    e->name,
                    e->name,
                    datatype_to_string(e->datatype),
                    e->is_param ? "true" : "false",
                    e->pos_param);

            if (e->num_calls == 0)
            {
                fprintf(out, "NULL\n");
            }
            else
            {
                for (int c = 0; c < e->num_calls; c++)
                {
                    FunctionRegister *reg = e->call_refs[c];
                    fprintf(out, "[name: %s, num_args: %d, args: (", reg->name, reg->num_args);
                    for (int a = 0; a < reg->num_args; a++)
                    {
                        fprintf(out, "%s%s", reg->args[a], (a < reg->num_args - 1) ? ", " : "");
                    }
                    fprintf(out, ")] ");
                }
                fprintf(out, "\n");
            }
        }
        fprintf(out, "ret_type(%s) = %s\n\n", t->scope_name, datatype_to_string(t->ret_type));
    }
}

void free_symbol_table_list(SymbolTableList *list)
{
    for (int i = 0; i < list->count; i++)
    {
        SymbolTable *t = list->tables[i];
        for (int j = 0; j < t->count; j++)
        {
            SymbolEntry *e = &t->entries[j];
            free(e->name);
            for (int c = 0; c < e->num_calls; c++)
            {
                FunctionRegister *reg = e->call_refs[c];
                free(reg->name);
                for (int a = 0; a < reg->num_args; a++)
                {
                    free(reg->args[a]);
                }
                free(reg->args);
                free(reg);
            }
            free(e->call_refs);
        }
        free(t->entries);
        for (int r = 0; r < t->num_redeclarations; r++)
        {
            free(t->redeclarations[r].name);
        }
        free(t->redeclarations);
        free(t->scope_name);
        free(t);
    }
    free(list->tables);
}
