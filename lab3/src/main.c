#define _POSIX_C_SOURCE 200809L
#include "filter.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static int number(const char *s, size_t *out, int zero_ok) {
    char *end;
    errno = 0;
    if (!isdigit((unsigned char)*s))
        return -1;
    unsigned long long n = strtoull(s, &end, 10);
    if (errno || *end || n > SIZE_MAX || (!zero_ok && !n))
        return -1;
    *out = (size_t)n;
    return 0;
}

static int read_integer(long long *value) {
    char token[128], *end;
    size_t length = 0;
    int ch;
    while ((ch = getchar()) != EOF && isspace(ch)) {
    }
    for (; ch != EOF && !isspace(ch); ch = getchar()) {
        if (ch == '\0' || length == sizeof(token) - 1)
            return -1;
        token[length++] = (char)ch;
    }
    if (ferror(stdin) || length == 0)
        return -1;
    token[length] = '\0';
    errno = 0;
    long long n = strtoll(token, &end, 10);
    if (errno || *end)
        return -1;
    *value = n;
    return 0;
}

int main(int argc, char **argv) {
    size_t threads = 0, window = 0, iterations = 0;
    int seen = 0, opt;
    while ((opt = getopt(argc, argv, "t:w:k:")) != -1) {
        if (opt == 't' && number(optarg, &threads, 0) == 0)
            seen |= 1;
        else if (opt == 'w' && number(optarg, &window, 0) == 0)
            seen |= 2;
        else if (opt == 'k' && number(optarg, &iterations, 1) == 0)
            seen |= 4;
        else {
            fprintf(stderr, "usage: %s -t threads -w odd_window -k iterations\n", argv[0]);
            return 2;
        }
    }
    if (seen != 7 || optind != argc || window % 2 == 0) {
        fprintf(stderr, "provide -t, odd -w, and -k\n");
        return 2;
    }
    long long row_value, col_value;
    if (read_integer(&row_value) < 0 || read_integer(&col_value) < 0 || row_value <= 0 ||
        col_value <= 0 || (unsigned long long)row_value > SIZE_MAX ||
        (unsigned long long)col_value > SIZE_MAX) {
        fprintf(stderr, "invalid matrix dimensions\n");
        return 1;
    }
    size_t rows = (size_t)row_value, cols = (size_t)col_value;
    if (rows > SIZE_MAX / cols || rows * cols > SIZE_MAX / sizeof(int)) {
        fprintf(stderr, "matrix too large\n");
        return 1;
    }
    int *matrix = malloc(rows * cols * sizeof(*matrix));
    if (!matrix) {
        perror("malloc");
        return 1;
    }
    for (size_t i = 0; i < rows * cols; i++) {
        long long v;
        if (read_integer(&v) < 0 || v < INT_MIN || v > INT_MAX) {
            fprintf(stderr, "invalid matrix element %zu\n", i);
            free(matrix);
            return 1;
        }
        matrix[i] = (int)v;
    }
    int ch;
    while ((ch = getchar()) != EOF && isspace(ch)) {
    }
    if (ch != EOF || ferror(stdin)) {
        fprintf(stderr, "unexpected data after matrix\n");
        free(matrix);
        return 1;
    }
    struct timespec a, b;
    if (clock_gettime(CLOCK_MONOTONIC, &a) < 0) {
        perror("clock_gettime");
        free(matrix);
        return 1;
    }
    int rc = median_filter(matrix, rows, cols, window, iterations, threads);
    if (clock_gettime(CLOCK_MONOTONIC, &b) < 0) {
        perror("clock_gettime");
        free(matrix);
        return 1;
    }
    if (rc < 0) {
        free(matrix);
        return 1;
    }
    fprintf(stderr, "elapsed_seconds=%.6f\n",
            (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9);
    for (size_t r = 0; r < rows; r++) {
        for (size_t c = 0; c < cols; c++)
            if (printf("%s%d", c ? " " : "", matrix[r * cols + c]) < 0) {
                perror("stdout");
                free(matrix);
                return 1;
            }
        if (putchar('\n') == EOF) {
            perror("stdout");
            free(matrix);
            return 1;
        }
    }
    free(matrix);
    if (fflush(stdout) == EOF) {
        perror("stdout");
        return 1;
    }
    return 0;
}
