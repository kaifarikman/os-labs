#ifndef TABLE_H
#define TABLE_H
#include <stddef.h>

typedef struct {
    int key;
    char* value;
} Item;
typedef struct {
    Item* data;
    size_t size;
} Table;

Table* table_create(size_t size);
void table_destroy(Table* table);
void table_destroy(Table* table);
void table_print(Table* table);

void table_swap(Item* a, Item* b);

#endif