#define _POSIX_C_SOURCE 200809L
#include "cli.h"
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_float(const char *s, float *value) {
    char *end;
    errno = 0;
    *value = strtof(s, &end);
    int usable_underflow =
        errno == ERANGE && *value != 0 && *value >= -FLT_MIN && *value <= FLT_MIN;
    return end != s && !*end && isfinite(*value) && (errno == 0 || usable_underflow);
}

static int parse_k(const char *s, int *value) {
    char *end;
    errno = 0;
    long k = strtol(s, &end, 10);
    if (end == s || *end || errno || k < 1 || k > INT_MAX)
        return 0;
    *value = (int)k;
    return 1;
}

int run_commands(struct functions *f, int (*switch_impl)(void *), void *state) {
    char *line = NULL;
    size_t capacity = 0;
    int status = 0;
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return 1;
    }
    for (;;) {
        errno = 0;
        ssize_t length = getline(&line, &capacity, stdin);
        if (length < 0) {
            if (!feof(stdin)) {
                perror("getline");
                status = 1;
            }
            break;
        }
        if (memchr(line, '\0', (size_t)length))
            goto invalid;
        char *save = NULL, *tokens[4];
        int count = 0;
        for (char *p = strtok_r(line, " \t\r\n\v\f", &save); p;
             p = strtok_r(NULL, " \t\r\n\v\f", &save)) {
            if (count == 4)
                goto invalid;
            tokens[count++] = p;
        }
        if (!count)
            continue;
        float result, a, h;
        int k;
        if (!strcmp(tokens[0], "0") && count == 1 && switch_impl) {
            if (switch_impl(state)) {
                status = 1;
                break;
            }
            continue;
        } else if (!strcmp(tokens[0], "1") && count == 3 && parse_float(tokens[1], &a) &&
                   parse_float(tokens[2], &h) && h != 0) {
            result = f->derivative(a, h);
        } else if (!strcmp(tokens[0], "2") && count == 2 && parse_k(tokens[1], &k)) {
            result = f->pi(k);
        } else
            goto invalid;
        if (!isfinite(result)) {
            fprintf(stderr, "non-finite result\n");
            status = 1;
            break;
        }
        if (printf("%.9g\n", (double)result) < 0 || fflush(stdout) == EOF) {
            perror("stdout");
            status = 1;
            break;
        }
        continue;
    invalid:
        fprintf(stderr, "invalid command: expected 1 A h, 2 K%s\n", switch_impl ? ", or 0" : "");
        status = 1;
        break;
    }
    free(line);
    return status;
}
