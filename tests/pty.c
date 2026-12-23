#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <pty.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>

#define INDIC_IMPLEMENTATION
#include "../indic.h"

static size_t drain_fd(int fd, char *buf, size_t size) {
    size_t total = 0;
    while (total + 1 < size) {
        ssize_t n = read(fd, buf + total, size - 1 - total);
        if (n <= 0) break;
        total += (size_t)n;
    }
    buf[total] = '\0';
    return total;
}

static void test_pty_tty_features(void) {
    int master = -1;
    struct winsize ws;
    pid_t pid;
    char buf[4096];
    int status = 0;

    memset(&ws, 0, sizeof ws);
    ws.ws_col = 42;
    ws.ws_row = 12;

    pid = forkpty(&master, NULL, NULL, &ws);
    assert(pid >= 0);
    if (pid == 0) {
        int width;
        assert(setenv("TERM", "xterm-256color", 1) == 0);
        assert(unsetenv("NO_COLOR") == 0);
        assert(indic_init() == 1);
        width = indic_term_width();
        assert(width == 42);
        indic_cursor_hide();
        indic_progress_update("PTY", 0.5);
        indic_progress_update("PTY", 1.0);
        indic_cursor_show();
        _exit(0);
    }

    drain_fd(master, buf, sizeof buf);
    close(master);
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);

    assert(strstr(buf, "\033[?25l") != NULL);
    assert(strstr(buf, "\r\033[KPTY [") != NULL);
    assert(strstr(buf, " 50%") != NULL);
    assert(strstr(buf, "100%") != NULL);
    assert(strstr(buf, "\033[?25h") != NULL);
}

static void test_pty_sigint_cursor_restore(void) {
    int master = -1;
    struct winsize ws;
    pid_t pid;
    char buf[2048];
    int status = 0;

    memset(&ws, 0, sizeof ws);
    ws.ws_col = 80;
    ws.ws_row = 24;

    pid = forkpty(&master, NULL, NULL, &ws);
    assert(pid >= 0);
    if (pid == 0) {
        assert(setenv("TERM", "xterm-256color", 1) == 0);
        assert(unsetenv("NO_COLOR") == 0);
        assert(indic_init() == 1);
        indic_cursor_hide();
        fflush(stdout);
        kill(getpid(), SIGINT);
        _exit(0);
    }

    drain_fd(master, buf, sizeof buf);
    close(master);
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFSIGNALED(status) && WTERMSIG(status) == SIGINT);
    assert(strstr(buf, "\033[?25l") != NULL);
    assert(strstr(buf, "\033[?25h") != NULL);
}

int main(void) {
    test_pty_tty_features();
    test_pty_sigint_cursor_restore();
    puts("pty tests passed");
    return 0;
}
#else
int main(void) {
    puts("pty tests skipped on Windows");
    return 0;
}
#endif
