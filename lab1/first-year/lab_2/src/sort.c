#include "../include/table.h"
#include "../include/sort.h"

#include <stddef.h>
#include <stdbool.h>

static bool cmp(int* a, int* b) {
    return *a > *b;
}

void bubble_sort(Table *table) {
    if (!table || !table->data || table->size < 2) return;
    for (size_t i = 0; i < table->size; ++i) {
        for (size_t j = 0; j < table->size - i - 1; ++j) {
            if (cmp(&table->data[j].key, &table->data[j + 1].key)) {
                table_swap(&table->data[j], &table->data[j + 1]);
            }
        }
    }
}
