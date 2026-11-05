#include "../include/cli.h"
#include "../include/search.h"
#include <stdio.h>

void cli_print_search_result(const Item *item) {
    if (item == NULL) {
        printf("элемента нет\n");
        return;
    }
    printf("%d %s\n", item->key, item->value);
}

void cli_search_loop(Table *table) {
    int key;
    while (scanf("%d", &key) == 1) {
        Item *item = binary_search(table, key);
        cli_print_search_result(item);
    }
}