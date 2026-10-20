#include "../src/filter.h"
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int calls, fail_at, live;
void *__real_malloc(size_t);
void *__real_calloc(size_t, size_t);
void *__real_aligned_alloc(size_t, size_t);
void __real_free(void *);

void *__wrap_malloc(size_t n) {
    if (++calls == fail_at) {
        errno = ENOMEM;
        return NULL;
    }
    void *p = __real_malloc(n);
    if (p)
        ++live;
    return p;
}

void *__wrap_calloc(size_t n, size_t size) {
    if (++calls == fail_at) {
        errno = ENOMEM;
        return NULL;
    }
    void *p = __real_calloc(n, size);
    if (p)
        ++live;
    return p;
}

void *__wrap_aligned_alloc(size_t alignment, size_t n) {
    if (++calls == fail_at) {
        errno = ENOMEM;
        return NULL;
    }
    void *p = __real_aligned_alloc(alignment, n);
    if (p)
        ++live;
    return p;
}

void __wrap_free(void *p) {
    if (p)
        --live;
    __real_free(p);
}

int main(void) {
    for (fail_at = 1; fail_at <= 5; ++fail_at) {
        int matrix[] = {1, 2, 3, 4}, original[] = {1, 2, 3, 4};
        calls = live = 0;
        if (median_filter(matrix, 2, 2, 3, 1, 2) != -1 || live ||
            memcmp(matrix, original, sizeof(matrix))) {
            fprintf(stderr, "allocation failure %d: live=%d\n", fail_at, live);
            return 1;
        }
    }
    puts("five allocation failures: resources released, input preserved");
    return 0;
}
