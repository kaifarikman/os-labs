#include "cli.h"
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

struct library {
    void *handle;
    struct functions f;
    int index;
};

static int release(void *handle) {
    if (handle && dlclose(handle) != 0) {
        fprintf(stderr, "dlclose: %s\n", dlerror());
        return 1;
    }
    return 0;
}

static void *find(void *handle, const char *name) {
    dlerror();
    void *symbol = dlsym(handle, name);
    const char *error = dlerror();
    if (error || !symbol) {
        fprintf(stderr, "dlsym %s: %s\n", name, error ? error : "null address");
        return NULL;
    }
    return symbol;
}

static int load(struct library *lib, int index) {
    const char *paths[] = {"./libimpl1.so", "./libimpl2.so"};
    void *handle = dlopen(paths[index], RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        fprintf(stderr, "dlopen %s: %s\n", paths[index], dlerror());
        return 1;
    }
    void *derivative = find(handle, "Derivative");
    void *pi = derivative ? find(handle, "Pi") : NULL;
    if (!pi) {
        release(handle);
        return 1;
    }
    struct functions f;
    _Static_assert(sizeof(f.derivative) == sizeof(void *), "POSIX function pointer size");
    _Static_assert(sizeof(f.pi) == sizeof(void *), "POSIX function pointer size");
    memcpy(&f.derivative, &derivative, sizeof(f.derivative));
    memcpy(&f.pi, &pi, sizeof(f.pi));
    void *old = lib->handle;
    lib->handle = NULL;
    lib->f = (struct functions){0};
    if (release(old)) {
        release(handle);
        return 1;
    }
    lib->handle = handle;
    lib->f = f;
    lib->index = index;
    if (fprintf(stderr, "implementation %d (runtime)\n", index + 1) < 0 || fflush(stderr) == EOF)
        return 1;
    return 0;
}

static int switch_library(void *state) {
    struct library *lib = state;
    return load(lib, 1 - lib->index);
}

int main(void) {
    struct library lib = {0};
    int status = load(&lib, 0);
    if (!status)
        status = run_commands(&lib.f, switch_library, &lib);
    if (release(lib.handle))
        status = 1;
    return status;
}
