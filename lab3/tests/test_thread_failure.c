#include "../src/filter.h"
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

static int creates, joins;
int __real_pthread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
int __real_pthread_join(pthread_t, void **);

int __wrap_pthread_create(pthread_t *id, const pthread_attr_t *attr, void *(*start)(void *),
                          void *arg) {
    if (++creates == 2)
        return EAGAIN;
    return __real_pthread_create(id, attr, start, arg);
}

int __wrap_pthread_join(pthread_t id, void **result) {
    ++joins;
    return __real_pthread_join(id, result);
}

int main(void) {
    int matrix[] = {1, 2, 3, 4}, original[] = {1, 2, 3, 4};
    if (median_filter(matrix, 2, 2, 3, 1, 2) != -1 || creates != 2 || joins != 1 ||
        memcmp(matrix, original, sizeof(matrix)) != 0) {
        fprintf(stderr, "partial thread creation cleanup failed\n");
        return 1;
    }
    puts("partial thread creation: existing worker joined and input preserved");
    return 0;
}
