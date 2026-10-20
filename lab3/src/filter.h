#ifndef FILTER_H
#define FILTER_H
#include <stddef.h>
int median_filter(int *matrix, size_t rows, size_t cols, size_t window, size_t iterations,
                  size_t threads);
#endif
