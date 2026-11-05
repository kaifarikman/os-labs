#include "../include/table.h"

#include <stdio.h>
#include <stdlib.h>

Table* table_create(size_t size) {
    Table* table = malloc(sizeof(Table));
    if (!table) return NULL;
    table->size = size;
    table->data = NULL;
    if (size > 0) {
        table->data = calloc(size, sizeof(Item));
        if (!table->data) {
            free(table);
            return NULL;
        }
    }
    return table;
}

void table_destroy(Table* table) {
    if (!table) return;
    if (table->data) {
        for (size_t i = 0; i < table->size; ++i) {
            free(table->data[i].value);
        }
        free(table->data);
    }
    free(table);
}

void table_print(Table* table) {
    if (!table || !table->data) return; 
    for (size_t i = 0; i < table->size; ++i) {
        printf("%-2d\t%s", table->data[i].key, table->data[i].value);
        if (i < table->size - 1) printf("\n");
    }
}

void table_swap(Item* a, Item* b) {
    if (!a || !b) return;

    Item tmp = *a;
    *a = *b;
    *b = tmp;
}
