#define _GNU_SOURCE
#include "filter.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

enum { SCRATCH_ALIGNMENT = 256 };

typedef struct {
    const int *input;
    int *output;
    int *scratch;
    size_t rows, cols, radius, first, end, id;
} Job;

static int compare(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static size_t clamp_offset(size_t pos, size_t delta, size_t radius, size_t size) {
    if (delta < radius) {
        size_t d = radius - delta;
        return d > pos ? 0 : pos - d;
    }
    size_t d = delta - radius;
    return d >= size - pos ? size - 1 : pos + d;
}

static void *worker(void *arg) {
    Job *j = arg;
    size_t side = 2 * j->radius + 1;
    fprintf(stderr, "thread %zu: pid=%ld tid=%ld rows=[%zu,%zu)\n", j->id, (long)getpid(),
            (long)syscall(SYS_gettid), j->first, j->end);
    for (size_t r = j->first; r < j->end; r++)
        for (size_t c = 0; c < j->cols; c++) {
            size_t n = 0;
            for (size_t y = 0; y < side; y++)
                for (size_t x = 0; x < side; x++) {
                    size_t rr = clamp_offset(r, y, j->radius, j->rows);
                    size_t cc = clamp_offset(c, x, j->radius, j->cols);
                    j->scratch[n++] = j->input[rr * j->cols + cc];
                }
            qsort(j->scratch, n, sizeof(int), compare);
            j->output[r * j->cols + c] = j->scratch[n / 2];
        }
    return NULL;
}

int median_filter(int *matrix, size_t rows, size_t cols, size_t window, size_t iterations,
                  size_t threads) {
    if (!iterations)
        return 0;
    if (!threads) {
        fprintf(stderr, "thread count must be positive\n");
        return -1;
    }
    if (threads > rows)
        threads = rows;
    if (rows > SIZE_MAX / cols || rows * cols > SIZE_MAX / sizeof(int) ||
        window > SIZE_MAX / window || window * window > SIZE_MAX / sizeof(int) ||
        window * window * sizeof(int) > SIZE_MAX - (SCRATCH_ALIGNMENT - 1)) {
        fprintf(stderr, "matrix or window too large\n");
        return -1;
    }
    size_t bytes = rows * cols * sizeof(int);
    size_t scratch_bytes = (window * window * sizeof(int) + SCRATCH_ALIGNMENT - 1) /
                           SCRATCH_ALIGNMENT * SCRATCH_ALIGNMENT;
    /* With overcommit malloc may succeed and the process is killed later, when the
       pages are touched, so the total size is compared with physical memory first. */
    long pages = sysconf(_SC_PHYS_PAGES), page_size = sysconf(_SC_PAGESIZE);
    if (pages > 0 && page_size > 0) {
        size_t limit = (size_t)pages > SIZE_MAX / (size_t)page_size
                           ? SIZE_MAX
                           : (size_t)pages * (size_t)page_size;
        /* Two matrix buffers plus one window buffer per thread. */
        if (bytes > limit / 2 || scratch_bytes > (limit - 2 * bytes) / threads) {
            fprintf(stderr, "matrix or window too large for physical memory (%zu bytes)\n", limit);
            return -1;
        }
    }
    int *other = malloc(bytes);
    pthread_t *ids = calloc(threads, sizeof(*ids));
    Job *jobs = calloc(threads, sizeof(*jobs));
    if (!other || !ids || !jobs) {
        perror("allocation");
        free(other);
        free(ids);
        free(jobs);
        return -1;
    }
    int failed = 0;
    for (size_t i = 0; i < threads; i++) {
        jobs[i].scratch = aligned_alloc(SCRATCH_ALIGNMENT, scratch_bytes);
        if (!jobs[i].scratch) {
            perror("allocation");
            failed = 1;
            break;
        }
    }
    int *src = matrix, *dst = other;
    for (size_t step = 0; step < iterations && !failed; step++) {
        size_t created = 0;
        for (size_t i = 0; i < threads; i++) {
            jobs[i].input = src;
            jobs[i].output = dst;
            jobs[i].rows = rows;
            jobs[i].cols = cols;
            jobs[i].radius = window / 2;
            jobs[i].first = (rows / threads) * i + (i < rows % threads ? i : rows % threads);
            jobs[i].end = jobs[i].first + rows / threads + (i < rows % threads);
            jobs[i].id = i;
            int rc = pthread_create(&ids[i], NULL, worker, &jobs[i]);
            if (rc) {
                fprintf(stderr, "pthread_create: %s\n", strerror(rc));
                failed = 1;
                break;
            }
            created++;
        }
        for (size_t i = 0; i < created; i++) {
            int rc = pthread_join(ids[i], NULL);
            if (rc) {
                fprintf(stderr, "pthread_join: %s\n", strerror(rc));
                abort();
            }
        }
        if (!failed) {
            int *tmp = src;
            src = dst;
            dst = tmp;
        }
    }
    if (!failed && src != matrix)
        memcpy(matrix, src, bytes);
    for (size_t i = 0; i < threads; i++)
        free(jobs[i].scratch);
    free(jobs);
    free(ids);
    free(other);
    return failed ? -1 : 0;
}
