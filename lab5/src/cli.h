#ifndef LAB5_CLI_H
#define LAB5_CLI_H

struct functions {
    float (*derivative)(float, float);
    float (*pi)(int);
};

int run_commands(struct functions *functions, int (*switch_impl)(void *), void *state);
#endif
