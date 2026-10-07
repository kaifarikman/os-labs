#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

static pid_t parent;
static int injected;

__attribute__((constructor)) static void remember_parent(void) {
    parent = getpid();
}

int __real_close(int fd);

int __wrap_close(int fd) {
    int result = __real_close(fd);
    const char *target = getenv("CLOSE_FAIL_FD");
    const char *role = getenv("CLOSE_FAIL_CHILD");
    int child = role && *role == '1';
    if (result == 0 && !injected && target && fd == atoi(target) &&
        ((getpid() != parent) == child)) {
        injected = 1;
        errno = EIO;
        return -1;
    }
    return result;
}
