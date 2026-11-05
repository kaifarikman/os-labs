#ifndef CLI_H
#define CLI_H
#include "table.h"

void cli_print_search_result(const Item *item);
void cli_search_loop(Table *table);
#endif
