#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "shared.h"

static pid_t child[2] = {-1, -1};
static int status[2], reaped[2], killed[2];
static const char *names[2] = {"upper", "spaces"};

static void report_status(int i) {
    if (WIFEXITED(status[i]) && WEXITSTATUS(status[i]) != 0)
        fprintf(stderr, "worker %s (pid=%ld) exited with status %d\n", names[i], (long)child[i],
                WEXITSTATUS(status[i]));
    else if (WIFSIGNALED(status[i]) && !killed[i])
        fprintf(stderr, "worker %s (pid=%ld) killed by signal %d (%s)\n", names[i], (long)child[i],
                WTERMSIG(status[i]), strsignal(WTERMSIG(status[i])));
}

static int check_children(void) {
    int dead = 0;
    for (int i = 0; i < 2; i++)
        if (child[i] > 0 && !reaped[i]) {
            pid_t p = waitpid(child[i], &status[i], WNOHANG);
            if (p == child[i]) {
                reaped[i] = 1;
                dead = 1;
            } else if (p < 0 && errno != EINTR) {
                perror("waitpid");
                return -1;
            }
        }
    return dead;
}

static pid_t spawn(int fd, const char *mode) {
    pid_t parent = getpid();
    pid_t p = fork();
    if (p == 0) {
        char number[32];
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) < 0) {
            perror("prctl");
            _exit(127);
        }
        if (getppid() != parent)
            _exit(127);
        snprintf(number, sizeof(number), "%d", fd);
        execl("./worker", "worker", mode, number, (char *)NULL);
        perror("exec worker");
        _exit(127);
    }
    return p;
}

static int output(const unsigned char *p, size_t n) {
    while (n) {
        ssize_t written = write(STDOUT_FILENO, p, n);
        if (written < 0 && errno == EINTR)
            continue;
        if (written <= 0)
            return -1;
        p += written;
        n -= (size_t)written;
    }
    return 0;
}

static int wait_result(Shared *s, int finishing) {
    for (;;) {
        struct timespec until;
        if (clock_gettime(CLOCK_REALTIME, &until) < 0)
            return -1;
        until.tv_nsec += 100000000;
        if (until.tv_nsec >= 1000000000) {
            until.tv_sec++;
            until.tv_nsec -= 1000000000;
        }
        if (sem_timedwait(&s->result_ready, &until) == 0)
            return 0;
        if (errno == EINTR)
            continue;
        if (errno != ETIMEDOUT) {
            perror("sem_timedwait");
            return -1;
        }
        int dead = check_children();
        if (dead < 0)
            return -1;
        if (dead) {
            int result;
            do {
                result = sem_trywait(&s->result_ready);
            } while (result < 0 && errno == EINTR);
            if (result == 0)
                return 0;
            if (errno != EAGAIN) {
                perror("sem_trywait");
                return -1;
            }
            if (finishing && reaped[0] && WIFEXITED(status[0]) && WEXITSTATUS(status[0]) == 0 &&
                !reaped[1])
                continue;
            fprintf(stderr, "worker terminated during exchange\n");
            return -1;
        }
    }
}

int main(void) {
    int rc = 1, fd = -1, initialized = 0;
    Shared *s = MAP_FAILED;
    char path[] = "/tmp/os-lab4-XXXXXX";
    if (fcntl(STDIN_FILENO, F_GETFL) < 0 || fcntl(STDOUT_FILENO, F_GETFL) < 0 ||
        fcntl(STDERR_FILENO, F_GETFL) < 0) {
        perror("standard descriptor");
        return 1;
    }
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return 1;
    }
    fd = mkstemp(path);
    if (fd < 0) {
        perror("mkstemp");
        return 1;
    }
    int alloc_error;
    do {
        alloc_error = posix_fallocate(fd, 0, sizeof(*s));
    } while (alloc_error == EINTR);
    if (alloc_error) {
        errno = alloc_error;
        perror("posix_fallocate");
        goto cleanup_name;
    }
    s = mmap(NULL, sizeof(*s), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (s == MAP_FAILED) {
        perror("mmap");
        goto cleanup_name;
    }
    if (unlink(path) < 0) {
        perror("unlink");
        goto cleanup_name;
    }
    path[0] = '\0';
    sem_t *sems[] = {&s->upper_ready, &s->spaces_ready, &s->result_ready};
    for (int i = 0; i < 3; i++) {
        if (sem_init(sems[i], 1, 0) < 0) {
            perror("sem_init");
            goto cleanup;
        }
        initialized++;
    }
    fprintf(stderr, "parent: pid=%ld\n", (long)getpid());
    child[0] = spawn(fd, "upper");
    if (child[0] < 0) {
        perror("fork");
        goto cleanup;
    }
    child[1] = spawn(fd, "spaces");
    if (child[1] < 0) {
        perror("fork");
        goto cleanup;
    }
    for (;;) {
        struct pollfd input = {STDIN_FILENO, POLLIN, 0};
        int ready = poll(&input, 1, 100);
        if (ready < 0 && errno == EINTR)
            continue;
        if (ready < 0 || (input.revents & POLLNVAL)) {
            perror("poll stdin");
            goto cleanup;
        }
        if (!ready) {
            int dead = check_children();
            if (dead > 0)
                fprintf(stderr, "worker terminated while waiting for input\n");
            if (dead != 0)
                goto cleanup;
            continue;
        }
        ssize_t n = read(STDIN_FILENO, s->data, CHUNK);
        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0) {
            perror("read");
            goto cleanup;
        }
        s->type = n ? DATA : END;
        s->length = (size_t)n;
        if (sem_post(&s->upper_ready) < 0) {
            perror("sem_post");
            goto cleanup;
        }
        if (wait_result(s, n == 0) < 0)
            goto cleanup;
        if (s->type == ERROR) {
            fprintf(stderr, "invalid input or worker error\n");
            goto cleanup;
        }
        if (s->type == END) {
            rc = 0;
            break;
        }
        if (s->type != DATA || s->length > CAPACITY || output(s->data, s->length) < 0) {
            perror("output or protocol");
            goto cleanup;
        }
    }
cleanup:
    if (rc)
        for (int i = 0; i < 2; i++)
            if (child[i] > 0 && !reaped[i]) {
                if (kill(child[i], SIGKILL) < 0 && errno != ESRCH)
                    perror("kill");
                else
                    killed[i] = 1;
            }
    for (int i = 0; i < 2; i++)
        if (child[i] > 0 && !reaped[i]) {
            pid_t p;
            do {
                p = waitpid(child[i], &status[i], 0);
            } while (p < 0 && errno == EINTR);
            if (p < 0) {
                perror("waitpid");
                rc = 1;
            } else
                reaped[i] = 1;
        }
    for (int i = 0; i < 2; i++)
        if (reaped[i] && (!WIFEXITED(status[i]) || WEXITSTATUS(status[i]))) {
            report_status(i);
            rc = 1;
        }
    while (initialized)
        if (sem_destroy(sems[--initialized]) < 0) {
            perror("sem_destroy");
            rc = 1;
        }
    if (s != MAP_FAILED && munmap(s, sizeof(*s)) < 0) {
        perror("munmap");
        rc = 1;
    }
cleanup_name:
    if (path[0] && unlink(path) < 0 && errno != ENOENT) {
        perror("unlink");
        rc = 1;
    }
    if (fd >= 0 && close(fd) < 0) {
        perror("close");
        rc = 1;
    }
    return rc;
}
