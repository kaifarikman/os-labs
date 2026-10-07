#define _POSIX_C_SOURCE 200809L
#include <locale.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>

static int is_unicode_scalar(wchar_t wc) {
    unsigned long code = (unsigned long)wc;
    return code <= 0x10FFFF && (code < 0xD800 || code > 0xDFFF);
}

int main(int argc, char **argv) {
    if (argc != 2 || (strcmp(argv[1], "upper") && strcmp(argv[1], "spaces"))) {
        fprintf(stderr, "usage: worker upper|spaces\n");
        return 2;
    }
    if (!setlocale(LC_ALL, "C.UTF-8")) {
        fprintf(stderr, "C.UTF-8 locale is unavailable\n");
        return 1;
    }
    if (signal(SIGPIPE, SIG_DFL) == SIG_ERR) {
        perror("signal");
        return 1;
    }
    fprintf(stderr, "worker %s: pid=%ld\n", argv[1], (long)getpid());
    mbstate_t state = {0};
    int byte;
    while ((byte = getchar()) != EOF) {
        char encoded = (char)byte;
        wchar_t decoded;
        size_t used = mbrtowc(&decoded, &encoded, 1, &state);
        if (used == (size_t)-2)
            continue;
        if (used == (size_t)-1 || !is_unicode_scalar(decoded)) {
            fprintf(stderr, "invalid UTF-8\n");
            return 1;
        }
        wint_t ch = (wint_t)decoded;
        if (!strcmp(argv[1], "upper"))
            ch = towupper(ch);
        else if (ch != L'\n' && iswspace(ch))
            ch = L'_';
        if (fputwc(ch, stdout) == WEOF) {
            perror("write");
            return 1;
        }
        if (ch == L'\n' && fflush(stdout) == EOF) {
            perror("flush");
            return 1;
        }
    }
    if (ferror(stdin)) {
        perror("read");
        return 1;
    }
    if (!mbsinit(&state)) {
        fprintf(stderr, "truncated UTF-8 sequence\n");
        return 1;
    }
    if (fflush(stdout) == EOF) {
        perror("flush");
        return 1;
    }
    return 0;
}
