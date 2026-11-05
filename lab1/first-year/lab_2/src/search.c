#include "../include/search.h"
#include <stddef.h>


Item* binary_search(Table* table, int key) {
    if (!table || !table->data || table->size == 0) return NULL;
    
    size_t left = 0, right = table->size, mid;

    while (left < right) {
        mid = left + (right - left) / 2;

        if (table->data[mid].key == key) {
            return &table->data[mid];
        }

        if (table->data[mid].key < key) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }

    return NULL;
}