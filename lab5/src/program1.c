#include "api.h"
#include "cli.h"
#include <stdio.h>

int main(void) {
    struct functions f = {Derivative, Pi};
    if (fprintf(stderr, "implementation 1 (linked)\n") < 0 || fflush(stderr) == EOF)
        return 1;
    return run_commands(&f, NULL, NULL);
}
