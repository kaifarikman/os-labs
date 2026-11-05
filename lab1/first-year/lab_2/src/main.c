#include "../include/io.h"
#include "../include/sort.h"
#include "../include/table.h"
#include "../include/cli.h"

#include <stdio.h>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("ошибка аргументов командной строки");
        return 1;
    }
    Table *table = table_read_from_file(argv[1]);

    if (!table) {
        printf("ошибка создания таблицы!");
        return 1;
    }

    bubble_sort(table);
    table_print(table);
    printf("\n");
    cli_search_loop(table);

    table_destroy(table);
    return 0;
}