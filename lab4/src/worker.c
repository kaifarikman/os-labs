#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>
#include "shared.h"

static int wait_sem(sem_t *s) {
    while (sem_wait(s) < 0) {
        if (errno != EINTR)
            return -1;
    }
    return 0;
}

static int is_unicode_scalar(wchar_t wc) {
    unsigned long code = (unsigned long)wc;
    return code <= 0x10FFFF && (code < 0xD800 || code > 0xDFFF);
}

int main(int argc, char **argv) {
    if (argc != 3 || (strcmp(argv[1], "upper") && strcmp(argv[1], "spaces")))
        return 2;
    char *end;
    errno = 0;
    long fd = strtol(argv[2], &end, 10);
    if (errno || *end || end == argv[2] || fd < 0 || fd > INT_MAX)
        return 2;
    if (!setlocale(LC_ALL, "C.UTF-8"))
        return 1;
    Shared *s = mmap(NULL, sizeof(*s), PROT_READ | PROT_WRITE, MAP_SHARED, (int)fd, 0);
    if (s == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    if (close((int)fd) < 0) {
        perror("close");
        munmap(s, sizeof(*s));
        return 1;
    }
    int upper = !strcmp(argv[1], "upper"), rc = 0;
    sem_t *mine = upper ? &s->upper_ready : &s->spaces_ready;
    sem_t *next = upper ? &s->spaces_ready : &s->result_ready;
    mbstate_t input_state = {0}, output_state = {0};
    unsigned char output[CAPACITY];
    fprintf(stderr, "worker %s: pid=%ld\n", argv[1], (long)getpid());
    for (;;) {
        if (wait_sem(mine) < 0) {
            perror("sem_wait");
            rc = 1;
            break;
        }
        if (s->type == DATA) {
            size_t out = 0;
            if (s->length > CAPACITY || (upper && s->length > CHUNK))
                s->type = ERROR;
            for (size_t i = 0; s->type == DATA && i < s->length; i++) {
                wchar_t wc;
                size_t n = mbrtowc(&wc, (const char *)&s->data[i], 1, &input_state);
                if (n == (size_t)-2)
                    continue;
                if (n == (size_t)-1 || !is_unicode_scalar(wc)) {
                    s->type = ERROR;
                    break;
                }
                if (upper)
                    wc = towupper(wc);
                else if (wc != L'\n' && iswspace(wc))
                    wc = L'_';
                char encoded[MB_LEN_MAX];
                n = wcrtomb(encoded, wc, &output_state);
                if (n == (size_t)-1 || n > CAPACITY - out) {
                    s->type = ERROR;
                    break;
                }
                memcpy(output + out, encoded, n);
                out += n;
            }
            if (s->type == DATA) {
                memcpy(s->data, output, out);
                s->length = out;
            }
        } else if (s->type == END && !mbsinit(&input_state)) {
            s->type = ERROR;
        }
        int finished = s->type != DATA;
        if (sem_post(next) < 0) {
            perror("sem_post");
            rc = 1;
            break;
        }
        if (finished)
            break;
    }
    if (munmap(s, sizeof(*s)) < 0) {
        perror("munmap");
        rc = 1;
    }
    return rc;
}
