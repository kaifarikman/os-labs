#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int pipes[3][2];

static int close_checked(int fd) {
    if (close(fd) < 0) {
        perror("close pipe");
        return -1;
    }
    return 0;
}

static int close_all(void) {
    int failed = 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 2; ++j)
            if (pipes[i][j] >= 0) {
                if (close_checked(pipes[i][j]) < 0)
                    failed = 1;
                pipes[i][j] = -1;
            }
    return failed ? -1 : 0;
}

static void report_status(const char *name, pid_t pid, int status, int sent) {
    if (WIFEXITED(status) && WEXITSTATUS(status) != 0)
        fprintf(stderr, "worker %s (pid=%ld) exited with status %d\n", name, (long)pid,
                WEXITSTATUS(status));
    else if (WIFSIGNALED(status) && WTERMSIG(status) != sent)
        fprintf(stderr, "worker %s (pid=%ld) killed by signal %d (%s)\n", name, (long)pid,
                WTERMSIG(status), strsignal(WTERMSIG(status)));
}

static pid_t spawn(int input, int output, const char *mode) {
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        if (dup2(input, STDIN_FILENO) < 0 || dup2(output, STDOUT_FILENO) < 0) {
            perror("dup2");
            _exit(1);
        }
        if (close_all() < 0)
            _exit(1);
        execl("./worker", "worker", mode, (char *)NULL);
        perror("exec worker");
        _exit(1);
    }
    return pid;
}

static int write_all(int fd, const char *buf, size_t size) {
    while (size) {
        ssize_t n = write(fd, buf, size);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        buf += n;
        size -= (size_t)n;
    }
    return 0;
}

static int relay(int to_child, int from_child) {
    char buf[65536], out[8192];
    size_t start = 0, end = 0;
    int input_open = 1, output_open = 1, child_open = 1, failed = 0;
    int flags = fcntl(to_child, F_GETFL);
    if (flags < 0 || fcntl(to_child, F_SETFL, flags | O_NONBLOCK) < 0) {
        perror("fcntl");
        close_checked(to_child);
        close_checked(from_child);
        return -1;
    }
    while (output_open || child_open) {
        if (!input_open && start == end && child_open) {
            if (close_checked(to_child) < 0) {
                failed = 1;
            }
            child_open = 0;
        }
        struct pollfd fds[3] = {
            {input_open && child_open && end < sizeof(buf) ? STDIN_FILENO : -1, POLLIN, 0},
            {child_open && start < end ? to_child : -1, POLLOUT, 0},
            {output_open ? from_child : -1, POLLIN, 0}};
        int ready = poll(fds, 3, -1);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            failed = 1;
            break;
        }
        if ((fds[0].revents | fds[1].revents | fds[2].revents) & POLLNVAL) {
            fprintf(stderr, "poll: invalid descriptor\n");
            failed = 1;
            break;
        }
        if (fds[2].revents & (POLLIN | POLLHUP | POLLERR)) {
            ssize_t n = read(from_child, out, sizeof(out));
            if (n > 0) {
                if (write_all(STDOUT_FILENO, out, (size_t)n) < 0) {
                    perror("stdout");
                    failed = 1;
                    break;
                }
            } else if (n == 0) {
                output_open = 0;
            } else if (errno != EINTR) {
                perror("read child");
                failed = 1;
                break;
            }
        }
        if (fds[1].revents & (POLLOUT | POLLERR | POLLHUP)) {
            ssize_t n = write(to_child, buf + start, end - start);
            if (n > 0) {
                start += (size_t)n;
                if (start == end)
                    start = end = 0;
            } else if (n < 0 && errno != EINTR && errno != EAGAIN) {
                perror("write child");
                failed = 1;
                break;
            }
        }
        if (fds[0].revents & (POLLIN | POLLHUP | POLLERR)) {
            ssize_t n = read(STDIN_FILENO, buf + end, sizeof(buf) - end);
            if (n > 0)
                end += (size_t)n;
            else if (n == 0)
                input_open = 0;
            else if (errno != EINTR) {
                perror("stdin");
                failed = 1;
                break;
            }
        }
        if (!output_open && child_open) {
            fprintf(stderr, "pipeline closed its output before the input ended\n");
            failed = 1;
            break;
        }
    }
    if (child_open && close_checked(to_child) < 0)
        failed = 1;
    if (close_checked(from_child) < 0)
        failed = 1;
    return failed ? -1 : 0;
}

int main(void) {
    if (fcntl(STDIN_FILENO, F_GETFL) < 0 || fcntl(STDOUT_FILENO, F_GETFL) < 0) {
        perror("standard descriptor");
        return 1;
    }
    for (int i = 0; i < 3; ++i)
        pipes[i][0] = pipes[i][1] = -1;
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return 1;
    }
    for (int i = 0; i < 3; ++i)
        if (pipe(pipes[i]) < 0) {
            perror("pipe");
            close_all();
            return 1;
        }
    fprintf(stderr, "parent: pid=%ld\n", (long)getpid());
    pid_t first = spawn(pipes[0][0], pipes[1][1], "upper"), second = -1;
    if (first >= 0)
        second = spawn(pipes[1][0], pipes[2][1], "spaces");
    if (first < 0 || second < 0) {
        perror("fork");
        close_all();
        if (first > 0) {
            if (kill(first, SIGTERM) < 0 && errno != ESRCH)
                perror("kill");
            pid_t waited;
            do {
                waited = waitpid(first, NULL, 0);
            } while (waited < 0 && errno == EINTR);
            if (waited < 0)
                perror("waitpid");
        }
        return 1;
    }
    int in = pipes[0][1], out = pipes[2][0];
    pipes[0][1] = pipes[2][0] = -1;
    int failed = close_all() < 0;
    if (failed) {
        close_checked(in);
        close_checked(out);
    } else {
        failed = relay(in, out) < 0;
    }
    int sent = 0;
    if (failed) {
        sent = SIGTERM;
        if (kill(first, SIGTERM) < 0 && errno != ESRCH)
            perror("kill first");
        if (kill(second, SIGTERM) < 0 && errno != ESRCH)
            perror("kill second");
    }
    pid_t ids[2] = {first, second};
    const char *names[2] = {"upper", "spaces"};
    for (int i = 0; i < 2; ++i) {
        int status;
        pid_t r;
        do {
            r = waitpid(ids[i], &status, 0);
        } while (r < 0 && errno == EINTR);
        if (r < 0) {
            perror("waitpid");
            failed = 1;
        } else if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            report_status(names[i], ids[i], status, sent);
            failed = 1;
        }
    }
    return failed ? 1 : 0;
}
